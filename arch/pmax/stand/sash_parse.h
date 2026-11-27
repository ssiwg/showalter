#ifndef _SASH_PARSE_H_
#define _SASH_PARSE_H_

#include <sys/types.h>

#include <stdint.h>

#define SASH_MAX_TOKEN  256
#define SASH_MAX_ARGV   24
#define SASH_MAX_CMDS   16
#define SASH_MAX_WLEN   256

#if !defined(YYTOKENTYPE) && !defined(TOK_WORD)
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
#endif

#ifndef _STRUCT_SASH_LEX_STATE_
#define _STRUCT_SASH_LEX_STATE_
struct sash_lex_state {
        const char *src;
        int pos;
        char text[SASH_MAX_TOKEN];
};
#endif


#ifndef _ENUM_SASH_CMD_OP_

#define _ENUM_SASH_CMD_OP_

enum sash_cmd_op {

        CMD_OP_EXEC = 0,
        CMD_OP_PIPE,

        CMD_OP_SEQ,

        CMD_OP_AND,

        CMD_OP_OR
};
#endif

#ifndef _STRUCT_SASH_SIMPLE_CMD_
#define _STRUCT_SASH_SIMPLE_CMD_

struct sash_simple_cmd {
        int argc;
        char argv[SASH_MAX_ARGV][SASH_MAX_WLEN];
};
#endif

#ifndef _STRUCT_SASH_CMD_NODE_
#define _STRUCT_SASH_CMD_NODE_
struct sash_cmd_node {
        enum sash_cmd_op op;
        struct sash_simple_cmd simple;
        int left;
        int right;
};
#endif

#ifndef _STRUCT_SASH_AST_
#define _STRUCT_SASH_AST_
struct sash_ast {

        int count;
        int root;
        struct sash_cmd_node nodes[SASH_MAX_CMDS];
};
#endif

#ifndef _STRUCT_SASH_PARSER_
#define _STRUCT_SASH_PARSER_
struct sash_parser {
        struct sash_lex_state lex;

        int tok;
        char cur_word[SASH_MAX_WLEN];
        struct sash_ast *ast;
        int err;
};
#endif

void sash_lex_init(struct sash_lex_state *st, const char *input);
int sash_yylex(struct sash_lex_state *st);

int sash_parse_line(const char *line, struct sash_ast *ast);

#endif
