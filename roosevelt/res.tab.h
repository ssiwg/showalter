/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison interface for Yacc-like parsers in C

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

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

#ifndef YY_RV_RES_RES_TAB_H_INCLUDED
# define YY_RV_RES_RES_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int rv_res_debug;
#endif

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    RES_TOK_IDENT = 258,           /* RES_TOK_IDENT  */
    RES_TOK_SHNAME = 259,          /* RES_TOK_SHNAME  */
    RES_TOK_ASTR = 260,            /* RES_TOK_ASTR  */
    RES_TOK_U8STR = 261,           /* RES_TOK_U8STR  */
    RES_TOK_RAWSTR = 262,          /* RES_TOK_RAWSTR  */
    RES_TOK_CMD = 263,             /* RES_TOK_CMD  */
    RES_KW_INCLUDE = 264,          /* RES_KW_INCLUDE  */
    RES_KW_IMPORT = 265,           /* RES_KW_IMPORT  */
    RES_KW_INVOKE = 266,           /* RES_KW_INVOKE  */
    RES_KW_U8 = 267,               /* RES_KW_U8  */
    RES_KW_PRINTF = 268,           /* RES_KW_PRINTF  */
    RES_KW_PRINT = 269,            /* RES_KW_PRINT  */
    RES_KW_PUTC = 270,             /* RES_KW_PUTC  */
    RES_KW_DECLARE = 271,          /* RES_KW_DECLARE  */
    RES_KW_FUN = 272,              /* RES_KW_FUN  */
    RES_KW_RULE = 273,             /* RES_KW_RULE  */
    RES_KW_AUTORULE = 274,         /* RES_KW_AUTORULE  */
    RES_KW_FOR = 275,              /* RES_KW_FOR  */
    RES_KW_IN = 276,               /* RES_KW_IN  */
    RES_KW_DONE = 277,             /* RES_KW_DONE  */
    RES_KW_END = 278,              /* RES_KW_END  */
    RES_TOK_ERR = 279              /* RES_TOK_ERR  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif
/* Token kinds.  */
#define YYEMPTY -2
#define YYEOF 0
#define YYerror 256
#define YYUNDEF 257
#define RES_TOK_IDENT 258
#define RES_TOK_SHNAME 259
#define RES_TOK_ASTR 260
#define RES_TOK_U8STR 261
#define RES_TOK_RAWSTR 262
#define RES_TOK_CMD 263
#define RES_KW_INCLUDE 264
#define RES_KW_IMPORT 265
#define RES_KW_INVOKE 266
#define RES_KW_U8 267
#define RES_KW_PRINTF 268
#define RES_KW_PRINT 269
#define RES_KW_PUTC 270
#define RES_KW_DECLARE 271
#define RES_KW_FUN 272
#define RES_KW_RULE 273
#define RES_KW_AUTORULE 274
#define RES_KW_FOR 275
#define RES_KW_IN 276
#define RES_KW_DONE 277
#define RES_KW_END 278
#define RES_TOK_ERR 279

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 153 "res.y"

    char          *str;
    rv_stmt_t     *stmt;
    rv_str_list_t *slist;

#line 121 "res.tab.h"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE rv_res_lval;


int rv_res_parse (void);


#endif /* !YY_RV_RES_RES_TAB_H_INCLUDED  */
