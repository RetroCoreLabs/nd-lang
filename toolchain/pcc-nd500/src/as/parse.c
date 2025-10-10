
# line 13 "parse.y"
typedef union  {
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
} YYSTYPE;
# define NAME 257
# define LABEL 258
# define INSTR 259
# define INTNUM 260
# define BIGNUM 261
# define FLOATNUM 262
# define STRING 263
# define NL 264
# define EQ 265
# define PLUS 266
# define MINUS 267
# define STAR 268
# define SLASH 269
# define PERCENT 270
# define AMPERSAND 271
# define VERTICAL 272
# define UP_ARROW 273
# define EXCLAMATION 274
# define TILDE 275
# define COMMA 276
# define SEMI 277
# define COLON 278
# define LP 279
# define RP 280
# define DOLLAR 281
# define DTS 282
# define IF 283
# define COND 284
# define GO 285
# define RET 286
# define LOAD 287
# define STORE 288
# define BDOT 289
# define RDOT 290
# define R1234 291
# define RnDOT 292
# define ALT 293
# define DESC 294
# define IND 295
# define ADDR 296
# define SIZE 297
# define ABORT 298
# define F_ILE 299
# define LINE 300
# define DATA 301
# define TEXT 302
# define BSS_SEG 303
# define ALIGN 304
# define ORG 305
# define SPACE 306
# define FILL 307
# define BYTE 308
# define HALF 309
# define LONG 310
# define QUAD 311
# define FLOAT 312
# define DOUBLE 313
# define ASCII 314
# define ASCIZ 315
# define COMM 316
# define LCOMM 317
# define GLOBL 318
# define SET 319
# define STABS 320
# define STABN 321
# define STABD 322
# define LEFTSHIFT 323
# define RIGHTSHIFT 324

# line 131 "parse.y"

/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) parse.y 3.1 87/12/15\n";
#endif	/* lint */

#include "literals.h"
#include "structs.h"
#include "externals.h"

#define NMOD 0

extern char instring[];	/* lex tie in - lex accumulates instruction names
			 * in this buffer, parser must reset it to ""
			 */
int iflag = 1;		/* lex tie-in - parser sets iflag to tell lex that
			 * the next name is an instruction, lex resets it.
			 */
char stab_flag = FALSE;	/* if there are stabs on the current input line, then
			 * this flag is set so that the source line is sent
			 * to the Stab Intermediate File if any unresolveds
			 */
#define yyclearin yychar = -1
#define yyerrok yyerrflag = 0
extern int yychar;
extern short yyerrflag;
#ifndef YYMAXDEPTH
#define YYMAXDEPTH 150
#endif
YYSTYPE yylval, yyval;
# define YYERRCODE 256

# line 1015 "parse.y"


/* --------------------------------------------------------------------- */

	            	/* PROGRAM SECTION */

end_statement() {
	/* Called to finish off processing the parsed statement */
#	ifdef DEBUG
	TRACE("end_statement",1,"Finished the statement");
#	endif

	clear_xnodes();

	iflag = 1;	 	/* tell lex ready for next instruction name */
	instring[0] = '\0';	/* So that lex doesn't concatenate parts of
				 * an instruction name to a residual old one
				 */
	s_errs = FALSE;		/* reset for next statement */
	s_warns = FALSE;	/* reset for next statement */
	s_unresolved = FALSE;	/* reset for next statement */
}

end_line() {
	/* if current line has errors or potential for pass2 errors... */
#	ifdef DEBUG
	TRACE("end_line",1,"Finished the line");
#	endif

	if (l_errs || l_warns || l_unresolved) {
		/*
		 * Output source text:
		 * If there were stab directives on the source line,
		 * then stab_flag is TRUE, so source is sent to Stab
		 * Intermediate File (as well as Text/Data Int. File)
		 */
		flush_in_line(stab_flag);

		/* if pass1 found any errors... */
		if (l_errs || l_warns) {
			err_out();	 /* then output error message and... */
			l_errs = FALSE;	 /* reset flag for next line. */
			l_warns = FALSE; /* reset flag for next line. */
		}
		l_unresolved = FALSE;	/* reset l_unresolved for next line. */
	} else {
		zinline();	/* Just throw away text of current line */
	}
	stab_flag = 0;
	lineno++;
}
short yyexca[] ={
-1, 1,
	0, -1,
	259, 14,
	264, 14,
	277, 14,
	282, 14,
	283, 14,
	304, 14,
	305, 14,
	306, 14,
	307, 14,
	308, 14,
	309, 14,
	310, 14,
	311, 14,
	312, 14,
	313, 14,
	314, 14,
	315, 14,
	-2, 0,
-1, 3,
	308, 50,
	-2, 10,
-1, 72,
	264, 72,
	276, 72,
	277, 72,
	-2, 125,
-1, 188,
	264, 74,
	276, 74,
	277, 74,
	-2, 125,
	};
# define YYNPROD 129
# define YYLAST 740
short yyact[]={

  89,  90,  91,  92,  93,  94,  95,  96,  97,  98,
  66, 234,  89,  90,  91,  92,  93,  94,  95,  96,
  97,  98,  89,  90,  91,  92,  93,  94,  95,  96,
  97,  98, 218, 223,  89,  90,  91,  92,  93,  94,
  95,  96,  97,  98, 177, 222,  89,  90,  91,  92,
  93,  94,  95,  96,  97,  98, 141, 208,  99, 100,
 206,  84,  85, 142, 143, 144, 145, 148, 149,  45,
  99, 100,  46,  48,  47,  86, 233, 204,  41,  42,
  99, 100, 228, 227, 146, 147, 226,  43, 201, 200,
 179,  44,  99, 100,  89,  90,  91,  92,  93,  94,
  95,  96,  97,  98,  99, 100,  89,  90,  91,  92,
  93,  94,  95,  96,  97,  98, 185, 196,  89,  90,
  91,  92,  93,  94,  95,  96,  97,  98, 171, 195,
  89,  90,  91,  92,  93,  94,  95,  96,  97,  98,
 139, 194,  89,  90,  91,  92,  93,  94,  95,  96,
  97,  98,  99, 100, 138, 137,  61, 162, 136, 135,
 134, 133, 109,  45,  99, 100,  46, 188,  47,  60,
 108, 107,  41,  42, 106, 105,  99, 100,  92,  93,
  94,  43, 193, 192,  81,  44,  79, 165,  99, 100,
  90,  91,  92,  93,  94,  95,  96,  97,  98,  54,
  99, 100,  89,  90,  91,  92,  93,  94,  95,  96,
  97,  98,  53, 130,  89,  90,  91,  92,  93,  94,
  95,  96,  97,  98,  52, 129,  89,  90,  91,  92,
  93,  94,  95,  96,  97,  98,  50, 128,  89,  90,
  91,  92,  93,  94,  95,  96,  97,  98,  45, 127,
  39,  46,  72,  47,  83,  82,  49,  41,  42, 176,
  99, 100, 114, 203,  59, 174,  43, 214, 117, 173,
  44, 115,  99, 100, 116,  51,  80,  78,  76,  74,
   5,  71,   6,  69,  99, 100,  92,  93,  94,  95,
  96,  97,  98,  58,  67, 131,  99, 100,  89,  90,
  91,  92,  93,  94,  95,  96,  97,  98,  26, 111,
  89,  90,  91,  92,  93,  94,  95,  96,  97,  98,
 213, 110,   7,   8,   9,  10,  11,  12,  35, 198,
 113,  87,  88, 140,  38,  21,  37,   4, 170, 112,
  13,  14,  15,  16,  17,  18,  19,  57,  20,   3,
   2,  34,  36,   1,   0,   0,  99, 100,   0,   0,
   0,   0,   0,   0,   0,   0,   0,   0,  99, 100,
   0,   0,   0,  22,  23,  24,  25,   0,  27,  28,
  29,  30,  31,  32,  33,  45,   0,   0,  46,  48,
  47,   0,  61,   0,  41,  42,   0,   0,   0,   0,
   0,   0,   0,  43,   0,   0,   0,  44,   0, 118,
   0,   0,   0,   0,   0,   0,   0, 126, 124, 119,
 122, 120, 121, 125,  45,   0,   0,  46,  48,  47,
   0,   0, 199,  41,  42, 202,   0,   0, 205,   0,
 207,   0,  43,   0,   0,   0,  44,   0, 118,   0,
   0,   0,   0,   0,   0,   0, 126, 124, 119, 122,
 120, 121, 125,  45, 197,   0,  46,  48,  47, 216,
 217, 220,  41,  42,   0, 215, 224,   0, 225, 229,
   0,  43,   0,   0,  45,  44,   0,  46,  48,  47,
   0, 232,   0,  41,  42, 126, 124, 235, 122,   0,
 121, 125,  43,   0, 123,   0,  44,   0,   0,   0,
   0,   0,   0,   0,  40,   0, 126, 124,   0, 122,
   0,   0, 125,  55,  56,   0,   0,  62,  63,  64,
  65,   0,  68,  70,  73,  75,  77,   0,   0,   0,
   0,   0,   0,   0,   0,   0, 101, 102, 103, 104,
   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
   0, 132,   0,   0,   0,   0,   0,   0,   0,   0,
   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
   0,   0,   0,   0, 150, 151, 152, 153, 154, 155,
 156, 157, 158, 159, 160, 161,   0,   0,   0,   0,
 163, 164,   0, 166, 167, 168, 169,   0,   0,   0,
   0,   0,   0, 172,   0,   0,   0, 175,   0, 178,
   0, 180, 181, 182, 183, 184,   0,   0, 186, 187,
 189, 190, 191,   0,   0,   0,   0,   0,   0,   0,
   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
 209,   0,   0,   0,   0,   0,   0,   0,   0, 210,
 211, 212,   0,   0,   0,   0,   0,   0,   0,   0,
   0, 219,   0, 221,   0,   0,   0,   0,   0,   0,
   0,   0,   0,   0,   0,   0,   0, 230, 231,   0,
   0,   0,   0,   0,   0,   0,   0,   0,   0, 236 };
short yypact[]={

-1000,  24,-1000,  69,-1000,-1000,-1000,-1000, -13,-188,
-1000,-1000,-1000,  -1, -21, -33, -45, -64,-188,-188,
-1000,-108,-188,-188,-188,-188,-298,-188,-188,  -9,
-188,-188, -77, -79,  -5,-226,-209,-108,-108,-1000,
-171,-188,-188,-188,-188,-1000,-1000,-1000,-1000,-101,
-102,-105,-1000,-106,-114,  45,  33, 167,-1000,-1000,
-1000,-1000, -27, -39, -51, -63,-188,-115,-171,-116,
-171,-117,-1000,-171,-118,-171,-121,-171,-122,-1000,
-136,-1000,-203,-1000,-1000,-1000,-218,-1000,-1000,-188,
-188,-188,-188,-188,-188,-188,-188,-188,-188,-188,
-188,-1000,-1000,-1000,-123,-188,-188, -70,-188,-188,
-188,-188,-1000,-148,-1000,-1000,-1000,-1000,-188,-1000,
-1000,-1000,-188,-253,-188,-189,-188,-188,-188,-188,
-188,-160,-171,-188,-188, -94,-188,-188, -80, -81,
-1000,-1000,-1000,-1000,-1000,-1000,-1000,-1000,-1000,-1000,
-171,  18,  18,-1000,-1000,-1000, -90, -90, -90, -90,
 -76, -76,-1000,-171,-171,-1000,-171,-135,-147,-159,
-108,-1000,-253,-190,-191,-253,-202,-1000,-253,-229,
-253,-171,-171,-171,-219,-188,-171,-171,-1000,-171,
-171,-171,-1000,-1000,-188,-188,-188,-1000,-1000,-1000,
 206, 227,-1000,-1000,-259,-1000,-188,-202,-188,-171,
-231,-243,-171, 128,-194,-1000,-1000,-197,-198,-253,
-1000,-171,-188,-188,-1000,-1000,-1000,-202,-1000,-204,
-265,-171,-1000,-202,-188,-1000,-171 };
short yypgo[]={

   0, 259, 263, 504, 353, 350, 293, 264, 349, 348,
 347, 339, 338, 337, 336, 335, 334, 333, 330, 262,
 329, 320, 308, 295, 294, 283, 281, 279, 278, 277,
 276, 275, 271, 274, 268, 269, 267, 265 };
short yyr1[]={

   0,   4,   4,   6,   6,  10,  12,   5,  14,   5,
  15,   5,  16,   5,   8,   8,   9,   9,   9,   9,
   9,   9,   9,  17,  17,  17,  17,  17,  17,  17,
  11,  11,  18,  20,  18,  21,  21,  13,  13,  13,
  13,  13,  13,  13,  13,  13,  13,  13,  13,  13,
  22,  13,  13,  13,  13,  13,  13,  13,  13,  13,
  13,  13,  13,  13,  13,  13,  23,  23,  24,  24,
  25,  25,  26,  26,  26,  26,  27,  27,  28,  28,
  29,  29,  30,  30,  31,  31,  19,  19,  19,  19,
  19,  35,  32,  36,  36,  37,  33,  34,  34,  34,
  34,  34,  34,  34,  34,   2,   3,   3,   3,   3,
   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,
   3,   3,   3,   3,   3,   3,   1,   1,   7 };
short yyr2[]={

   0,   0,   2,   1,   1,   0,   0,   6,   0,   3,
   0,   3,   0,   3,   0,   1,   3,   2,   1,   3,
   3,   2,   2,   1,   1,   1,   1,   1,   1,   1,
   0,   1,   1,   0,   5,   0,   2,   1,   2,   2,
   1,   1,   1,   3,   5,   3,   5,   3,   5,   7,
   0,   4,   3,   3,   3,   3,   3,   3,   3,   4,
   4,   2,   4,  10,   8,   6,   1,   3,   1,   3,
   1,   3,   1,   1,   3,   3,   1,   3,   1,   3,
   1,   3,   1,   3,   1,   3,   1,   1,   1,   3,
   1,   0,   5,   1,   1,   0,   6,   3,   3,   2,
   3,   7,   6,   4,   3,   3,   3,   3,   3,   3,
   3,   3,   2,   2,   3,   3,   3,   3,   2,   3,
   3,   3,   1,   1,   1,   1,   0,   1,   1 };
short yychk[]={

-1000,  -4,  -5,  -8, -13, 256, 258, 298, 299, 300,
 301, 302, 303, 316, 317, 318, 319, 320, 321, 322,
  -9, -15, 304, 305, 306, 307, -22, 309, 310, 311,
 312, 313, 314, 315, 282, 259, 283, -14, -16, 263,
  -3, 266, 267, 275, 279, 257, 260, 262, 261, 257,
 257, -31, 257, 257, 263,  -3,  -3, -10,  -6,  -7,
 277, 264,  -3,  -3,  -3,  -3, 308, -24,  -3, -25,
  -3, -26, 261,  -3, -27,  -3, -28,  -3, -29, 263,
 -30, 263, 260, 259, 287, 288, 284,  -6,  -6, 265,
 266, 267, 268, 269, 270, 271, 272, 273, 274, 323,
 324,  -3,  -3,  -3,  -3, 276, 276, 276, 276, 276,
 276, 276, -11, -18, -19, -32, -33, -34, 281, 291,
 293, 294, 292,  -3, 290, 295, 289, 276, 276, 276,
 276, -23,  -3, 276, 276, 276, 276, 276, 276, 276,
 -17, 259, 266, 267, 268, 269, 287, 288, 285, 286,
  -3,  -3,  -3,  -3,  -3,  -3,  -3,  -3,  -3,  -3,
  -3,  -3, 280,  -3,  -3, 257,  -3,  -3,  -3,  -3,
 -12, 276,  -3, -35, -37,  -3,  -1, 297,  -3, 279,
  -3,  -3,  -3,  -3,  -3, 276,  -3,  -3, 261,  -3,
  -3,  -3, 263, 263, 276, 276, 276,  -6, -20,  -1,
 279, 279,  -1,  -2, 279,  -1, 289,  -1, 276,  -3,
  -3,  -3,  -3, -21, -36, -33, -34, -34, 291,  -3,
  -2,  -3, 276, 276, -19,  -7, 280, 280, 280,  -1,
  -3,  -3,  -2, 280, 276,  -2,  -3 };
short yydef[]={

   1,  -2,   2,  -2,   8,  12,  15,  37,   0,   0,
  40,  41,  42,   0,   0,   0,   0,   0,   0,   0,
   5,   0,   0,   0,   0,   0,   0,   0,   0,   0,
   0,   0,   0,   0,   0,  18,   0,   0,   0,  38,
  39,   0,   0,   0,   0, 122, 123, 124, 125,   0,
   0,  61,  84,   0,   0,   0,   0,  30,  11,   3,
   4, 128,  43,  45,  47,   0,   0,  52,  68,  53,
  70,  54,  -2,  73,  55,  76,  56,  78,  57,  80,
  58,  82,   0,  17,  21,  22,   0,   9,  13,   0,
   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
   0, 112, 113, 118,   0,   0,   0,   0,   0,   0,
   0,   0,   6,  31,  32,  86,  87,  88,   0,  90,
  91,  95,   0, 126,   0,   0,   0,   0,   0,   0,
   0,  51,  66,   0,   0,   0,   0,   0,   0,   0,
  16,  23,  24,  25,  26,  27,  28,  29,  19,  20,
 106, 107, 108, 109, 110, 111, 114, 115, 116, 117,
 119, 120, 121,  59,  60,  85,  62,   0,   0,   0,
   0,  33, 126,   0,   0, 126,  99, 127, 126,   0,
 126,  44,  46,  48,   0,   0,  69,  71,  -2,  75,
  77,  79,  81,  83,   0,   0,   0,   7,  35,  89,
   0,   0,  97,  98,   0, 100,   0, 104,   0,  67,
   0,   0,  65,   0,   0,  93,  94,   0,   0, 126,
 103,  49,   0,   0,  34,  36,  92,   0, 105,   0,
   0,  64,  96, 102,   0, 101,  63 };


/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 */

#ifndef	lint
static char *yacc_sccsid = "@(#) yaccpar 3.1 87/12/15\n";
#endif	/* lint */

#
# define YYFLAG -1000
# define YYERROR goto yyerrlab
# define YYACCEPT return(0)
# define YYABORT return(1)

/*	parser for yacc output	*/

#ifdef YYDEBUG
int yydebug = 0; /* 1 for debugging */
#endif
YYSTYPE yyv[YYMAXDEPTH]; /* where the values are stored */
int yychar = -1; /* current input token number */
int yynerrs = 0;  /* number of errors */
short yyerrflag = 0;  /* error recovery flag */

yyparse() {

	short yys[YYMAXDEPTH];
	short yyj, yym;
	register YYSTYPE *yypvt;
	register short yystate, *yyps, yyn;
	register YYSTYPE *yypv;
	register short *yyxi;

	yystate = 0;
	yychar = -1;
	yynerrs = 0;
	yyerrflag = 0;
	yyps= &yys[-1];
	yypv= &yyv[-1];

 yystack:    /* put a state and value onto the stack */

#ifdef YYDEBUG
	if( yydebug  ) printf( "state %d, char 0%o\n", yystate, yychar );
#endif
		if( ++yyps> &yys[YYMAXDEPTH] ) { yyerror( "yacc stack overflow" ); return(1); }
		*yyps = yystate;
		++yypv;
		*yypv = yyval;

 yynewstate:

	yyn = yypact[yystate];

	if( yyn<= YYFLAG ) goto yydefault; /* simple state */

	if( yychar<0 ) if( (yychar=yylex())<0 ) yychar=0;
	if( (yyn += yychar)<0 || yyn >= YYLAST ) goto yydefault;

	if( yychk[ yyn=yyact[ yyn ] ] == yychar ){ /* valid shift */
		yychar = -1;
		yyval = yylval;
		yystate = yyn;
		if( yyerrflag > 0 ) --yyerrflag;
		goto yystack;
		}

 yydefault:
	/* default state action */

	if( (yyn=yydef[yystate]) == -2 ) {
		if( yychar<0 ) if( (yychar=yylex())<0 ) yychar = 0;
		/* look through exception table */

		for( yyxi=yyexca; (*yyxi!= (-1)) || (yyxi[1]!=yystate) ; yyxi += 2 ) ; /* VOID */

		while( *(yyxi+=2) >= 0 ){
			if( *yyxi == yychar ) break;
			}
		if( (yyn = yyxi[1]) < 0 ) return(0);   /* accept */
		}

	if( yyn == 0 ){ /* error */
		/* error ... attempt to resume parsing */

		switch( yyerrflag ){

		case 0:   /* brand new error */

			yyerror( "syntax error" );
		yyerrlab:
			++yynerrs;

		case 1:
		case 2: /* incompletely recovered error ... try again */

			yyerrflag = 3;

			/* find a state where "error" is a legal shift action */

			while ( yyps >= yys ) {
			   yyn = yypact[*yyps] + YYERRCODE;
			   if( yyn>= 0 && yyn < YYLAST && yychk[yyact[yyn]] == YYERRCODE ){
			      yystate = yyact[yyn];  /* simulate a shift of "error" */
			      goto yystack;
			      }
			   yyn = yypact[*yyps];

			   /* the current yyps has no shift onn "error", pop stack */

#ifdef YYDEBUG
			   if( yydebug ) printf( "error recovery pops state %d, uncovers %d\n", *yyps, yyps[-1] );
#endif
			   --yyps;
			   --yypv;
			   }

			/* there is no state on the stack with an error shift ... abort */

	yyabort:
			return(1);


		case 3:  /* no shift yet; clobber input char */

#ifdef YYDEBUG
			if( yydebug ) printf( "error recovery discards char %d\n", yychar );
#endif

			if( yychar == 0 ) goto yyabort; /* don't discard EOF, quit */
			yychar = -1;
			goto yynewstate;   /* try again in the same state */

			}

		}

	/* reduction by production yyn */

#ifdef YYDEBUG
		if( yydebug ) printf("reduce %d\n",yyn);
#endif
		yyps -= yyr2[yyn];
		yypvt = yypv;
		yypv -= yyr2[yyn];
		yyval = yypv[1];
		yym=yyn;
			/* consult goto table to find next state */
		yyn = yyr1[yyn];
		yyj = yypgo[yyn] + *yyps + 1;
		if( yyj>=YYLAST || yychk[ yystate = yyact[yyj] ] != -yyn ) yystate = yyact[yypgo[yyn]];
		switch(yym){
			
case 2:
# line 168 "parse.y"
{
		end_statement();
	} break;
case 5:
# line 179 "parse.y"
{
	    if (C_SEG == B_SEG) {
		yyerror("instruction not allowed in bss segment");
	    } else {
		zops();
		/* If an unknown instruction is encountered then report the
		   error and continue to parse the current statement. Do not
		   check the instruction. */
		if ((instr.instr = ilookup(instring)) == NULL) {
		    yyerror("unknown instruction");
		} else {
		    check_instr();
		}
	    }
	} break;
case 6:
# line 195 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_statement",1,"dts:%d, rn:%d, instr:%s",
		   instr.dts, instr.rn, instring);
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("instruction not allowed in bss segment");
	    } else {
		p_instr();
	    }
	} break;
case 8:
# line 208 "parse.y"
{
#		ifdef DEBUG
		TRACE("_statement",2,"FINISHED DIRECTIVE");
#		endif
	} break;
case 10:
# line 215 "parse.y"
{
#		ifdef DEBUG
		TRACE("_statement",4,"LABEL");
#		endif
	} break;
case 12:
# line 222 "parse.y"
{
		zops();
		yyerror("bad statement");
	} break;
case 13:
# line 227 "parse.y"
{
		yyerrok;
	} break;
case 15:
# line 234 "parse.y"
{
#	ifdef DEBUG
	TRACE("_elabel",1,"<%s>", yypvt[-0].sym->name);
#	endif
	set_symbol(yypvt[-0].sym, SEG_N_TYPE(C_SEG), T_S_INT, SEG_SIZE(C_SEG));
	} break;
case 16:
# line 245 "parse.y"
{
		instr.dts = yypvt[-2].n;
		instr.rn = yypvt[-1].n;
	} break;
case 17:
# line 251 "parse.y"
{
		instr.dts = yypvt[-1].n;
		instr.rn = 0;
	} break;
case 18:
# line 256 "parse.y"
{
		instr.dts = 0;
		instr.rn = 0;
	} break;
case 19:
# line 263 "parse.y"
{
		instr.dts = 0;
		instr.rn = 0;
	} break;
case 20:
# line 270 "parse.y"
{
		instr.dts = 0;
		instr.rn = 0;
	} break;
case 21:
# line 275 "parse.y"
{
#		ifdef DEBUG
		TRACE("_instr",6,"instring = %s",instring);
#		endif
		instr.dts = 0;
		instr.rn = 0;
	} break;
case 22:
# line 283 "parse.y"
{
#		ifdef DEBUG
		TRACE("_instr",7,"instring = %s",instring);
#		endif
		instr.dts = 0;
		instr.rn = 0;
	} break;
case 33:
# line 308 "parse.y"
{
#		ifdef DEBUG
		TRACE("_operand_list",2,"next operand...");
#		endif
	} break;
case 37:
# line 321 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",1,".ABORT directive encountered");
#	    endif
	    a_bort();
	} break;
case 38:
# line 328 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",2,".file %s directive encountered",yypvt[-0].str);
#	    endif
	    file(yypvt[-0].str);
	} break;
case 39:
# line 335 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",3,".line directive encountered");
#	    endif
	    line(yypvt[-0].xp);
	} break;
case 40:
# line 342 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",4,".data directive encountered");
#	    endif
	    SET_SEG(D_SEG);	/* switch to data segment */
	} break;
case 41:
# line 349 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",4,".text directive encountered");
#	    endif
	    SET_SEG(T_SEG);	/* switch to text segment */
	} break;
case 42:
# line 356 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",4,".bss directive encountered");
#	    endif
	    SET_SEG(B_SEG);	/* switch to text segment */
	} break;
case 43:
# line 363 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",5,"ALIGN _expr");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".align\" not allowed in bss segment");
	    } else {
		align(yypvt[-0].xp,NULL);
	    }
	} break;
case 44:
# line 374 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",5,"ALIGN _expr");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".align\" not allowed in bss segment");
	    } else {
		align(yypvt[-2].xp,yypvt[-0].xp);
	    }
	} break;
case 45:
# line 385 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",5,"ORG _expr");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".org\" not allowed in bss segment");
	    } else {
		org(yypvt[-0].xp,NULL);
	    }
	} break;
case 46:
# line 396 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",5,"ORG _expr");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".org\" not allowed in bss segment");
	    } else {
		org(yypvt[-2].xp,yypvt[-0].xp);
	    }
	} break;
case 47:
# line 407 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",5,"SPACE _expr");
#	    endif
	    space (yypvt[-0].xp,NULL);
	} break;
case 48:
# line 414 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",5,"SPACE _expr, _expr");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("not allowed to initialise space in bss segment");
	    } else {
		space (yypvt[-2].xp,yypvt[-0].xp);
	    }
	} break;
case 49:
# line 425 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",5,"FILL _expr, _expr, _expr");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".fill\" not allowed in bss segment");
	    } else {
		fill (yypvt[-4].xp, yypvt[-2].xp, yypvt[-0].xp);
	    }
	} break;
case 50:
# line 436 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",5,"\".byte\" directive.");
#	    endif
	} break;
case 59:
# line 455 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",13,".lcomm directive encountered");
#	    endif
	    if (P1_ABS(yypvt[-0].xp)) {
		set_symbol(yypvt[-2].sym, N_EXT, yypvt[-0].xp->x.num.type, yypvt[-0].xp->x.num.value);
	    } else {
		yyerror ("\".comm\" expression not absolute");
	    }
	} break;
case 60:
# line 466 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",14,".lcomm directive encountered");
#	    endif
	    if (P1_ABS(yypvt[-0].xp)) {
		set_symbol(yypvt[-2].sym, N_BSS, T_S_INT, SEG_SIZE(B_SEG));
		INC_SEG (B_SEG, yypvt[-0].xp->x.num.value.i);
	    } else {
		yyerror ("\".lcomm\" expression not absolute");
	    }
	} break;
case 61:
# line 478 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",15,".globl");
#	    endif
	} break;
case 62:
# line 484 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",16,".set %s, expr(n_type = 0x%x, i=0x%x)",
		   yypvt[-2].sym->name, yypvt[-0].xp->n_type, yypvt[-0].xp->x.num.value.i);
#	    endif
	    if (P1_VAL(yypvt[-0].xp)) {
		set_symbol(yypvt[-2].sym, yypvt[-0].xp->n_type & N_TYPE, yypvt[-0].xp->x.num.type, yypvt[-0].xp->x.num.value);
	    } else {
		yyerror ("illegal \".set\" expression");
	    }
	} break;
case 63:
# line 496 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",17,".stabs %s ....", yypvt[-8].str);
#	    endif
	    stab_flag = TRUE;
	    stabs(yypvt[-8].str, yypvt[-6].xp, yypvt[-4].xp, yypvt[-2].xp, yypvt[-0].xp);
	} break;
case 64:
# line 504 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",18,".stabn ....");
#	    endif
	    stab_flag = TRUE;
	    stabn(yypvt[-6].xp, yypvt[-4].xp, yypvt[-2].xp, yypvt[-0].xp);
	} break;
case 65:
# line 512 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_directive",19,".stabd ....");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".stabd\" not allowed in bss segment");
	    } else {
		stab_flag = TRUE;
		stabd(yypvt[-4].xp, yypvt[-2].xp, yypvt[-0].xp);
	    }
	} break;
case 66:
# line 526 "parse.y"
{
#		ifdef DEBUG
		TRACE("_byte_expr_list",1,"next \".byte\" expression...");
#		endif
		put_expr (if_nr,yypvt[-0].xp,T_S_INT,1,NOT_PCREL);
		clear_xnodes();
	} break;
case 67:
# line 536 "parse.y"
{
#		ifdef DEBUG
		TRACE("_byte_expr_list",2,"next \".byte\" expression...");
#		endif
		put_expr (if_nr,last_xnode(),T_S_INT,1,NOT_PCREL);
		clear_xnodes();
	} break;
case 68:
# line 546 "parse.y"
{
#		ifdef DEBUG
		TRACE("_half_expr_list",1,"next \".half\" expression...");
#		endif
		put_expr (if_nr,yypvt[-0].xp,T_S_INT,2,NOT_PCREL);
		clear_xnodes();
	} break;
case 69:
# line 556 "parse.y"
{
#		ifdef DEBUG
		TRACE("_half_expr_list",2,"next \".half\" expression...");
#		endif
		put_expr (if_nr,last_xnode(),T_S_INT,2,NOT_PCREL);
		clear_xnodes();
	} break;
case 70:
# line 566 "parse.y"
{
#		ifdef DEBUG
		TRACE("_long_expr_list",1,"next \".long\" expression...");
#		endif
		put_expr (if_nr,yypvt[-0].xp,T_S_INT,4,NOT_PCREL);
		clear_xnodes();
	} break;
case 71:
# line 576 "parse.y"
{
#		ifdef DEBUG
		TRACE("_long_expr_list",2,"next \".long\" expression...");
#		endif
		put_expr (if_nr,last_xnode(),T_S_INT,4,NOT_PCREL);
		clear_xnodes();
	} break;
case 72:
# line 586 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_quad_expr_list",1,"\".quad\" bignum 0x%x %x",
		   yypvt[-0].big.high, yypvt[-0].big.low);
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".quad\" not allowed in bss segment");
	    } else {
		lit_add(if_nr, 4, &(yypvt[-0].big.high));
		lit_add(if_nr, 4, &(yypvt[-0].big.low));
		INC_SEG(C_SEG,8);
	    }
	} break;
case 73:
# line 600 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_quad_expr_list",2,"\".quad\" expression");
#	    endif
	    if (P1_ABS(yypvt[-0].xp)) {
		put_expr (if_nr,yypvt[-0].xp,T_S_INT,8,NOT_PCREL);
	    } else {
		yyerror ("\".quad\" expression must be defined and absolute");
	    }
	    clear_xnodes();
	} break;
case 74:
# line 614 "parse.y"
{
#		ifdef DEBUG
		TRACE("_quad_expr_list",3,"\".quad\" bignum 0x%x %x",
			yypvt[-0].big.high, yypvt[-0].big.low);
#		endif
		if (C_SEG == B_SEG) {
		    yyerror("\".quad\" not allowed in bss segment");
		} else {
		    lit_add(if_nr, 4, &(yypvt[-0].big.high));
		    lit_add(if_nr, 4, &(yypvt[-0].big.low));
		    INC_SEG(C_SEG,8);
		}
	} break;
case 75:
# line 630 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_quad_expr_list",4,"\".quad\" expression");
#	    endif
	    if (P1_ABS(yypvt[-0].xp)) {
		put_expr (if_nr,yypvt[-0].xp,T_S_INT,8,NOT_PCREL);
	    } else {
		yyerror ("\".quad\" expression must be defined and absolute");
	    }
	    clear_xnodes();
	} break;
case 76:
# line 644 "parse.y"
{
#		ifdef DEBUG
		TRACE("_float_expr_list",1,"next \".float\" expression...");
#		endif
		put_expr (if_nr,yypvt[-0].xp,T_FLOAT,4,NOT_PCREL);
		clear_xnodes();
	} break;
case 77:
# line 654 "parse.y"
{
#		ifdef DEBUG
		TRACE("_float_expr_list",2,"next \".float\" expression...");
#		endif
		put_expr (if_nr,last_xnode(),T_FLOAT,4,NOT_PCREL);
		clear_xnodes();
	} break;
case 78:
# line 664 "parse.y"
{
#		ifdef DEBUG
		TRACE("_double_expr_list",1,"next \".double\" expression...");
#		endif
		put_expr (if_nr,yypvt[-0].xp,T_DOUBLE,8,NOT_PCREL);
		clear_xnodes();
	} break;
case 79:
# line 674 "parse.y"
{
#		ifdef DEBUG
		TRACE("_double_expr_list",2,"next \".double\" expression...");
#		endif
		put_expr (if_nr,last_xnode(),T_DOUBLE,8,NOT_PCREL);
		clear_xnodes();
	} break;
case 80:
# line 684 "parse.y"
{
#		ifdef DEBUG
		TRACE("_ascii_list",1,"\".ascii\" directive.");
#		endif
		if (C_SEG == B_SEG) {
		    yyerror("\".ascii\" not allowed in bss segment");
		} else {
		    ascii(yypvt[-0].str);
		}
	} break;
case 81:
# line 695 "parse.y"
{
#		ifdef DEBUG
		TRACE("_ascii_list",2,"\".ascii\" directive.");
#		endif
		if (C_SEG == B_SEG) {
		    yyerror("\".ascii\" not allowed in bss segment");
		} else {
		    ascii(yypvt[-0].str);
		}
	} break;
case 82:
# line 708 "parse.y"
{
#		ifdef DEBUG
		TRACE("_asciz_list",1,"\".asciz\" directive.");
#		endif
		if (C_SEG == B_SEG) {
		    yyerror("\".asciz\" not allowed in bss segment");
		} else {
		    asciz(yypvt[-0].str);
		}
	} break;
case 83:
# line 719 "parse.y"
{
#		ifdef DEBUG
		TRACE("_asciz_list",2,"\".asciz\" directive.");
#		endif
		if (C_SEG == B_SEG) {
		    yyerror("\".asciz\" not allowed in bss segment");
		} else {
		    asciz(yypvt[-0].str);
		}
	} break;
case 84:
# line 732 "parse.y"
{
#		ifdef DEBUG
		TRACE("_globl_name_list",1,"first .globl name: %s", yypvt[-0].sym->name);
#		endif
		(yypvt[-0].sym)->n_type |= N_EXT;
	} break;
case 85:
# line 741 "parse.y"
{
#		ifdef DEBUG
		TRACE("_globl_name_list",2,"Another .globl name: %s", yypvt[-0].sym->name);
#		endif
		(yypvt[-0].sym)->n_type |= N_EXT;
	} break;
case 89:
# line 753 "parse.y"
{
		/* Constant */
		known_operand(O_CON,yypvt[-1].xp,0,yypvt[-0].n);
	} break;
case 90:
# line 758 "parse.y"
{
		/* Register */
		known_operand(O_REG,NULL,yypvt[-0].n,0);
	} break;
case 91:
# line 765 "parse.y"
{
		prefix_to_operand(O_ALT);
	} break;
case 95:
# line 776 "parse.y"
{
		prefix_to_operand(O_DES);
	} break;
case 96:
# line 780 "parse.y"
{
		desc_pi_reg(yypvt[-0].n);
	} break;
case 97:
# line 788 "parse.y"
{
		/* Pre-Indexed */
		known_operand(O_PRE,yypvt[-1].xp,yypvt[-2].n,yypvt[-0].n);
	} break;
case 98:
# line 793 "parse.y"
{
		known_operand(O_ABSPI,yypvt[-2].xp,yypvt[-0].n,yypvt[-1].n);
	} break;
case 99:
# line 797 "parse.y"
{
		/* Could be Absolute or Direct */
		known_operand( O_ABS | O_DIR, yypvt[-1].xp, 0, yypvt[-0].n);
	} break;
case 100:
# line 802 "parse.y"
{
		known_operand(O_REC,yypvt[-1].xp,0,yypvt[-0].n);
	} break;
case 101:
# line 806 "parse.y"
{
		known_operand(O_LIP__O_LOCINDPI,yypvt[-3].xp,yypvt[-0].n,yypvt[-2].n);
	} break;
case 102:
# line 810 "parse.y"
{
		known_operand(O_LOCIND,yypvt[-2].xp,0,yypvt[-1].n);
	} break;
case 103:
# line 814 "parse.y"
{
		known_operand(O_LOCPI,yypvt[-2].xp,yypvt[-0].n,yypvt[-1].n);
	} break;
case 104:
# line 818 "parse.y"
{
		known_operand(O_LOC,yypvt[-1].xp,0,yypvt[-0].n);
	} break;
case 105:
# line 826 "parse.y"
{
#		ifdef DEBUG
		TRACE("_post_index",1,"LP r%ld RP", yypvt[-1].n);
#		endif
		yyval.n = yypvt[-1].n;
	} break;
case 106:
# line 835 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",1,"_expr EQ _expr");
#		endif
		yyerror("<expr> = <expr> not implemented");
	} break;
case 107:
# line 842 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",2,"%d PLUS %d",
			yypvt[-2].xp->x.num.value.i,yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_ADD);
	} break;
case 108:
# line 850 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",3,"%d MINUS %d",
			yypvt[-2].xp->x.num.value.i,yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_SUB);
	} break;
case 109:
# line 858 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",4,"%d STAR %d",
			yypvt[-2].xp->x.num.value.i,yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_MUL);
	} break;
case 110:
# line 866 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",5,"%d SLASH %d",
			yypvt[-2].xp->x.num.value.i,yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_DIV);
	} break;
case 111:
# line 874 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",6,"%d PERCENT %d",
			yypvt[-2].xp->x.num.value.i,yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_MOD);
	} break;
case 112:
# line 882 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",7,"PLUS %d", yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = yypvt[-0].xp;
	} break;
case 113:
# line 889 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",7,"MINUS %d", yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_UMIN);
	} break;
case 114:
# line 896 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",8,"%d AMPERSAND %d",
			yypvt[-2].xp->x.num.value.i,yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_AND);
	} break;
case 115:
# line 904 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",9,"%d VERTICAL %d",
			yypvt[-2].xp->x.num.value.i,yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_OR);
	} break;
case 116:
# line 912 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",10,"_expr UP-ARROW _expr ",
			yypvt[-2].xp->x.num.value.i,yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_XOR);
	} break;
case 117:
# line 920 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",11,"%d EXCLAMATION %d",
			yypvt[-2].xp->x.num.value.i,yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_ORNOT);
	} break;
case 118:
# line 928 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",12,"TILDE _expr", yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_NOT);
	} break;
case 119:
# line 935 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",13,"%d LEFTSHIFT %d",
			yypvt[-2].xp->x.num.value.i,yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_LSH);
	} break;
case 120:
# line 943 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",14,"%d RIGHTSHIFT %d",
			yypvt[-2].xp->x.num.value.i,yypvt[-0].xp->x.num.value.i);
#		endif
		yyval.xp = op_node(OP_RSH);
	} break;
case 121:
# line 951 "parse.y"
{
#		ifdef DEBUG
		TRACE("_expr",15,"LP %d RP", yypvt[-1].xp->x.num.value.i);
#		endif
		yyval.xp = yypvt[-1].xp;
	} break;
case 122:
# line 958 "parse.y"
{
	    unsigned int nt;
#	    ifdef DEBUG
	    TRACE("_expr",16,"%s", yypvt[-0].sym->name);
#	    endif
	    nt = yypvt[-0].sym->n_type;
	    if ((nt | N_EXT) == N_ABS + N_EXT) {
		yyval.xp = num_node (nt, NULL, yypvt[-0].sym->data.type, yypvt[-0].sym->data.value);
	    } else if ((nt >= N_TEXT) && (nt <= N_BSS + N_EXT)) {
		yyval.xp = num_node (nt, yypvt[-0].sym, yypvt[-0].sym->data.type, yypvt[-0].sym->data.value);
	    } else {
		yyval.xp = sym_node(yypvt[-0].sym);
	    }
	} break;
case 123:
# line 973 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_expr",17,"0x%x", yypvt[-0].n);
#	    endif
	    yyval.xp = num_node (N_ABS, NULL, T_S_INT, yypvt[-0].n);
	} break;
case 124:
# line 980 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_expr",18,"%e", yypvt[-0].d);
#	    endif
	    yyval.xp = num_node(N_ABS, NULL, T_DOUBLE, yypvt[-0].d);
	} break;
case 125:
# line 987 "parse.y"
{
#	    ifdef DEBUG
	    TRACE("_expr",19,"bad bignum 0x%x %x", yypvt[-0].big.high, yypvt[-0].big.low);
#	    endif
	    yyerror("number is too large for expression");
	    yyval.xp = num_node(N_ABS, NULL, T_S_INT, 0);
	} break;
case 126:
# line 997 "parse.y"
{
	/* No explicit size - use default (all sizes are possible) */
	yyval.n = 0;
	} break;
case 127:
# line 1002 "parse.y"
{
#	ifdef DEBUG
	TRACE("_esize",2," %ld", yypvt[-0].n);
#	endif
	yyval.n = yypvt[-0].n;
	} break;
case 128:
# line 1011 "parse.y"
{
		end_line();
	} break;
		}
		goto yystack;  /* stack new state and value */

	}
