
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
extern YYSTYPE yylval;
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
