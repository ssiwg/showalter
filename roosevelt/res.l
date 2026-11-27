%{
/*
 * Roosevelt lexer - NeXTstep old-style ASCII plist & .res syntax
 * Copyright (C) 2026 name of author
 * GPLv1+
 */

#include <stdlib.h>
#include <string.h>
#include "res.h"

#include "res.tab.h"

static char  *rv_rbuf = (char *)0;
static rv_u32 rv_rlen = 0UL;
static rv_u32 rv_rcap = 0UL;

static int rv_rbuf_reset(void)
{
    rv_rlen = 0UL;
    if (!rv_rbuf) {
        rv_rcap = 128UL;
        rv_rbuf = (char *)malloc((size_t)rv_rcap);
        if (!rv_rbuf) return -1;

    }
    rv_rbuf[0] = '\0';
    return 0;
}


static int rv_rbuf_putc(c)
    int c;
{
    char *nbuf;
    rv_u32 ncap;


    if (rv_rlen + 2UL > rv_rcap) {
        if (rv_rcap > 0x7FFFFFFFUL) return -1;
        ncap = (rv_rcap == 0UL) ? 128UL : (rv_rcap * 2UL);

        nbuf = (char *)realloc(rv_rbuf, (size_t)ncap);
        if (!nbuf) return -1;
        rv_rbuf = nbuf;
        rv_rcap = ncap;
    }
    rv_rbuf[rv_rlen++] = (char)c;
    rv_rbuf[rv_rlen]   = '\0';
    return 0;
}

static char *rv_rbuf_dup(out_len)
    rv_u32 *out_len;
{
    char *copy;
    copy = (char *)malloc((size_t)(rv_rlen + 1UL));
    if (!copy) return (char *)0;
    memcpy(copy, rv_rbuf, (size_t)(rv_rlen + 1UL));
    if (out_len) *out_len = rv_rlen;
    return copy;
}
%}


%option noyywrap nounput noinput yylineno prefix="rv_res_"
%x IN_RCOMMENT IN_ASTR IN_U8STR IN_RAWSTR IN_CMD

%%

[ \t\r\n]+              /* skip whitespace */
"/*"                    { BEGIN(IN_RCOMMENT); }
<IN_RCOMMENT>"*/"       { BEGIN(INITIAL); }

<IN_RCOMMENT>\n         /* skip */
<IN_RCOMMENT>.          /* skip */

"include"               { return RES_KW_INCLUDE; }
"import"                { return RES_KW_IMPORT; }
"invoke"                { return RES_KW_INVOKE; }
"b/invoke"              { return RES_KW_INVOKE; }
"b/Invoke"              { return RES_KW_INVOKE; }
"U8"                    { return RES_KW_U8; }
"printf"                { return RES_KW_PRINTF; }
"print"                 { return RES_KW_PRINT; }
"putc"                  { return RES_KW_PUTC; }
"declare"               { return RES_KW_DECLARE; }
"fun"                   { return RES_KW_FUN; }
"rule"                  { return RES_KW_RULE; }
"autorule"              { return RES_KW_AUTORULE; }
"for"                   { return RES_KW_FOR; }
"in"                    { return RES_KW_IN; }
"done"                  { return RES_KW_DONE; }
"end"                   { return RES_KW_END; }

"A\""                   {
                            if (rv_rbuf_reset() != 0) return RES_TOK_ERR;
                            BEGIN(IN_ASTR);
                        }
<IN_ASTR>"\""           {
                            rv_u32 l = 0UL;
                            char *s = rv_rbuf_dup(&l);
                            BEGIN(INITIAL);
                            if (!s) return RES_TOK_ERR;
                            rv_res_lval.str = s;
                            return RES_TOK_ASTR;
                        }
<IN_ASTR>\\n            { if (rv_rbuf_putc('\n') != 0) return RES_TOK_ERR; }
<IN_ASTR>\\t            { if (rv_rbuf_putc('\t') != 0) return RES_TOK_ERR; }
<IN_ASTR>\\\"           { if (rv_rbuf_putc('"')  != 0) return RES_TOK_ERR; }

<IN_ASTR>\\\\           { if (rv_rbuf_putc('\\') != 0) return RES_TOK_ERR; }
<IN_ASTR>.              { if (rv_rbuf_putc(yytext[0]) != 0) return RES_TOK_ERR; }


"U8\""                  {
                            if (rv_rbuf_reset() != 0) return RES_TOK_ERR;
                            BEGIN(IN_U8STR);
                        }
<IN_U8STR>"\""          {
                            rv_u32 l = 0UL;
                            char *s = rv_rbuf_dup(&l);
                            BEGIN(INITIAL);
                            if (!s) return RES_TOK_ERR;
                            rv_res_lval.str = s;
                            return RES_TOK_U8STR;
                        }

<IN_U8STR>\\n           { if (rv_rbuf_putc('\n') != 0) return RES_TOK_ERR; }
<IN_U8STR>\\t           { if (rv_rbuf_putc('\t') != 0) return RES_TOK_ERR; }
<IN_U8STR>\\\"          { if (rv_rbuf_putc('"')  != 0) return RES_TOK_ERR; }
<IN_U8STR>\\\\          { if (rv_rbuf_putc('\\') != 0) return RES_TOK_ERR; }
<IN_U8STR>.             { if (rv_rbuf_putc(yytext[0]) != 0) return RES_TOK_ERR; }

"\""                    {
                            if (rv_rbuf_reset() != 0) return RES_TOK_ERR;
                            BEGIN(IN_RAWSTR);
                        }
<IN_RAWSTR>"\""         {
                            rv_u32 l = 0UL;
                            char *s = rv_rbuf_dup(&l);
                            BEGIN(INITIAL);

                            if (!s) return RES_TOK_ERR;

                            rv_res_lval.str = s;
                            return RES_TOK_RAWSTR;

                        }
<IN_RAWSTR>\\n          { if (rv_rbuf_putc('\n') != 0) return RES_TOK_ERR; }
<IN_RAWSTR>\\t          { if (rv_rbuf_putc('\t') != 0) return RES_TOK_ERR; }
<IN_RAWSTR>\\\"         { if (rv_rbuf_putc('"')  != 0) return RES_TOK_ERR; }
<IN_RAWSTR>\\\\         { if (rv_rbuf_putc('\\') != 0) return RES_TOK_ERR; }
<IN_RAWSTR>.            { if (rv_rbuf_putc(yytext[0]) != 0) return RES_TOK_ERR; }

"`"                     {
                            if (rv_rbuf_reset() != 0) return RES_TOK_ERR;
                            BEGIN(IN_CMD);
                        }
<IN_CMD>"`"             {
                            rv_u32 l = 0UL;
                            char *s = rv_rbuf_dup(&l);

                            BEGIN(INITIAL);
                            if (!s) return RES_TOK_ERR;
                            rv_res_lval.str = s;
                            return RES_TOK_CMD;
                        }
<IN_CMD>.               { if (rv_rbuf_putc(yytext[0]) != 0) return RES_TOK_ERR; }

"!"[A-Za-z0-9_.]+       {
                            char *copy = (char *)malloc(strlen(yytext));
                            if (!copy) return RES_TOK_ERR;
                            strcpy(copy, yytext + 1);
                            rv_res_lval.str = copy;
                            return RES_TOK_SHNAME;
                        }

[A-Za-z0-9_./+\-~%]+    {
                            char *copy = (char *)malloc(strlen(yytext) + 1);
                            if (!copy) return RES_TOK_ERR;
                            strcpy(copy, yytext);
                            rv_res_lval.str = copy;
                            return RES_TOK_IDENT;
                        }

"="                     { return '='; }
"$"                     { return '$'; }
","                     { return ','; }

":"                     { return ':'; }

"{"                     { return '{'; }

"}"                     { return '}'; }

"("                     { return '('; }

")"                     { return ')'; }

";"                     { return ';'; }

.                       { return RES_TOK_ERR; }


%%
