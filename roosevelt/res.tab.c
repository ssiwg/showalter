/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1


/* Substitute the variable and function names.  */
#define yyparse         rv_res_parse
#define yylex           rv_res_lex
#define yyerror         rv_res_error
#define yydebug         rv_res_debug
#define yynerrs         rv_res_nerrs
#define yylval          rv_res_lval
#define yychar          rv_res_char

/* First part of user prologue.  */
#line 1 "res.y"


/*
 * Roosevelt parser - NeXTstep old-style ASCII plist & .res grammar
 * Copyright (C) 2026 name of author
 * GPLv1+
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "res.h"

extern int rv_res_lex(void);
extern int rv_res_lineno;
extern char *rv_res_text;
void rv_res_error(/* const char *msg */);

rv_stmt_t *rv_res_prog = (rv_stmt_t *)0;

static char *rv_derive_ns(path)
    const char *path;
{
    const char *base;
    const char *slash;
    const char *dot;
    size_t nlen;
    char *ns;
    size_t i;


    if (!path || path[0] == '\0') return (char *)0;
    base = path;
    slash = strrchr(path, '/');
    if (slash) base = slash + 1;
    dot = strrchr(base, '.');
    nlen = dot ? (size_t)(dot - base) : strlen(base);
    if (nlen == 0) nlen = strlen(base);
    ns = (char *)malloc(nlen + 1);
    if (!ns) return (char *)0;
    memcpy(ns, base, nlen);
    ns[nlen] = '\0';
    for (i = 0; i < nlen; i++) {
        if (!((ns[i] >= 'A' && ns[i] <= 'Z') ||
              (ns[i] >= 'a' && ns[i] <= 'z') ||
              (ns[i] >= '0' && ns[i] <= '9') ||
              ns[i] == '_')) {
            ns[i] = '_';
        }
    }
    return ns;
}

static char *rv_join_space(lst)

    rv_str_list_t *lst;
{
    size_t total;

    rv_str_list_t *cur;
    char *out;

    const char *tok;

    size_t olen;

    if (!lst) {
        out = (char *)malloc(1);
        if (!out) return (char *)0;
        out[0] = '\0';
        return out;

    }
    total = 1;
    cur = lst;
    while (cur) {
        total += strlen(cur->item ? cur->item : "") + 1;
        cur = cur->next;
    }
    out = (char *)malloc(total);
    if (!out) return (char *)0;
    out[0] = '\0';
    olen = 0;
    cur = lst;
    while (cur) {
        tok = cur->item ? cur->item : "";
        if (olen > 0 &&
            strcmp(tok, ")") != 0 &&

            strcmp(tok, ":") != 0 &&
            tok[0] != '.' &&
            out[olen - 1] != '(' &&
            out[olen - 1] != ':' &&
            out[olen - 1] != '$') {
            out[olen++] = ' ';
            out[olen] = '\0';
        }
        strcat(out + olen, tok);
        olen += strlen(tok);
        cur = cur->next;
    }
    return out;
}

static char *rv_format_fn_call(fname, args)
    const char *fname;
    rv_str_list_t *args;
{

    size_t total;
    rv_str_list_t *cur;
    char *buf;
    int first;

    total = strlen(fname ? fname : "") + 4;
    cur = args;

    while (cur) {
        total += strlen(cur->item ? cur->item : "") + 4;
        cur = cur->next;

    }
    buf = (char *)malloc(total);
    if (!buf) return (char *)0;
    sprintf(buf, "%s(", fname ? fname : "");
    first = 1;
    cur = args;
    while (cur) {
        if (!first) strcat(buf, ",");
        first = 0;

        strcat(buf, "\"");
        strcat(buf, cur->item ? cur->item : "");
        strcat(buf, "\"");
        cur = cur->next;
    }
    strcat(buf, ")");
    return buf;
}

static char *rv_format_dollar_expr(inner)
    const char *inner;
{
    const char *s = inner ? inner : "";
    char *buf = (char *)malloc(strlen(s) + 4);
    if (!buf) return (char *)0;
    sprintf(buf, "$(%s)", s);
    return buf;
}

#line 230 "res.tab.c"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "res.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_RES_TOK_IDENT = 3,              /* RES_TOK_IDENT  */
  YYSYMBOL_RES_TOK_SHNAME = 4,             /* RES_TOK_SHNAME  */
  YYSYMBOL_RES_TOK_ASTR = 5,               /* RES_TOK_ASTR  */
  YYSYMBOL_RES_TOK_U8STR = 6,              /* RES_TOK_U8STR  */
  YYSYMBOL_RES_TOK_RAWSTR = 7,             /* RES_TOK_RAWSTR  */
  YYSYMBOL_RES_TOK_CMD = 8,                /* RES_TOK_CMD  */
  YYSYMBOL_RES_KW_INCLUDE = 9,             /* RES_KW_INCLUDE  */
  YYSYMBOL_RES_KW_IMPORT = 10,             /* RES_KW_IMPORT  */
  YYSYMBOL_RES_KW_INVOKE = 11,             /* RES_KW_INVOKE  */
  YYSYMBOL_RES_KW_U8 = 12,                 /* RES_KW_U8  */
  YYSYMBOL_RES_KW_PRINTF = 13,             /* RES_KW_PRINTF  */
  YYSYMBOL_RES_KW_PRINT = 14,              /* RES_KW_PRINT  */
  YYSYMBOL_RES_KW_PUTC = 15,               /* RES_KW_PUTC  */
  YYSYMBOL_RES_KW_DECLARE = 16,            /* RES_KW_DECLARE  */
  YYSYMBOL_RES_KW_FUN = 17,                /* RES_KW_FUN  */
  YYSYMBOL_RES_KW_RULE = 18,               /* RES_KW_RULE  */
  YYSYMBOL_RES_KW_AUTORULE = 19,           /* RES_KW_AUTORULE  */
  YYSYMBOL_RES_KW_FOR = 20,                /* RES_KW_FOR  */
  YYSYMBOL_RES_KW_IN = 21,                 /* RES_KW_IN  */
  YYSYMBOL_RES_KW_DONE = 22,               /* RES_KW_DONE  */
  YYSYMBOL_RES_KW_END = 23,                /* RES_KW_END  */
  YYSYMBOL_RES_TOK_ERR = 24,               /* RES_TOK_ERR  */
  YYSYMBOL_25_ = 25,                       /* ','  */
  YYSYMBOL_26_ = 26,                       /* ':'  */
  YYSYMBOL_27_ = 27,                       /* '$'  */
  YYSYMBOL_28_ = 28,                       /* '('  */
  YYSYMBOL_29_ = 29,                       /* ')'  */
  YYSYMBOL_30_ = 30,                       /* '='  */
  YYSYMBOL_31_ = 31,                       /* ';'  */
  YYSYMBOL_32_ = 32,                       /* '{'  */
  YYSYMBOL_33_ = 33,                       /* '}'  */
  YYSYMBOL_YYACCEPT = 34,                  /* $accept  */
  YYSYMBOL_program = 35,                   /* program  */
  YYSYMBOL_stmt_list = 36,                 /* stmt_list  */
  YYSYMBOL_decl_list = 37,                 /* decl_list  */
  YYSYMBOL_arg_list_opt = 38,              /* arg_list_opt  */
  YYSYMBOL_arg_list = 39,                  /* arg_list  */
  YYSYMBOL_dollar_parts = 40,              /* dollar_parts  */
  YYSYMBOL_rhs_expr = 41,                  /* rhs_expr  */
  YYSYMBOL_decl_item = 42,                 /* decl_item  */
  YYSYMBOL_dep_list = 43,                  /* dep_list  */
  YYSYMBOL_item_list = 44,                 /* item_list  */
  YYSYMBOL_invoke_tail = 45,               /* invoke_tail  */
  YYSYMBOL_stmt = 46                       /* stmt  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_uint8 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if !defined yyoverflow

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* !defined yyoverflow */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  55
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   185

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  34
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  13
/* YYNRULES -- Number of rules.  */
#define YYNRULES  74
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  175

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   279


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,    27,     2,     2,     2,
      28,    29,     2,     2,    25,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,    26,    31,
       2,    30,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,    32,     2,    33,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   172,   172,   183,   186,   201,   205,   219,   222,   226,
     234,   240,   246,   254,   265,   273,   281,   293,   297,   301,
     305,   314,   324,   331,   339,   347,   354,   370,   376,   382,
     394,   405,   417,   433,   437,   445,   453,   462,   469,   478,
     486,   496,   500,   508,   515,   526,   535,   541,   549,   558,
     568,   577,   587,   596,   604,   612,   620,   631,   639,   651,
     669,   676,   683,   689,   696,   701,   711,   720,   726,   733,
     739,   748,   755,   760,   765
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if YYDEBUG || 0
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "RES_TOK_IDENT",
  "RES_TOK_SHNAME", "RES_TOK_ASTR", "RES_TOK_U8STR", "RES_TOK_RAWSTR",
  "RES_TOK_CMD", "RES_KW_INCLUDE", "RES_KW_IMPORT", "RES_KW_INVOKE",
  "RES_KW_U8", "RES_KW_PRINTF", "RES_KW_PRINT", "RES_KW_PUTC",
  "RES_KW_DECLARE", "RES_KW_FUN", "RES_KW_RULE", "RES_KW_AUTORULE",
  "RES_KW_FOR", "RES_KW_IN", "RES_KW_DONE", "RES_KW_END", "RES_TOK_ERR",
  "','", "':'", "'$'", "'('", "')'", "'='", "';'", "'{'", "'}'", "$accept",
  "program", "stmt_list", "decl_list", "arg_list_opt", "arg_list",
  "dollar_parts", "rhs_expr", "decl_item", "dep_list", "item_list",
  "invoke_tail", "stmt", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-90)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
       5,    97,    36,    39,    80,    82,    53,    25,    90,   -25,
      23,    26,    37,    50,    28,   -90,   -90,    67,   -90,     5,
      54,    44,   -90,    47,    47,    47,    47,    47,    47,    47,
      44,    38,    41,    65,    10,    72,    77,    47,    87,    54,
      54,    88,    95,    98,   110,   -90,    99,   100,   101,     7,
      52,   107,   108,   114,   -90,   -90,   -90,    96,   111,    91,
     109,   -90,   112,   -90,   -90,   115,   106,   -90,   -90,   -90,
     -90,   -90,   -90,   -90,   116,   -90,   -90,   -90,   117,   118,
     -90,   -90,   -90,   120,   -90,   121,   122,   -90,   -90,   -90,
     123,   -90,   -90,   -90,   125,   126,   -90,   124,     7,     5,
       2,     3,   130,    91,    91,   -90,   128,    54,    42,   -90,
     -90,   -90,   -90,   -90,   -90,   -90,   -90,    44,    44,   129,
     -90,   131,   136,     5,   133,     5,   134,   113,   -90,   -90,
     -90,   132,    42,    42,   138,   137,   139,   -90,   140,   -90,
     141,     5,   142,     5,    74,    75,   143,   -90,   -90,   -90,
     -90,   -90,   -90,   -90,   145,   144,   147,   146,   113,   -90,
     113,   -90,   148,   -90,   150,   -90,   151,   -90,   -90,     5,
     -90,   -90,   152,   153,   -90
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       3,     0,    33,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    73,    74,     0,     2,     3,
       7,     0,    71,    33,    33,    33,    33,    33,    33,    33,
       0,     0,     0,     0,     0,     0,     0,    33,     0,     7,
       7,     0,     0,     0,     0,    64,     0,     0,     0,     5,
       0,     0,     0,     0,    72,     1,     4,    11,    10,     0,
       0,     8,    19,    17,    18,     0,     0,    34,    35,    36,
      40,    37,    38,    39,     0,    44,    54,    53,     0,     0,
      58,    57,    59,     0,    46,     0,     0,    60,    61,    63,
       0,    69,    68,    67,     0,     0,    24,     0,     5,     3,
       0,     0,     0,     0,     0,     9,     0,     7,     0,    42,
      43,    56,    55,    45,    66,    65,    62,     0,     0,     0,
       6,     0,    25,     3,     0,     3,     0,     0,    13,    12,
      70,     0,    14,     0,     0,     0,     0,    41,     0,    26,
       0,     3,     0,     3,    27,    28,     0,    21,    15,    16,
      20,    22,    23,    47,     0,     0,     0,     0,     0,    31,
       0,    32,     0,    52,     0,    50,     0,    29,    30,     3,
      51,    49,     0,     0,    48
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int8 yypgoto[] =
{
     -90,   -90,   -19,    43,   -37,   -55,   -31,   -29,   -90,   -89,
     -53,    86,   -90
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_uint8 yydefgoto[] =
{
       0,    17,    18,    97,    60,    61,   134,    66,    98,   124,
     146,    31,    19
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_uint8 yytable[] =
{
      56,    74,    85,    86,   105,   122,   122,    49,     1,     2,
      94,    95,   126,    78,     3,     4,     5,    79,     6,     7,
       8,     9,    10,    11,    12,    13,    50,    14,    15,    51,
      41,    42,    43,   139,   123,   125,    16,    44,    96,    23,
      52,    80,    32,    24,    25,   132,    33,    62,   128,   129,
      23,    63,    64,    53,    24,    25,    45,    57,    39,    54,
      40,    58,    26,    27,    28,    29,    30,    55,   133,    75,
     131,    65,    76,    26,    27,    28,    29,   144,   144,    59,
     121,   145,   145,    34,    99,    36,    37,    35,   135,   136,
      38,   159,   161,    46,    57,    47,    77,    48,    58,   158,
     160,   148,   149,    81,   140,   167,   142,   168,    82,    67,
      68,    69,    70,    71,    72,    73,   144,    90,    84,    87,
     145,   103,   155,    83,   157,    20,    88,    21,    22,    89,
      91,    92,    93,   100,   101,   102,   104,   109,   106,   122,
     107,   120,     0,   108,     0,     0,     0,   110,   111,   112,
     172,   113,   114,   115,   116,   117,   118,   119,   127,   130,
     137,   147,     0,     0,   138,   141,   143,   150,   151,     0,
     152,   153,   162,     0,   154,   156,   163,   164,   165,   166,
     169,   170,   171,     0,   174,   173
};

static const yytype_int16 yycheck[] =
{
      19,    30,    39,    40,    59,     3,     3,    32,     3,     4,
       3,     4,   101,     3,     9,    10,    11,     7,    13,    14,
      15,    16,    17,    18,    19,    20,     3,    22,    23,     3,
       5,     6,     7,   122,    32,    32,    31,    12,    31,     3,
       3,    31,     3,     7,     8,     3,     7,     3,   103,   104,
       3,     7,     8,     3,     7,     8,    31,     3,     5,    31,
       7,     7,    26,    27,    28,    29,    30,     0,    26,    31,
     107,    27,    31,    26,    27,    28,    29,     3,     3,    25,
      99,     7,     7,     3,    32,     3,     4,     7,   117,   118,
       8,   144,   145,     3,     3,     5,    31,     7,     7,    25,
      25,   132,   133,    31,   123,   158,   125,   160,    31,    23,
      24,    25,    26,    27,    28,    29,     3,     7,    31,    31,
       7,    25,   141,    37,   143,    28,    31,    30,    31,    31,
      31,    31,    31,    26,    26,    21,    25,    31,    29,     3,
      28,    98,    -1,    28,    -1,    -1,    -1,    31,    31,    31,
     169,    31,    31,    31,    31,    30,    30,    33,    28,    31,
      31,    29,    -1,    -1,    33,    32,    32,    29,    31,    -1,
      31,    31,    29,    -1,    33,    33,    31,    33,    31,    33,
      32,    31,    31,    -1,    31,    33
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,     3,     4,     9,    10,    11,    13,    14,    15,    16,
      17,    18,    19,    20,    22,    23,    31,    35,    36,    46,
      28,    30,    31,     3,     7,     8,    26,    27,    28,    29,
      30,    45,     3,     7,     3,     7,     3,     4,     8,     5,
       7,     5,     6,     7,    12,    31,     3,     5,     7,    32,
       3,     3,     3,     3,    31,     0,    36,     3,     7,    25,
      38,    39,     3,     7,     8,    27,    41,    45,    45,    45,
      45,    45,    45,    45,    41,    31,    31,    31,     3,     7,
      31,    31,    31,    45,    31,    38,    38,    31,    31,    31,
       7,    31,    31,    31,     3,     4,    31,    37,    42,    32,
      26,    26,    21,    25,    25,    39,    29,    28,    28,    31,
      31,    31,    31,    31,    31,    31,    31,    30,    30,    33,
      37,    36,     3,    32,    43,    32,    43,    28,    39,    39,
      31,    38,     3,    26,    40,    41,    41,    31,    33,    43,
      36,    32,    36,    32,     3,     7,    44,    29,    40,    40,
      29,    31,    31,    31,    33,    36,    33,    36,    25,    44,
      25,    44,    29,    31,    33,    31,    33,    44,    44,    32,
      31,    31,    36,    33,    31
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    34,    35,    36,    36,    37,    37,    38,    38,    38,
      39,    39,    39,    39,    40,    40,    40,    41,    41,    41,
      41,    41,    42,    42,    42,    43,    43,    44,    44,    44,
      44,    44,    44,    45,    45,    45,    45,    45,    45,    45,
      45,    46,    46,    46,    46,    46,    46,    46,    46,    46,
      46,    46,    46,    46,    46,    46,    46,    46,    46,    46,
      46,    46,    46,    46,    46,    46,    46,    46,    46,    46,
      46,    46,    46,    46,    46
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     1,     0,     2,     0,     2,     0,     1,     2,
       1,     1,     3,     3,     1,     2,     2,     1,     1,     1,
       4,     4,     4,     4,     1,     1,     2,     1,     1,     3,
       3,     2,     2,     0,     2,     2,     2,     2,     2,     2,
       2,     5,     4,     4,     3,     4,     3,     6,    10,     8,
       7,     8,     7,     3,     3,     4,     4,     3,     3,     3,
       3,     3,     4,     3,     2,     4,     4,     3,     3,     3,
       5,     2,     2,     1,     1
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)]);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif






/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep)
{
  YY_USE (yyvaluep);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* program: stmt_list  */
#line 173 "res.y"
        {
            rv_res_prog = (yyvsp[0].stmt);
            (yyval.stmt) = (yyvsp[0].stmt);

        }
#line 1373 "res.tab.c"
    break;

  case 3: /* stmt_list: %empty  */
#line 183 "res.y"
        {
            (yyval.stmt) = (rv_stmt_t *)0;
        }
#line 1381 "res.tab.c"
    break;

  case 4: /* stmt_list: stmt stmt_list  */
#line 187 "res.y"
        {
            if ((yyvsp[-1].stmt)) {
                rv_stmt_t *tail = (yyvsp[-1].stmt);
                while (tail->next) tail = tail->next;
                tail->next = (yyvsp[0].stmt);
                (yyval.stmt) = (yyvsp[-1].stmt);
            } else {
                (yyval.stmt) = (yyvsp[0].stmt);
            }
        }
#line 1396 "res.tab.c"
    break;

  case 5: /* decl_list: %empty  */
#line 201 "res.y"
        {
            (yyval.stmt) = (rv_stmt_t *)0;

        }
#line 1405 "res.tab.c"
    break;

  case 6: /* decl_list: decl_item decl_list  */
#line 206 "res.y"
        {
            if ((yyvsp[-1].stmt)) {
                (yyvsp[-1].stmt)->next = (yyvsp[0].stmt);
                (yyval.stmt) = (yyvsp[-1].stmt);
            } else {

                (yyval.stmt) = (yyvsp[0].stmt);
            }
        }
#line 1419 "res.tab.c"
    break;

  case 7: /* arg_list_opt: %empty  */
#line 219 "res.y"
        {
            (yyval.slist) = (rv_str_list_t *)0;
        }
#line 1427 "res.tab.c"
    break;

  case 8: /* arg_list_opt: arg_list  */
#line 223 "res.y"
        {
            (yyval.slist) = (yyvsp[0].slist);
        }
#line 1435 "res.tab.c"
    break;

  case 9: /* arg_list_opt: ',' arg_list  */
#line 228 "res.y"
        {
            (yyval.slist) = (yyvsp[0].slist);
        }
#line 1443 "res.tab.c"
    break;

  case 10: /* arg_list: RES_TOK_RAWSTR  */
#line 235 "res.y"
        {
            (yyval.slist) = rv_str_list_new((yyvsp[0].str));
            free((yyvsp[0].str));
            if (!(yyval.slist)) YYABORT;
        }
#line 1453 "res.tab.c"
    break;

  case 11: /* arg_list: RES_TOK_IDENT  */
#line 241 "res.y"
        {
            (yyval.slist) = rv_str_list_new((yyvsp[0].str));
            free((yyvsp[0].str));
            if (!(yyval.slist)) YYABORT;
        }
#line 1463 "res.tab.c"
    break;

  case 12: /* arg_list: RES_TOK_RAWSTR ',' arg_list  */
#line 247 "res.y"
        {
            rv_str_list_t *n = rv_str_list_new((yyvsp[-2].str));
            free((yyvsp[-2].str));
            if (!n) { rv_str_list_free((yyvsp[0].slist)); YYABORT; }
            n->next = (yyvsp[0].slist);
            (yyval.slist) = n;
        }
#line 1475 "res.tab.c"
    break;

  case 13: /* arg_list: RES_TOK_IDENT ',' arg_list  */
#line 255 "res.y"
        {
            rv_str_list_t *n = rv_str_list_new((yyvsp[-2].str));
            free((yyvsp[-2].str));
            if (!n) { rv_str_list_free((yyvsp[0].slist)); YYABORT; }
            n->next = (yyvsp[0].slist);
            (yyval.slist) = n;
        }
#line 1487 "res.tab.c"
    break;

  case 14: /* dollar_parts: RES_TOK_IDENT  */
#line 266 "res.y"
        {

            (yyval.slist) = rv_str_list_new((yyvsp[0].str));

            free((yyvsp[0].str));
            if (!(yyval.slist)) YYABORT;
        }
#line 1499 "res.tab.c"
    break;

  case 15: /* dollar_parts: RES_TOK_IDENT dollar_parts  */
#line 274 "res.y"
        {
            rv_str_list_t *n = rv_str_list_new((yyvsp[-1].str));
            free((yyvsp[-1].str));
            if (!n) { rv_str_list_free((yyvsp[0].slist)); YYABORT; }
            n->next = (yyvsp[0].slist);
            (yyval.slist) = n;
        }
#line 1511 "res.tab.c"
    break;

  case 16: /* dollar_parts: ':' dollar_parts  */
#line 283 "res.y"
        {
            rv_str_list_t *n = rv_str_list_new(":");

            if (!n) { rv_str_list_free((yyvsp[0].slist)); YYABORT; }
            n->next = (yyvsp[0].slist);
            (yyval.slist) = n;
        }
#line 1523 "res.tab.c"
    break;

  case 17: /* rhs_expr: RES_TOK_RAWSTR  */
#line 294 "res.y"
        {
            (yyval.str) = (yyvsp[0].str);
        }
#line 1531 "res.tab.c"
    break;

  case 18: /* rhs_expr: RES_TOK_CMD  */
#line 298 "res.y"
        {
            (yyval.str) = (yyvsp[0].str);
        }
#line 1539 "res.tab.c"
    break;

  case 19: /* rhs_expr: RES_TOK_IDENT  */
#line 302 "res.y"
        {
            (yyval.str) = (yyvsp[0].str);
        }
#line 1547 "res.tab.c"
    break;

  case 20: /* rhs_expr: '$' '(' dollar_parts ')'  */
#line 306 "res.y"
        {
            char *joined = rv_join_space((yyvsp[-1].slist));
            rv_str_list_free((yyvsp[-1].slist));
            if (!joined) YYABORT;
            (yyval.str) = rv_format_dollar_expr(joined);
            free(joined);
            if (!(yyval.str)) YYABORT;
        }
#line 1560 "res.tab.c"
    break;

  case 21: /* rhs_expr: RES_TOK_IDENT '(' arg_list_opt ')'  */
#line 315 "res.y"
        {
            (yyval.str) = rv_format_fn_call((yyvsp[-3].str), (yyvsp[-1].slist));
            rv_str_list_free((yyvsp[-1].slist));
            free((yyvsp[-3].str));
            if (!(yyval.str)) YYABORT;
        }
#line 1571 "res.tab.c"
    break;

  case 22: /* decl_item: RES_TOK_IDENT '=' rhs_expr ';'  */
#line 325 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_ASSIGN, (yyvsp[-3].str), (yyvsp[-1].str));
            free((yyvsp[-3].str));
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 1582 "res.tab.c"
    break;

  case 23: /* decl_item: RES_TOK_SHNAME '=' rhs_expr ';'  */
#line 332 "res.y"
        {

            (yyval.stmt) = rv_stmt_new(RV_STMT_SHORTHAND, (yyvsp[-3].str), (yyvsp[-1].str));
            free((yyvsp[-3].str));
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 1594 "res.tab.c"
    break;

  case 24: /* decl_item: ';'  */
#line 341 "res.y"
        {
            (yyval.stmt) = (rv_stmt_t *)0;
        }
#line 1602 "res.tab.c"
    break;

  case 25: /* dep_list: RES_TOK_IDENT  */
#line 348 "res.y"
        {
            (yyval.slist) = rv_str_list_new((yyvsp[0].str));
            free((yyvsp[0].str));
            if (!(yyval.slist)) YYABORT;
        }
#line 1612 "res.tab.c"
    break;

  case 26: /* dep_list: RES_TOK_IDENT dep_list  */
#line 355 "res.y"
        {
            rv_str_list_t *node = rv_str_list_new((yyvsp[-1].str));
            free((yyvsp[-1].str));
            if (!node) {

                rv_str_list_free((yyvsp[0].slist));
                YYABORT;

            }
            node->next = (yyvsp[0].slist);
            (yyval.slist) = node;
        }
#line 1629 "res.tab.c"
    break;

  case 27: /* item_list: RES_TOK_IDENT  */
#line 371 "res.y"
        {
            (yyval.slist) = rv_str_list_new((yyvsp[0].str));
            free((yyvsp[0].str));
            if (!(yyval.slist)) YYABORT;
        }
#line 1639 "res.tab.c"
    break;

  case 28: /* item_list: RES_TOK_RAWSTR  */
#line 377 "res.y"
        {
            (yyval.slist) = rv_str_list_new((yyvsp[0].str));
            free((yyvsp[0].str));
            if (!(yyval.slist)) YYABORT;
        }
#line 1649 "res.tab.c"
    break;

  case 29: /* item_list: RES_TOK_IDENT ',' item_list  */
#line 383 "res.y"
        {
            rv_str_list_t *node = rv_str_list_new((yyvsp[-2].str));
            free((yyvsp[-2].str));
            if (!node) {
                rv_str_list_free((yyvsp[0].slist));
                YYABORT;
            }
            node->next = (yyvsp[0].slist);
            (yyval.slist) = node;

        }
#line 1665 "res.tab.c"
    break;

  case 30: /* item_list: RES_TOK_RAWSTR ',' item_list  */
#line 395 "res.y"
        {
            rv_str_list_t *node = rv_str_list_new((yyvsp[-2].str));
            free((yyvsp[-2].str));
            if (!node) {
                rv_str_list_free((yyvsp[0].slist));
                YYABORT;
            }
            node->next = (yyvsp[0].slist);
            (yyval.slist) = node;
        }
#line 1680 "res.tab.c"
    break;

  case 31: /* item_list: RES_TOK_IDENT item_list  */
#line 406 "res.y"
        {
            rv_str_list_t *node = rv_str_list_new((yyvsp[-1].str));
            free((yyvsp[-1].str));

            if (!node) {
                rv_str_list_free((yyvsp[0].slist));
                YYABORT;
            }
            node->next = (yyvsp[0].slist);
            (yyval.slist) = node;
        }
#line 1696 "res.tab.c"
    break;

  case 32: /* item_list: RES_TOK_RAWSTR item_list  */
#line 418 "res.y"
        {
            rv_str_list_t *node = rv_str_list_new((yyvsp[-1].str));
            free((yyvsp[-1].str));
            if (!node) {
                rv_str_list_free((yyvsp[0].slist));
                YYABORT;
            }
            node->next = (yyvsp[0].slist);
            (yyval.slist) = node;
        }
#line 1711 "res.tab.c"
    break;

  case 33: /* invoke_tail: %empty  */
#line 433 "res.y"
        {
            (yyval.slist) = (rv_str_list_t *)0;
        }
#line 1719 "res.tab.c"
    break;

  case 34: /* invoke_tail: RES_TOK_IDENT invoke_tail  */
#line 438 "res.y"
        {
            rv_str_list_t *n = rv_str_list_new((yyvsp[-1].str));
            free((yyvsp[-1].str));
            if (!n) { rv_str_list_free((yyvsp[0].slist)); YYABORT; }
            n->next = (yyvsp[0].slist);
            (yyval.slist) = n;
        }
#line 1731 "res.tab.c"
    break;

  case 35: /* invoke_tail: RES_TOK_RAWSTR invoke_tail  */
#line 446 "res.y"
        {
            rv_str_list_t *n = rv_str_list_new((yyvsp[-1].str));
            free((yyvsp[-1].str));
            if (!n) { rv_str_list_free((yyvsp[0].slist)); YYABORT; }
            n->next = (yyvsp[0].slist);
            (yyval.slist) = n;
        }
#line 1743 "res.tab.c"
    break;

  case 36: /* invoke_tail: RES_TOK_CMD invoke_tail  */
#line 454 "res.y"
        {
            rv_str_list_t *n = rv_str_list_new((yyvsp[-1].str));
            free((yyvsp[-1].str));
            if (!n) { rv_str_list_free((yyvsp[0].slist)); YYABORT; }

            n->next = (yyvsp[0].slist);
            (yyval.slist) = n;
        }
#line 1756 "res.tab.c"
    break;

  case 37: /* invoke_tail: '$' invoke_tail  */
#line 463 "res.y"
        {
            rv_str_list_t *n = rv_str_list_new("$");
            if (!n) { rv_str_list_free((yyvsp[0].slist)); YYABORT; }
            n->next = (yyvsp[0].slist);
            (yyval.slist) = n;
        }
#line 1767 "res.tab.c"
    break;

  case 38: /* invoke_tail: '(' invoke_tail  */
#line 470 "res.y"
        {
            rv_str_list_t *n = rv_str_list_new("(");
            if (!n) { rv_str_list_free((yyvsp[0].slist)); YYABORT; }
            n->next = (yyvsp[0].slist);

            (yyval.slist) = n;

        }
#line 1780 "res.tab.c"
    break;

  case 39: /* invoke_tail: ')' invoke_tail  */
#line 480 "res.y"
        {
            rv_str_list_t *n = rv_str_list_new(")");
            if (!n) { rv_str_list_free((yyvsp[0].slist)); YYABORT; }
            n->next = (yyvsp[0].slist);
            (yyval.slist) = n;
        }
#line 1791 "res.tab.c"
    break;

  case 40: /* invoke_tail: ':' invoke_tail  */
#line 487 "res.y"
        {
            rv_str_list_t *n = rv_str_list_new(":");
            if (!n) { rv_str_list_free((yyvsp[0].slist)); YYABORT; }
            n->next = (yyvsp[0].slist);
            (yyval.slist) = n;
        }
#line 1802 "res.tab.c"
    break;

  case 41: /* stmt: RES_KW_DECLARE '{' decl_list '}' ';'  */
#line 497 "res.y"
        {
            (yyval.stmt) = (yyvsp[-2].stmt);
        }
#line 1810 "res.tab.c"
    break;

  case 42: /* stmt: RES_TOK_IDENT '=' rhs_expr ';'  */
#line 501 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_ASSIGN, (yyvsp[-3].str), (yyvsp[-1].str));
            free((yyvsp[-3].str));

            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 1822 "res.tab.c"
    break;

  case 43: /* stmt: RES_TOK_SHNAME '=' rhs_expr ';'  */
#line 509 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_SHORTHAND, (yyvsp[-3].str), (yyvsp[-1].str));
            free((yyvsp[-3].str));
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 1833 "res.tab.c"
    break;

  case 44: /* stmt: RES_TOK_SHNAME invoke_tail ';'  */
#line 516 "res.y"
        {

            char *joined = rv_join_space((yyvsp[-1].slist));
            rv_str_list_free((yyvsp[-1].slist));

            (yyval.stmt) = rv_stmt_new(RV_STMT_CALL, (yyvsp[-2].str), joined ? joined : "");
            free((yyvsp[-2].str));
            if (joined) free(joined);
            if (!(yyval.stmt)) YYABORT;
        }
#line 1848 "res.tab.c"
    break;

  case 45: /* stmt: RES_KW_INVOKE RES_TOK_SHNAME invoke_tail ';'  */
#line 527 "res.y"
        {
            char *joined = rv_join_space((yyvsp[-1].slist));
            rv_str_list_free((yyvsp[-1].slist));
            (yyval.stmt) = rv_stmt_new(RV_STMT_PINVOKE, (yyvsp[-2].str), joined ? joined : "");
            free((yyvsp[-2].str));
            if (joined) free(joined);
            if (!(yyval.stmt)) YYABORT;
        }
#line 1861 "res.tab.c"
    break;

  case 46: /* stmt: RES_KW_INVOKE RES_TOK_CMD ';'  */
#line 536 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_PINVOKE, (yyvsp[-1].str), (const char *)0);
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 1871 "res.tab.c"
    break;

  case 47: /* stmt: RES_KW_FUN RES_TOK_IDENT '{' stmt_list '}' ';'  */
#line 542 "res.y"
        {
            rv_stmt_t *f = rv_stmt_new(RV_STMT_FUN_DEF, (yyvsp[-4].str), (const char *)0);
            free((yyvsp[-4].str));
            if (!f) { rv_stmt_free((yyvsp[-2].stmt)); YYABORT; }
            f->body = (yyvsp[-2].stmt);
            (yyval.stmt) = f;
        }
#line 1883 "res.tab.c"
    break;

  case 48: /* stmt: RES_KW_FOR RES_TOK_IDENT RES_KW_IN '(' item_list ')' '{' stmt_list '}' ';'  */
#line 550 "res.y"
        {
            rv_stmt_t *lp = rv_stmt_new(RV_STMT_FOR, (yyvsp[-8].str), (const char *)0);
            free((yyvsp[-8].str));
            if (!lp) { rv_str_list_free((yyvsp[-5].slist)); rv_stmt_free((yyvsp[-2].stmt)); YYABORT; }
            lp->deps = (yyvsp[-5].slist);
            lp->body = (yyvsp[-2].stmt);
            (yyval.stmt) = lp;
        }
#line 1896 "res.tab.c"
    break;

  case 49: /* stmt: RES_KW_AUTORULE RES_TOK_IDENT ':' dep_list '{' stmt_list '}' ';'  */
#line 559 "res.y"
        {
            rv_stmt_t *ar = rv_stmt_new(RV_STMT_AUTORULE, (yyvsp[-6].str), (const char *)0);

            free((yyvsp[-6].str));
            if (!ar) { rv_str_list_free((yyvsp[-4].slist)); rv_stmt_free((yyvsp[-2].stmt)); YYABORT; }
            ar->deps = (yyvsp[-4].slist);
            ar->body = (yyvsp[-2].stmt);
            (yyval.stmt) = ar;
        }
#line 1910 "res.tab.c"
    break;

  case 50: /* stmt: RES_KW_AUTORULE RES_TOK_IDENT ':' '{' stmt_list '}' ';'  */
#line 569 "res.y"
        {
            rv_stmt_t *ar = rv_stmt_new(RV_STMT_AUTORULE, (yyvsp[-5].str), (const char *)0);
            free((yyvsp[-5].str));

            if (!ar) { rv_stmt_free((yyvsp[-2].stmt)); YYABORT; }
            ar->body = (yyvsp[-2].stmt);
            (yyval.stmt) = ar;
        }
#line 1923 "res.tab.c"
    break;

  case 51: /* stmt: RES_KW_RULE RES_TOK_IDENT ':' dep_list '{' stmt_list '}' ';'  */
#line 578 "res.y"
        {
            rv_stmt_t *r = rv_stmt_new(RV_STMT_RULE, (yyvsp[-6].str), (const char *)0);

            free((yyvsp[-6].str));
            if (!r) { rv_str_list_free((yyvsp[-4].slist)); rv_stmt_free((yyvsp[-2].stmt)); YYABORT; }
            r->deps = (yyvsp[-4].slist);
            r->body = (yyvsp[-2].stmt);
            (yyval.stmt) = r;
        }
#line 1937 "res.tab.c"
    break;

  case 52: /* stmt: RES_KW_RULE RES_TOK_IDENT ':' '{' stmt_list '}' ';'  */
#line 588 "res.y"
        {
            rv_stmt_t *r = rv_stmt_new(RV_STMT_RULE, (yyvsp[-5].str), (const char *)0);

            free((yyvsp[-5].str));
            if (!r) { rv_stmt_free((yyvsp[-2].stmt)); YYABORT; }
            r->body = (yyvsp[-2].stmt);
            (yyval.stmt) = r;
        }
#line 1950 "res.tab.c"
    break;

  case 53: /* stmt: RES_KW_INCLUDE RES_TOK_RAWSTR ';'  */
#line 597 "res.y"
        {

            (yyval.stmt) = rv_stmt_new(RV_STMT_IMPORT, (yyvsp[-1].str), (const char *)0);
            free((yyvsp[-1].str));

            if (!(yyval.stmt)) YYABORT;
        }
#line 1962 "res.tab.c"
    break;

  case 54: /* stmt: RES_KW_INCLUDE RES_TOK_IDENT ';'  */
#line 605 "res.y"
        {
            const char *p = (yyvsp[-1].str);
            if (p[0] == '@') p++;
            (yyval.stmt) = rv_stmt_new(RV_STMT_IMPORT, p, (const char *)0);
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 1974 "res.tab.c"
    break;

  case 55: /* stmt: RES_KW_IMPORT RES_TOK_IDENT RES_TOK_RAWSTR ';'  */
#line 613 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_IMPORT, (yyvsp[-1].str), (yyvsp[-2].str));
            free((yyvsp[-2].str));
            free((yyvsp[-1].str));

            if (!(yyval.stmt)) YYABORT;
        }
#line 1986 "res.tab.c"
    break;

  case 56: /* stmt: RES_KW_IMPORT RES_TOK_IDENT RES_TOK_IDENT ';'  */
#line 621 "res.y"
        {
            const char *p = (yyvsp[-1].str);

            if (p[0] == '@') p++;
            (yyval.stmt) = rv_stmt_new(RV_STMT_IMPORT, p, (yyvsp[-2].str));
            free((yyvsp[-2].str));

            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 2001 "res.tab.c"
    break;

  case 57: /* stmt: RES_KW_IMPORT RES_TOK_RAWSTR ';'  */
#line 632 "res.y"
        {
            char *ns = rv_derive_ns((yyvsp[-1].str));(yyval.stmt) = rv_stmt_new(RV_STMT_IMPORT, (yyvsp[-1].str), ns);
            if (ns) free(ns);
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;

        }
#line 2013 "res.tab.c"
    break;

  case 58: /* stmt: RES_KW_IMPORT RES_TOK_IDENT ';'  */
#line 641 "res.y"
        {
            const char *p = (yyvsp[-1].str);
            char *ns;
            if (p[0] == '@') p++;
            ns = rv_derive_ns(p);
            (yyval.stmt) = rv_stmt_new(RV_STMT_IMPORT, p, ns);
            if (ns) free(ns);
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 2028 "res.tab.c"
    break;

  case 59: /* stmt: RES_KW_INVOKE RES_TOK_IDENT ';'  */
#line 652 "res.y"
        {
            char *colon = strchr((yyvsp[-1].str), ':');

            const char *fpart = (yyvsp[-1].str);

            const char *spart = (const char *)0;
            if (fpart[0] == '@') fpart++;
            if (colon) {
                *colon = '\0';

                spart = colon + 1;
            }
            (yyval.stmt) = rv_stmt_new(RV_STMT_INVOKE, fpart, spart);
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;

        }
#line 2050 "res.tab.c"
    break;

  case 60: /* stmt: RES_KW_PRINT RES_TOK_ASTR ';'  */
#line 670 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_PRINT, (yyvsp[-1].str), "A");

            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 2061 "res.tab.c"
    break;

  case 61: /* stmt: RES_KW_PRINT RES_TOK_U8STR ';'  */
#line 677 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_PRINT, (yyvsp[-1].str), "U8");
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;

        }
#line 2072 "res.tab.c"
    break;

  case 62: /* stmt: RES_KW_PRINT RES_KW_U8 RES_TOK_RAWSTR ';'  */
#line 684 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_PRINT, (yyvsp[-1].str), "U8");
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 2082 "res.tab.c"
    break;

  case 63: /* stmt: RES_KW_PRINT RES_TOK_RAWSTR ';'  */
#line 690 "res.y"
        {
            /* Default print encoding is ASCII (print A"...") */
            (yyval.stmt) = rv_stmt_new(RV_STMT_PRINT, (yyvsp[-1].str), "A");
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 2093 "res.tab.c"
    break;

  case 64: /* stmt: RES_KW_PRINT ';'  */
#line 697 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_PRINT, "", "A");
            if (!(yyval.stmt)) YYABORT;
        }
#line 2102 "res.tab.c"
    break;

  case 65: /* stmt: RES_KW_PRINTF RES_TOK_RAWSTR arg_list_opt ';'  */
#line 702 "res.y"
        {
            char *joined = rv_join_space((yyvsp[-1].slist));
            rv_str_list_free((yyvsp[-1].slist));(yyval.stmt) = rv_stmt_new(RV_STMT_PRINT_ERR, (yyvsp[-2].str), joined ? joined : "");
            free((yyvsp[-2].str));

            if (joined) free(joined);
            if (!(yyval.stmt)) YYABORT;

        }
#line 2116 "res.tab.c"
    break;

  case 66: /* stmt: RES_KW_PRINTF RES_TOK_ASTR arg_list_opt ';'  */
#line 712 "res.y"
        {
            char *joined = rv_join_space((yyvsp[-1].slist));

            rv_str_list_free((yyvsp[-1].slist));(yyval.stmt) = rv_stmt_new(RV_STMT_PRINT_ERR, (yyvsp[-2].str), joined ? joined : "");
            free((yyvsp[-2].str));
            if (joined) free(joined);
            if (!(yyval.stmt)) YYABORT;
        }
#line 2129 "res.tab.c"
    break;

  case 67: /* stmt: RES_KW_PUTC RES_TOK_RAWSTR ';'  */
#line 721 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_PRINT_ERR, (yyvsp[-1].str), "PUTC");
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 2139 "res.tab.c"
    break;

  case 68: /* stmt: RES_KW_PUTC RES_TOK_ASTR ';'  */
#line 728 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_PRINT_ERR, (yyvsp[-1].str), "PUTC");
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 2149 "res.tab.c"
    break;

  case 69: /* stmt: RES_KW_PUTC RES_TOK_IDENT ';'  */
#line 734 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_PRINT_ERR, (yyvsp[-1].str), "PUTC");
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;
        }
#line 2159 "res.tab.c"
    break;

  case 70: /* stmt: RES_TOK_IDENT '(' arg_list_opt ')' ';'  */
#line 740 "res.y"
        {
            char *joined = rv_join_space((yyvsp[-2].slist));
            rv_str_list_free((yyvsp[-2].slist));(yyval.stmt) = rv_stmt_new(RV_STMT_CALL, (yyvsp[-4].str), joined ? joined : "");
            free((yyvsp[-4].str));
            if (joined) free(joined);

            if (!(yyval.stmt)) YYABORT;
        }
#line 2172 "res.tab.c"
    break;

  case 71: /* stmt: RES_TOK_IDENT ';'  */
#line 749 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_CALL, (yyvsp[-1].str), "");
            free((yyvsp[-1].str));
            if (!(yyval.stmt)) YYABORT;

        }
#line 2183 "res.tab.c"
    break;

  case 72: /* stmt: RES_KW_DONE ';'  */
#line 756 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_DONE, (const char *)0, (const char *)0);
            if (!(yyval.stmt)) YYABORT;
        }
#line 2192 "res.tab.c"
    break;

  case 73: /* stmt: RES_KW_END  */
#line 761 "res.y"
        {
            (yyval.stmt) = rv_stmt_new(RV_STMT_DONE, (const char *)0, (const char *)0);
            if (!(yyval.stmt)) YYABORT;
        }
#line 2201 "res.tab.c"
    break;

  case 74: /* stmt: ';'  */
#line 766 "res.y"
        {
            (yyval.stmt) = (rv_stmt_t *)0;
        }
#line 2209 "res.tab.c"
    break;


#line 2213 "res.tab.c"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      yyerror (YY_("syntax error"));
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

#line 771 "res.y"


void rv_res_error(msg)
    const char *msg;
{
    fprintf(stderr, "roosevelt: %s at line %d near '%s'\n",

            msg ? msg : "syntax error",
            rv_res_lineno,
            rv_res_text ? rv_res_text : "");
}
