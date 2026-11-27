%{
#include <stdlib.h>
#include <string.h>
#include "oplist.h"
#include "oplist.tab.h"


/* Growable string buffer bounded by 32-bit length */
static char  *rv_sbuf = (char *)0;

static rv_u32 rv_slen = 0UL;
static rv_u32 rv_scap = 0UL;

static int rv_sbuf_reset(void)
{
    rv_slen = 0UL;
    if (!rv_sbuf) {
        rv_scap = 128UL;
        rv_sbuf = (char *)malloc((size_t)rv_scap);
        if (!rv_sbuf) return -1;
    }
    rv_sbuf[0] = '\0';
    return 0;
}

static int rv_sbuf_putc(c)
    int c;
{

    char *nbuf;
    rv_u32 ncap;

    if (rv_slen + 2UL > rv_scap) {
        if (rv_scap > 0x7FFFFFFFUL) return -1;
        ncap = (rv_scap == 0UL) ? 128UL : (rv_scap * 2UL);
        nbuf = (char *)realloc(rv_sbuf, (size_t)ncap);
        if (!nbuf) return -1;
        rv_sbuf = nbuf;
        rv_scap = ncap;
    }
    rv_sbuf[rv_slen++] = (char)c;

    rv_sbuf[rv_slen]   = '\0';
    return 0;
}


static char *rv_sbuf_dup(out_len)
    rv_u32 *out_len;
{
    char *copy;
    copy = (char *)malloc((size_t)(rv_slen + 1UL));
    if (!copy) return (char *)0;
    memcpy(copy, rv_sbuf, (size_t)(rv_slen + 1UL));
    if (out_len) *out_len = rv_slen;
    return copy;
}

static int rv_hexval(ch)
    int ch;
{
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return 10 + (ch - 'a');
    if (ch >= 'A' && ch <= 'F') return 10 + (ch - 'A');
    return -1;
}
%}

%option noyywrap nounput noinput
%x IN_COMMENT IN_QSTR

BARE_CHAR   [A-Za-z0-9_./+\-:@~]
BARE_TOKEN  {BARE_CHAR}+

%%


[ \t\r\n]+              /* skip whitespace */
"//".*                  /* skip C++/NeXT line comment */

"/*"                    { BEGIN(IN_COMMENT); }
<IN_COMMENT>"*/"        { BEGIN(INITIAL); }
<IN_COMMENT>\n          /* keep scanning */
<IN_COMMENT>.           /* keep scanning */
<IN_COMMENT><<EOF>>     { return RV_TOK_ERR; }

"\""                    {
                            if (rv_sbuf_reset() != 0) return RV_TOK_ERR;
                            BEGIN(IN_QSTR);
                        }
<IN_QSTR>"\""           {
                            rv_u32 slen = 0UL;

                            char *s = rv_sbuf_dup(&slen);
                            BEGIN(INITIAL);
                            if (!s) return RV_TOK_ERR;
                            rv_lval.str.ptr = s;

                            rv_lval.str.len = slen;
                            return RV_TOK_STR;
                        }
<IN_QSTR>\\n            { if (rv_sbuf_putc('\n') != 0) return RV_TOK_ERR; }
<IN_QSTR>\\r            { if (rv_sbuf_putc('\r') != 0) return RV_TOK_ERR; }
<IN_QSTR>\\t            { if (rv_sbuf_putc('\t') != 0) return RV_TOK_ERR; }
<IN_QSTR>\\a            { if (rv_sbuf_putc('\a') != 0) return RV_TOK_ERR; }
<IN_QSTR>\\b            { if (rv_sbuf_putc('\b') != 0) return RV_TOK_ERR; }
<IN_QSTR>\\f            { if (rv_sbuf_putc('\f') != 0) return RV_TOK_ERR; }
<IN_QSTR>\\v            { if (rv_sbuf_putc('\v') != 0) return RV_TOK_ERR; }
<IN_QSTR>\\\\           { if (rv_sbuf_putc('\\') != 0) return RV_TOK_ERR; }
<IN_QSTR>\\\"           { if (rv_sbuf_putc('"')  != 0) return RV_TOK_ERR; }
<IN_QSTR>\\[0-7]{1,3}   {
                            int val = 0;
                            const char *p = yytext + 1;
                            while (*p >= '0' && *p <= '7') {
                                val = (val * 8) + (*p - '0');
                                p++;
                            }
                            if (rv_sbuf_putc(val & 0xFF) != 0) return RV_TOK_ERR;
                        }

<IN_QSTR>\\x[0-9A-Fa-f]{1,2} {
                            int hi = rv_hexval(yytext[2]);
                            int lo = (yytext[3] != '\0') ? rv_hexval(yytext[3]) : -1;
                            int val = (lo >= 0) ? ((hi << 4) | lo) : hi;
                            if (hi < 0 || rv_sbuf_putc(val & 0xFF) != 0) return RV_TOK_ERR;
                        }
<IN_QSTR>\\.            { if (rv_sbuf_putc(yytext[1]) != 0) return RV_TOK_ERR; }
<IN_QSTR><<EOF>>        { return RV_TOK_ERR; }
<IN_QSTR>.              { if (rv_sbuf_putc(yytext[0]) != 0) return RV_TOK_ERR; }

"{"                     { return '{'; }
"}"                     { return '}'; }
"("                     { return '('; }
")"                     { return ')'; }
"="                     { return '='; }
";"                     { return ';'; }
","                     { return ','; }


{BARE_TOKEN}            {
                            rv_u32 len = (rv_u32)strlen(yytext);
                            char *copy = (char *)malloc((size_t)(len + 1UL));
                            if (!copy) return RV_TOK_ERR;
                            memcpy(copy, yytext, (size_t)(len + 1UL));
                            rv_lval.str.ptr = copy;
                            rv_lval.str.len = len;
                            return RV_TOK_STR;
                        }

.                       { return RV_TOK_ERR; }

%%
