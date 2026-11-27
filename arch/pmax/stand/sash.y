%{
/*
- sash.y - Grammar rules and command tree builder for standalone KornShell (sash).

 */

#include <sys/types.h>

#define SASH_IN_YACC
#include "sash_parse.h"

#define SASH_MAX_ARGV   24
#define SASH_MAX_CMDS   16
#define SASH_MAX_WLEN   256


#ifdef yylex
#undef yylex
#endif


static void
sash_copy_str(char *dst, const char *src, int cap)
{
        int i = 0;

        if (!dst || cap <= 0)
                return;
        if (!src) {

                dst[0] = '\0';
                return;
        }

        while (i < cap - 1 && src[i] != '\0') {
                dst[i] = src[i];
                i++;
        }
        dst[i] = '\0';
}


static int
sash_ast_alloc(struct sash_ast *ast, enum sash_cmd_op op)
{
        int idx;

        if (!ast || ast->count >= SASH_MAX_CMDS)
                return -1;
        idx = ast->count++;
        ast->nodes[idx].op = op;
        ast->nodes[idx].simple.argc = 0;
        ast->nodes[idx].left = -1;
        ast->nodes[idx].right = -1;
        return idx;
}

static void
sash_p_advance(struct sash_parser *p)
{

        p->tok = sash_yylex(&p->lex);
        if (p->tok == TOK_WORD)
                sash_copy_str(p->cur_word, p->lex.text, SASH_MAX_WLEN);
        else

                p->cur_word[0] = '\0';
}


static int sash_parse_list(struct sash_parser *p);

static int
sash_parse_simple(struct sash_parser *p)
{
        int idx;

        if (p->tok == TOK_LPAREN) {
                int sub;
                sash_p_advance(p);
                sub = sash_parse_list(p);
                if (sub < 0 || p->tok != TOK_RPAREN) {
                        p->err = 1;
                        return -1;
                }
                sash_p_advance(p);
                return sub;
        }

        if (p->tok != TOK_WORD)
                return -1;


        idx = sash_ast_alloc(p->ast, CMD_OP_EXEC);

        if (idx < 0) {
                p->err = 1;
                return -1;
        }

        while (p->tok == TOK_WORD) {
                if (p->ast->nodes[idx].simple.argc < SASH_MAX_ARGV) {
                        int a = p->ast->nodes[idx].simple.argc++;
                        sash_copy_str(p->ast->nodes[idx].simple.argv[a],
                            p->cur_word, SASH_MAX_WLEN);
                }
                sash_p_advance(p);

        }


        return idx;
}

static int
sash_parse_pipeline(struct sash_parser *p)
{
        int left = sash_parse_simple(p);

        if (left < 0 || p->err)
                return left;

        while (p->tok == TOK_PIPE) {
                int right, pipe_node;
                sash_p_advance(p);
                right = sash_parse_simple(p);

                if (right < 0) {
                        p->err = 1;
                        return -1;
                }

                pipe_node = sash_ast_alloc(p->ast, CMD_OP_PIPE);
                if (pipe_node < 0) {
                        p->err = 1;
                        return -1;
                }
                p->ast->nodes[pipe_node].left = left;
                p->ast->nodes[pipe_node].right = right;
                left = pipe_node;
        }

        return left;
}

static int
sash_parse_list(struct sash_parser *p)
{
        int left = sash_parse_pipeline(p);

        if (left < 0 || p->err)
                return left;

        while (p->tok == TOK_SEMI || p->tok == TOK_AND_IF || p->tok == TOK_OR_IF) {
                enum sash_cmd_op op = CMD_OP_SEQ;
                int right, list_node;


                if (p->tok == TOK_AND_IF)
                        op = CMD_OP_AND;
                else if (p->tok == TOK_OR_IF)
                        op = CMD_OP_OR;


                sash_p_advance(p);
                while (p->tok == TOK_NEWLINE)
                        sash_p_advance(p);

                if (p->tok == TOK_EOF || p->tok == TOK_RPAREN)
                        break;

                right = sash_parse_pipeline(p);

                if (right < 0) {
                        p->err = 1;
                        return -1;
                }

                list_node = sash_ast_alloc(p->ast, op);

                if (list_node < 0) {
                        p->err = 1;
                        return -1;

                }


                p->ast->nodes[list_node].left = left;
                p->ast->nodes[list_node].right = right;

                left = list_node;
        }

        return left;
}

int
sash_parse_line(const char *line, struct sash_ast *ast)
{

        struct sash_parser p;

        ast->count = 0;
        ast->root = -1;

        sash_lex_init(&p.lex, line);

        p.tok = TOK_EOF;
        p.cur_word[0] = '\0';
        p.ast = ast;
        p.err = 0;

        sash_p_advance(&p);
        while (p.tok == TOK_NEWLINE)
                sash_p_advance(&p);


        if (p.tok == TOK_EOF)
                return 0;


        ast->root = sash_parse_list(&p);

        if (p.err || ast->root < 0)
                return -1;

        if (p.tok != TOK_EOF && p.tok != TOK_NEWLINE)
                return -1;


        return 0;
}

static int sash_yy_dummy_lex(void) { return 0; }
static void sash_yyerror(const char *s) { (void)s; }

%}

%token Y_WORD Y_NEWLINE Y_SEMI Y_PIPE Y_AND_IF Y_OR_IF Y_LPAREN Y_RPAREN Y_EOF

%%


input:
        /* empty */
        | input line
        ;

line:
        Y_NEWLINE
        | list Y_NEWLINE
        | list Y_EOF
        ;


list:
        pipeline
        | list Y_SEMI pipeline
        | list Y_AND_IF pipeline

        | list Y_OR_IF pipeline
        ;

pipeline:
        simple_cmd
        | pipeline Y_PIPE simple_cmd
        ;

simple_cmd:
        Y_WORD
        | simple_cmd Y_WORD
        | Y_LPAREN list Y_RPAREN
        ;

%%

#ifndef yylex
#define yylex sash_yy_dummy_lex
#endif
