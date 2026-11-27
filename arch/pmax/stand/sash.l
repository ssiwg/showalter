%{
/*
- sash.l - Lexical analyzer tokens and scanner for standalone KornShell (sash).
 */

#include <sys/types.h>
#include <stddef.h>
#include <string.h>

#ifdef yylex

#undef yylex

#endif

#define YY_NO_INPUT
#define YY_NO_UNPUT
#define ECHO do { } while (0)
#define YY_FATAL_ERROR(msg) do { for (;;) { } } while (0)

enum sash_tok {
        TOK_EOF = 0,
        TOK_WORD = 258,
        TOK_NEWLINE,

        TOK_SEMI,
        TOK_PIPE,

        TOK_AND_IF,

        TOK_OR_IF,
        TOK_LPAREN,
        TOK_RPAREN,
        TOK_ASSIGN
};

#define SASH_MAX_TOKEN 256

struct sash_lex_state {
        const char *src;
        int pos;
        char text[SASH_MAX_TOKEN];
};

static unsigned char sash_lex_heap[16384];
static size_t sash_lex_heap_off = 0;

static void *
sash_lex_alloc(size_t sz)
{
        void *p;
        sz = (sz + 7U) & ~7U;
        if (sash_lex_heap_off + sz > sizeof(sash_lex_heap))
                return NULL;

        p = &sash_lex_heap[sash_lex_heap_off];
        sash_lex_heap_off += sz;
        return p;
}

#define malloc(sz)        sash_lex_alloc(sz)

#define realloc(ptr, sz)  sash_lex_alloc(sz)
#define free(ptr)         ((void)(ptr))

static void *
sash_memset(void *dst, int c, size_t n)
{
        unsigned char *d = (unsigned char *)dst;

        while (n-- > 0)
                *d++ = (unsigned char)c;
        return dst;
}


static size_t
sash_strlen(const char *s)
{
        size_t n = 0;
        if (!s)
                return 0;
        while (s[n] != '\0')
                n++;
        return n;
}


#define memset(d, c, n) sash_memset((d), (c), (n))
#define strlen(s)       sash_strlen((s))

int

sash_yywrap(void)
{
        return 1;
}

void
sash_lex_init(struct sash_lex_state *st, const char *input)
{
        st->src = input ? input : "";
        st->pos = 0;
        st->text[0] = '\0';
}

static int
sash_is_meta(char c)
{
        return c == '\0' || c == '\n' || c == ';' || c == '|' ||
               c == '&' || c == '(' || c == ')' || c == ' ' || c == '\t';
}

int
sash_yylex(struct sash_lex_state *st)
{
        const char *s = st->src;
        int i = st->pos;


        while (s[i] == ' ' || s[i] == '\t')
                i++;

        st->text[0] = '\0';


        if (s[i] == '\0') {
                st->pos = i;
                return TOK_EOF;
        }
        if (s[i] == '\n') {
                st->pos = i + 1;

                st->text[0] = '\n';
                st->text[1] = '\0';
                return TOK_NEWLINE;
        }
        if (s[i] == ';') {
                st->pos = i + 1;
                st->text[0] = ';';
                st->text[1] = '\0';
                return TOK_SEMI;
        }
        if (s[i] == '(') {
                st->pos = i + 1;
                st->text[0] = '(';
                st->text[1] = '\0';
                return TOK_LPAREN;
        }
        if (s[i] == ')') {
                st->pos = i + 1;
                st->text[0] = ')';
                st->text[1] = '\0';
                return TOK_RPAREN;
        }
        if (s[i] == '|') {
                if (s[i + 1] == '|') {
                        st->pos = i + 2;
                        st->text[0] = '|';
                        st->text[1] = '|';

                        st->text[2] = '\0';
                        return TOK_OR_IF;
                }
                st->pos = i + 1;
                st->text[0] = '|';
                st->text[1] = '\0';
                return TOK_PIPE;
        }
        if (s[i] == '&' && s[i + 1] == '&') {
                st->pos = i + 2;
                st->text[0] = '&';

                st->text[1] = '&';
                st->text[2] = '\0';
                return TOK_AND_IF;
        }

        /* Read a shell word with single/double quotes and backslash escapes. */
        {
                int out = 0;
                char quote = 0;

                while (s[i] != '\0') {
                        char c = s[i];

                        if (quote != 0) {
                                if (c == quote) {
                                        quote = 0;
                                        i++;
                                        continue;
                                }
                                if (quote == '"' && c == '\\' && s[i + 1] != '\0') {
                                        i++;
                                        c = s[i];
                                }
                                if (out < SASH_MAX_TOKEN - 1)
                                        st->text[out++] = c;
                                i++;
                                continue;
                        }

                        if (c == '\'' || c == '"') {
                                quote = c;

                                i++;
                                continue;
                        }
                        if (c == '\\' && s[i + 1] != '\0') {

                                i++;
                                if (out < SASH_MAX_TOKEN - 1)
                                        st->text[out++] = s[i];
                                i++;

                                continue;
                        }
                        if (sash_is_meta(c))
                                break;

                        if (out < SASH_MAX_TOKEN - 1)
                                st->text[out++] = c;
                        i++;
                }

                st->text[out] = '\0';
                st->pos = i;
                return (out > 0 || quote != 0) ? TOK_WORD : TOK_EOF;
        }
}
%}
%%


[ \t]+                  { /* skip horizontal whitespace */ }
\n                      { return TOK_NEWLINE; }
";"                     { return TOK_SEMI; }
"||"                    { return TOK_OR_IF; }
"|"                     { return TOK_PIPE; }
"&&"                    { return TOK_AND_IF; }
"("                     { return TOK_LPAREN; }
")"                     { return TOK_RPAREN; }
[^ \t\n;|&()]+          { return TOK_WORD; }

%%
