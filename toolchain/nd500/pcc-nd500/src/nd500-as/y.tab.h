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

#ifndef YY_YY_Y_TAB_H_INCLUDED
# define YY_YY_Y_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yydebug;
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
    NAME = 258,                    /* NAME  */
    LABEL = 259,                   /* LABEL  */
    INSTR = 260,                   /* INSTR  */
    INTNUM = 261,                  /* INTNUM  */
    BIGNUM = 262,                  /* BIGNUM  */
    FLOATNUM = 263,                /* FLOATNUM  */
    STRING = 264,                  /* STRING  */
    NL = 265,                      /* NL  */
    EQ = 266,                      /* EQ  */
    PLUS = 267,                    /* PLUS  */
    MINUS = 268,                   /* MINUS  */
    STAR = 269,                    /* STAR  */
    SLASH = 270,                   /* SLASH  */
    PERCENT = 271,                 /* PERCENT  */
    AMPERSAND = 272,               /* AMPERSAND  */
    VERTICAL = 273,                /* VERTICAL  */
    UP_ARROW = 274,                /* UP_ARROW  */
    EXCLAMATION = 275,             /* EXCLAMATION  */
    TILDE = 276,                   /* TILDE  */
    COMMA = 277,                   /* COMMA  */
    SEMI = 278,                    /* SEMI  */
    COLON = 279,                   /* COLON  */
    LP = 280,                      /* LP  */
    RP = 281,                      /* RP  */
    DOLLAR = 282,                  /* DOLLAR  */
    DTS = 283,                     /* DTS  */
    IF = 284,                      /* IF  */
    COND = 285,                    /* COND  */
    GO = 286,                      /* GO  */
    RET = 287,                     /* RET  */
    LOAD = 288,                    /* LOAD  */
    STORE = 289,                   /* STORE  */
    BDOT = 290,                    /* BDOT  */
    RDOT = 291,                    /* RDOT  */
    R1234 = 292,                   /* R1234  */
    RnDOT = 293,                   /* RnDOT  */
    ALT = 294,                     /* ALT  */
    DESC = 295,                    /* DESC  */
    IND = 296,                     /* IND  */
    ADDR = 297,                    /* ADDR  */
    SIZE = 298,                    /* SIZE  */
    ABORT = 299,                   /* ABORT  */
    F_ILE = 300,                   /* F_ILE  */
    LINE = 301,                    /* LINE  */
    DATA = 302,                    /* DATA  */
    TEXT = 303,                    /* TEXT  */
    BSS_SEG = 304,                 /* BSS_SEG  */
    ALIGN = 305,                   /* ALIGN  */
    ORG = 306,                     /* ORG  */
    SPACE = 307,                   /* SPACE  */
    FILL = 308,                    /* FILL  */
    BYTE = 309,                    /* BYTE  */
    HALF = 310,                    /* HALF  */
    LONG = 311,                    /* LONG  */
    QUAD = 312,                    /* QUAD  */
    FLOAT = 313,                   /* FLOAT  */
    DOUBLE = 314,                  /* DOUBLE  */
    ASCII = 315,                   /* ASCII  */
    ASCIZ = 316,                   /* ASCIZ  */
    COMM = 317,                    /* COMM  */
    LCOMM = 318,                   /* LCOMM  */
    GLOBL = 319,                   /* GLOBL  */
    SET = 320,                     /* SET  */
    STABS = 321,                   /* STABS  */
    STABN = 322,                   /* STABN  */
    STABD = 323,                   /* STABD  */
    LEFTSHIFT = 324,               /* LEFTSHIFT  */
    RIGHTSHIFT = 325               /* RIGHTSHIFT  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif
/* Token kinds.  */
#define YYEMPTY -2
#define YYEOF 0
#define YYerror 256
#define YYUNDEF 257
#define NAME 258
#define LABEL 259
#define INSTR 260
#define INTNUM 261
#define BIGNUM 262
#define FLOATNUM 263
#define STRING 264
#define NL 265
#define EQ 266
#define PLUS 267
#define MINUS 268
#define STAR 269
#define SLASH 270
#define PERCENT 271
#define AMPERSAND 272
#define VERTICAL 273
#define UP_ARROW 274
#define EXCLAMATION 275
#define TILDE 276
#define COMMA 277
#define SEMI 278
#define COLON 279
#define LP 280
#define RP 281
#define DOLLAR 282
#define DTS 283
#define IF 284
#define COND 285
#define GO 286
#define RET 287
#define LOAD 288
#define STORE 289
#define BDOT 290
#define RDOT 291
#define R1234 292
#define RnDOT 293
#define ALT 294
#define DESC 295
#define IND 296
#define ADDR 297
#define SIZE 298
#define ABORT 299
#define F_ILE 300
#define LINE 301
#define DATA 302
#define TEXT 303
#define BSS_SEG 304
#define ALIGN 305
#define ORG 306
#define SPACE 307
#define FILL 308
#define BYTE 309
#define HALF 310
#define LONG 311
#define QUAD 312
#define FLOAT 313
#define DOUBLE 314
#define ASCII 315
#define ASCIZ 316
#define COMM 317
#define LCOMM 318
#define GLOBL 319
#define SET 320
#define STABS 321
#define STABN 322
#define STABD 323
#define LEFTSHIFT 324
#define RIGHTSHIFT 325

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 13 "parse.y"

	char *str;		/* pointer to a STRING in memory
				 * allocated by lexical analyser.
				 */
	struct symtab *sym;	/* other symbols (labels and symbolic
				 * constants) lookup()-ed by lex
				 */
	struct xnode *xp;	/* points to end of RPN expression list */
	double d;		/* for floating point numbers */
	unsigned int n;		/* for integers */
	struct {
		unsigned int high;
		unsigned int low;
	} big;			/* for 64 bit numbers */

#line 223 "y.tab.h"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE yylval;


int yyparse (void);


#endif /* !YY_YY_Y_TAB_H_INCLUDED  */
