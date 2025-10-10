DECD	[0-9]
HEXD	[0-9a-fA-F]
OCTD	[0-7]
EXP	[eE][+-]?{DECD}+
STRING	\"[^"]*\"		/* Simplified - see rule definition */
ID	[_A-Za-z][_A-Za-z0-9]*
SPC	[ \t\014]
ACOND	"="|"><"|">"|"<"|">="|"<="|">>"|">>="|"<<"|"<<="

%{
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) lex.l 3.1 87/12/15\n";
#endif	/* lint */

#include "ctype.h"
#include "y.tab.h"	/* definitions from parser: tokens and yylval */
#include "literals.h"	/* values for yylval */
#include "externals.h"

# undef output(c)
# define output(ch)	(isprint(ch) ? \
			yyerror("unrecognised char \"%c\".", ch) : \
			yyerror("unrecognised char \"\\%.3o\".", ch & 0177))
# undef input()
# define input() \
( *inlnp__in_line_p++ = \
	(\
		( yytchar=(yysptr>yysbuf ? U(*--yysptr) : getc(infile))\
		)=='\n' \
			?	(yylineno++,yytchar) \
			:	yytchar \
	)==EOF \
		? 0 \
		: yytchar \
)
#undef unput(c)
#define unput(c) \
{yytchar= (c);\
if(yytchar=='\n')yylineno--;\
*yysptr++=yytchar;\
inlnp__in_line_p--;}

extern FILE *infile;		/* The current input file */

char instring[LINSTR];	/* Buffer for building up instruction name */

extern int iflag;	/* 1=name is instr. name, set by parser every statement
			 * 0=name is other name, reset by lex after instr. name
			 */
%}

%Start	if_sc c_comm_sc

/* positions */
%p 5000

/* (packed) transitions */
%a 4000

%%

"/*"	{
	BEGIN c_comm_sc;
	}

<c_comm_sc>([^*\n]"/"|[^/\n])*"*/"	{
	/* any characters except "\n", followed by "*""/"
	 * but "/" only allowed if preceded by non-"*"
	 */

	/* comment ends on this line */
	BEGIN 0;
	}

<c_comm_sc>([^*\n]"/"|[^/\n])*\n	{
	/* any characters except "\n", followed by "\n"
	 * but "/" only allowed if preceded by non-"*"
	 */

	/* comment carries on to next line */
	return (NL);
	}

"#".*\n	{
	return (NL);
	}

[\n]	{
	return (NL);
	}

<if_sc>{ACOND}	{ /* override normal '=' */
	strcpy (&instring[2], yytext);
	/* have now got the instruction name for this statement */
	iflag = 0;
	return (COND);
	}

"="	{
	return (EQ);
	}


"+"	{
	if (iflag) {
		iflag = 0;
		strcpy (instring, yytext);
		return (INSTR);
	} else {
		return (PLUS);
	}
	}


"-"	{
	if (iflag) {
		iflag = 0;
		strcpy (instring, yytext);
		return (INSTR);
	} else {
		return (MINUS);
	}
	}


"*"	{
	if (iflag) {
		iflag = 0;
		strcpy (instring, yytext);
		return (INSTR);
	} else {
		return (STAR);
	}
	}

"/"	{
	if (iflag) {
		iflag = 0;
		strcpy (instring, yytext);
		return (INSTR);
	} else {
		return (SLASH);
	}
	}

"%"	{
	return (PERCENT);
	}

"&"	{
	return (AMPERSAND);
	}

"|"	{
	return (VERTICAL);
	}

"^"	{
	return (UP_ARROW);
	}

"!"	{
	return (EXCLAMATION);
	}

"~"	{
	return (TILDE);
	}

","	{
	return (COMMA);
	}

";"	{
	return (SEMI);
	}

":"	{
	return (COLON);
	}

"("	{
	return (LP);
	}

")"	{
	return (RP);
	}


({SPC})+	{
	}

desc	{
	return (DESC);
	}

"bi"/({DECD}|{SPC})	{
	yylval.n = D_BI;
	return (DTS);
	}

"by"/({DECD}|{SPC})	{
	yylval.n = D_BY;
	return (DTS);
	}

"h"/({DECD}|{SPC})	{
	yylval.n = D_H;
	return (DTS);
	}

"w"/({DECD}|{SPC})	{
	yylval.n = D_W;
	return (DTS);
	}

"f"/({DECD}|{SPC})	{
	yylval.n = D_F;
	return (DTS);
	}

"d"/({DECD}|{SPC})	{
	yylval.n = D_D;
	return (DTS);
	}

if	{
	BEGIN if_sc;
	instring [0] = 'i'; instring [1] = 'f';
	return (IF);
	}

"<<"	{
	return (LEFTSHIFT);
	}

">>"	{
	return (RIGHTSHIFT);
	}

<if_sc>"z"	{
	strcpy (&instring[2], "=");
	return (COND);
	}

<if_sc>"-z"	{
	strcpy (&instring[2], "><");
	return (COND);
	}

<if_sc>"s"	{
	strcpy (&instring[2], "<");
	return (COND);
	}

<if_sc>"-s"	{
	strcpy (&instring[2], ">=");
	return (COND);
	}

<if_sc>"-"?(k|st)	{
	strcpy (&instring[2], yytext);
	return (COND);
	}

<if_sc>"c"	{
	strcpy (&instring[2], ">>=");
	return (COND);
	}

<if_sc>"-c"	{
	strcpy (&instring[2], "<<");
	return (COND);
	}

<if_sc>go	{
	BEGIN 0;
	strcat (instring, yytext);
	/* have now got the instruction name for this statement */
	iflag = 0;
	return (GO);
	}

<if_sc>ret	{
	BEGIN 0;
	strcat (instring, yytext);
	/* have now got the instruction name for this statement */
	iflag = 0;
	return (RET);
	}

":="	{
	/* have now got the instruction name for this statement */
	iflag = 0;	/* may have been done already in {ID} */
	strcat (instring, yytext);
	return (LOAD);
	}

"=:"	{
	/* have now got the instruction name for this statement */
	iflag = 0;	/* may have been done already in {ID} */
	strcat (instring, yytext);
	return (STORE);
	}

"$"	{
	return (DOLLAR);
	}

"b."	{
	return (BDOT);
	}

"r."	{
	return (RDOT);
	}

r(1|2|3|4)	{
	yylval.n = yytext[1] - '0';	/* 1-4 provided as value of token */
	return (R1234);
	}

r(1|2|3|4)"."	{
	yylval.n = yytext[1] - '0';	/* 1-4 provided as value of token */
	return (RnDOT);
	}

alt	{
	return (ALT);
	}

ind	{
	return (IND);
	}

addr	{
	return (ADDR);
	}

0[xX]{HEXD}+	{
	char *digit;
	digit = &yytext[2];
	yylval.big.high = yylval.big.low = 0;
	do {
		yylval.big.high <<= 4;
		yylval.big.high += yylval.big.low >> 28;
		yylval.big.low <<= 4;
		if (isupper(*digit)) {
			yylval.big.low += *digit + (0x0a - 'A');
		} else if (islower(*digit)) {
			yylval.big.low += *digit + (0x0a - 'a');
		} else {
			yylval.big.low += *digit - '0';
		}
		digit++;
	} while (*digit);
	if (yylval.big.high) {
		return(BIGNUM);
	} else {
		yylval.n =yylval.big.low;
		return (INTNUM);
	}
	}

0{OCTD}+	{
	char *digit;
	digit = &yytext[1];
	yylval.big.high = yylval.big.low = 0;
	do {
		yylval.big.high <<= 3;
		yylval.big.high += yylval.big.low >> 29;
		yylval.big.low <<= 3;
		yylval.big.low += *digit - '0';
		digit++;
	} while (*digit);
	if (yylval.big.high) {
		return(BIGNUM);
	} else {
		yylval.n =yylval.big.low;
		return (INTNUM);
	}
	}

{DECD}+	{
	char *digit;
	unsigned int temp;
	digit = yytext;
	yylval.big.high = yylval.big.low = 0;
	do {
		yylval.big.high =
			(yylval.big.high << 3) + (yylval.big.high << 1);
		yylval.big.high +=
			(yylval.big.low >> 29) + (yylval.big.low >> 31);
		yylval.big.low <<= 1;		/* multiplied by 2 */
		temp = yylval.big.low << 2;	/* multiplied by 8 */
		yylval.big.low += temp;		/* multiplied by (2 + 8) */
		if (temp > yylval.big.low) {
			/* carry one if overflow occcurred */
			yylval.big.high++;
		}
		temp = *digit - '0';
		yylval.big.low += temp;
		if (temp > yylval.big.low) {
			/* carry one if overflow occcurred */
			yylval.big.high++;
		}
#		ifdef DEBUG
		TRACE("lex",1,"\"%c\": 0x%x %x",
			*digit, yylval.big.high, yylval.big.low);
#		endif
		digit++;
	} while (*digit);
	if (yylval.big.high) {
		return(BIGNUM);
	} else {
		yylval.n =yylval.big.low;
		return (INTNUM);
	}
	}

"'".	{
	yylval.big.low = yytext[1];
#	ifdef DEBUG
	TRACE("lex",2,"INTNUM = /%3o", yylval.big.low);
#	endif
	return (INTNUM);
	}

{DECD}+"."{DECD}*({EXP})?	|
{DECD}*"."{DECD}+({EXP})?	|
{DECD}+{EXP}	{
	if ( sscanf(yytext, "%lf", &(yylval.d)) != 1 ) {
		yyerror ("%s is a bad floating point number", yytext);
	}
#	ifdef DEBUG
	TRACE("lex",3,"FLOATNUM %s = %.20e", yytext, yylval.d);
#	endif
	return (FLOATNUM);
	}

{STRING}	{
/* STRING has been simplified and coding has been expanded to cope with '\"'. */
			if (yytext[yyleng-2] == '\\')
			{
				/*
				 * check for odd number of '\' chars.
				 */
				int bsindex, bscount = 1;
				bsindex = yyleng-2;
				while ( --bsindex && yytext[bsindex] == '\\' )
					++bscount;
				if ( bscount & 0x1 )
				{
					yyless(yyleng-1); yymore();
				}
				else
				{
					yytext[yyleng-1] = '\0';
					yylval.str = savename(&yytext[1]);
					return(STRING);
				}
			}
			else
			{
				yytext[yyleng-1] = '\0';
				yylval.str = savename(&yytext[1]);
				return(STRING);
			}
		}

".ABORT"	{
	iflag = 0;
	return (ABORT);
	}

".file"	{
	iflag = 0;
	return (F_ILE);
	}

".line"	{
	iflag = 0;
	return (LINE);
	}

".data"	{
	iflag = 0;
	return (DATA);
	}

".text"	{
	iflag = 0;
	return (TEXT);
	}

".bss"	{
	iflag = 0;
	return (BSS_SEG);
	}

".align"	{
	iflag = 0;
	return (ALIGN);
	}

".org"	{
	iflag = 0;
	return (ORG);
	}

".space"	{
	iflag = 0;
	return (SPACE);
	}

".fill"	{
	iflag = 0;
	return (FILL);
	}

".byte"	{
	iflag = 0;
	return (BYTE);
	}

".half"	{
	iflag = 0;
	return (HALF);
	}

".long"	{
	iflag = 0;
	return (LONG);
	}

".quad"	{
	iflag = 0;
	return (QUAD);
	}

".float"	{
	iflag = 0;
	return (FLOAT);
	}

".double"	{
	iflag = 0;
	return (DOUBLE);
	}

".ascii"	{
	iflag = 0;
	return (ASCII);
	}

".asciz"	{
	iflag = 0;
	return (ASCIZ);
	}

".comm"	{
	iflag = 0;
	return (COMM);
	}

".lcomm"	{
	iflag = 0;
	return (LCOMM);
	}

".globl"	{
	iflag = 0;
	return (GLOBL);
	}

".set"	{
	iflag = 0;
	return (SET);
	}

".stabs"	{
	iflag = 0;
	return (STABS);
	}

".stabn"	{
	iflag = 0;
	return (STABN);
	}

".stabd"	{
	iflag = 0;
	return (STABD);
	}

"prevb"	{
	yylval.n = 0;
	return (INTNUM);
	}

"reta"	{
	yylval.n = 4;
	return (INTNUM);
	}

"sp"	{
	yylval.n = 8;
	return (INTNUM);
	}

"aux"	{
	yylval.n = 12;
	return (INTNUM);
	}

"narg"	{
	yylval.n = 16;
	return (INTNUM);
	}

{ID}	{
	if (iflag) {
		/* have now got the instruction name for this statement */
		strcpy (instring, yytext);
		iflag = 0;
		return (INSTR);
	} else {
		/* must be a symbol name */
		yylval.sym = lookup (yytext);
		return (NAME);
	}
	}

{ID}":"/([^sbhfwd=])	{
	yytext[yyleng-1]='\0';	/* get rid of ":" */
	yylval.sym = lookup (yytext);
	return (LABEL);
	}

":s"	{
	yylval.n = O_SS;
	return (SIZE);
	}

":b"	{
	yylval.n = O_BS;
	return (SIZE);
	}

":h"	{
	yylval.n = O_HS;
	return (SIZE);
	}

":w"|":f"	{
	yylval.n = O_WS;
	return (SIZE);
	}

":d"	{
	yylval.n = O_DS;
	return (SIZE);
	}

%%

resynch() {
	register char ch;
	do {
		ch = input();
	} while ((ch != '\n') && (ch != 0));
}
