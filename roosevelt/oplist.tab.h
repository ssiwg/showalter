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

#ifndef YY_RV_OPLIST_TAB_H_INCLUDED
# define YY_RV_OPLIST_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef RV_DEBUG
# if defined YYDEBUG
#if YYDEBUG
#   define RV_DEBUG 1
#  else
#   define RV_DEBUG 0
#  endif
# else /* ! defined YYDEBUG */
#  define RV_DEBUG 0
# endif /* ! defined YYDEBUG */
#endif  /* ! defined RV_DEBUG */
#if RV_DEBUG
extern int rv_debug;
#endif

/* Token kinds.  */
#ifndef RV_TOKENTYPE
# define RV_TOKENTYPE
  enum rv_tokentype
  {
    RV_EMPTY = -2,
    RV_EOF = 0,                    /* "end of file"  */
    RV_error = 256,                /* error  */
    RV_UNDEF = 257,                /* "invalid token"  */
    RV_TOK_STR = 258,              /* RV_TOK_STR  */
    RV_TOK_ERR = 259               /* RV_TOK_ERR  */
  };
  typedef enum rv_tokentype rv_token_kind_t;
#endif

/* Value type.  */
#if ! defined RV_STYPE && ! defined RV_STYPE_IS_DECLARED
union RV_STYPE
{
#line 16 "oplist.y"

    struct {
        char  *ptr;
        rv_u32 len;
    } str;

    rv_plist_t *node;
    rv_kv_t    *kv;

#line 86 "oplist.tab.h"

};
typedef union RV_STYPE RV_STYPE;
# define RV_STYPE_IS_TRIVIAL 1
# define RV_STYPE_IS_DECLARED 1
#endif


extern RV_STYPE rv_lval;


int rv_parse (void);


#endif /* !YY_RV_OPLIST_TAB_H_INCLUDED  */
