# include "stdio.h"
# define U(x) x
# define NLSTATE yyprevious=YYNEWLINE
# define BEGIN yybgin = yysvec + 1 +
# define INITIAL 0
# define YYLERR yysvec
# define YYSTATE (yyestate-yysvec-1)
# define YYOPTIM 1
# define YYLMAX 2048
# define output(c) putc(c,yyout)
# define input() (((yytchar=yysptr>yysbuf?U(*--yysptr):getc(yyin))==10?(yylineno++,yytchar):yytchar)==EOF?0:yytchar)
# define unput(c) {yytchar= (c);if(yytchar=='\n')yylineno--;*yysptr++=yytchar;}
# define yymore() (yymorfg=1)
# define ECHO fprintf(yyout, "%s",yytext)
# define REJECT { nstr = yyreject(); goto yyfussy;}
int yyleng; extern char yytext[];
int yymorfg;
extern char *yysptr, yysbuf[];
int yytchar;
FILE *yyin = NULL, *yyout = NULL;
extern int yylineno;
struct yysvf { 
	struct yywork *yystoff;
	struct yysvf *yyother;
	int *yystops;};
struct yysvf *yyestate;
extern struct yysvf yysvec[], *yybgin;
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
# define if_sc 2
# define c_comm_sc 4
# define YYNEWLINE 10
yylex(){
int nstr; extern int yyprevious;
while((nstr = yylook()) >= 0)
yyfussy: switch(nstr){
case 0:
if(yywrap()) return(0); break;
case 1:
{
	BEGIN c_comm_sc;
	}
break;
case 2:
{
	/* any characters except "\n", followed by "*""/"
	 * but "/" only allowed if preceded by non-"*"
	 */

	/* comment ends on this line */
	BEGIN 0;
	}
break;
case 3:
{
	/* any characters except "\n", followed by "\n"
	 * but "/" only allowed if preceded by non-"*"
	 */

	/* comment carries on to next line */
	return (NL);
	}
break;
case 4:
{
	return (NL);
	}
break;
case 5:
{
	return (NL);
	}
break;
case 6:
{ /* override normal '=' */
	strcpy (&instring[2], yytext);
	/* have now got the instruction name for this statement */
	iflag = 0;
	return (COND);
	}
break;
case 7:
{
	return (EQ);
	}
break;
case 8:
{
	if (iflag) {
		iflag = 0;
		strcpy (instring, yytext);
		return (INSTR);
	} else {
		return (PLUS);
	}
	}
break;
case 9:
{
	if (iflag) {
		iflag = 0;
		strcpy (instring, yytext);
		return (INSTR);
	} else {
		return (MINUS);
	}
	}
break;
case 10:
{
	if (iflag) {
		iflag = 0;
		strcpy (instring, yytext);
		return (INSTR);
	} else {
		return (STAR);
	}
	}
break;
case 11:
{
	if (iflag) {
		iflag = 0;
		strcpy (instring, yytext);
		return (INSTR);
	} else {
		return (SLASH);
	}
	}
break;
case 12:
{
	return (PERCENT);
	}
break;
case 13:
{
	return (AMPERSAND);
	}
break;
case 14:
{
	return (VERTICAL);
	}
break;
case 15:
{
	return (UP_ARROW);
	}
break;
case 16:
{
	return (EXCLAMATION);
	}
break;
case 17:
{
	return (TILDE);
	}
break;
case 18:
{
	return (COMMA);
	}
break;
case 19:
{
	return (SEMI);
	}
break;
case 20:
{
	return (COLON);
	}
break;
case 21:
{
	return (LP);
	}
break;
case 22:
{
	return (RP);
	}
break;
case 23:
{
	}
break;
case 24:
{
	return (DESC);
	}
break;
case 25:
{
	yylval.n = D_BI;
	return (DTS);
	}
break;
case 26:
{
	yylval.n = D_BY;
	return (DTS);
	}
break;
case 27:
{
	yylval.n = D_H;
	return (DTS);
	}
break;
case 28:
{
	yylval.n = D_W;
	return (DTS);
	}
break;
case 29:
{
	yylval.n = D_F;
	return (DTS);
	}
break;
case 30:
{
	yylval.n = D_D;
	return (DTS);
	}
break;
case 31:
{
	BEGIN if_sc;
	instring [0] = 'i'; instring [1] = 'f';
	return (IF);
	}
break;
case 32:
{
	return (LEFTSHIFT);
	}
break;
case 33:
{
	return (RIGHTSHIFT);
	}
break;
case 34:
{
	strcpy (&instring[2], "=");
	return (COND);
	}
break;
case 35:
{
	strcpy (&instring[2], "><");
	return (COND);
	}
break;
case 36:
{
	strcpy (&instring[2], "<");
	return (COND);
	}
break;
case 37:
{
	strcpy (&instring[2], ">=");
	return (COND);
	}
break;
case 38:
{
	strcpy (&instring[2], yytext);
	return (COND);
	}
break;
case 39:
{
	strcpy (&instring[2], ">>=");
	return (COND);
	}
break;
case 40:
{
	strcpy (&instring[2], "<<");
	return (COND);
	}
break;
case 41:
{
	BEGIN 0;
	strcat (instring, yytext);
	/* have now got the instruction name for this statement */
	iflag = 0;
	return (GO);
	}
break;
case 42:
{
	BEGIN 0;
	strcat (instring, yytext);
	/* have now got the instruction name for this statement */
	iflag = 0;
	return (RET);
	}
break;
case 43:
{
	/* have now got the instruction name for this statement */
	iflag = 0;	/* may have been done already in {ID} */
	strcat (instring, yytext);
	return (LOAD);
	}
break;
case 44:
{
	/* have now got the instruction name for this statement */
	iflag = 0;	/* may have been done already in {ID} */
	strcat (instring, yytext);
	return (STORE);
	}
break;
case 45:
{
	return (DOLLAR);
	}
break;
case 46:
{
	return (BDOT);
	}
break;
case 47:
{
	return (RDOT);
	}
break;
case 48:
{
	yylval.n = yytext[1] - '0';	/* 1-4 provided as value of token */
	return (R1234);
	}
break;
case 49:
{
	yylval.n = yytext[1] - '0';	/* 1-4 provided as value of token */
	return (RnDOT);
	}
break;
case 50:
{
	return (ALT);
	}
break;
case 51:
{
	return (IND);
	}
break;
case 52:
{
	return (ADDR);
	}
break;
case 53:
{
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
break;
case 54:
{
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
break;
case 55:
{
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
break;
case 56:
{
	yylval.big.low = yytext[1];
#	ifdef DEBUG
	TRACE("lex",2,"INTNUM = /%3o", yylval.big.low);
#	endif
	return (INTNUM);
	}
break;
case 57:
case 58:
case 59:
{
	if ( sscanf(yytext, "%lf", &(yylval.d)) != 1 ) {
		yyerror ("%s is a bad floating point number", yytext);
	}
#	ifdef DEBUG
	TRACE("lex",3,"FLOATNUM %s = %.20e", yytext, yylval.d);
#	endif
	return (FLOATNUM);
	}
break;
case 60:
	/* Simplified - see rule definition */	{
/* The AT&T pattern stops at the FIRST '"'. If that quote was ESCAPED (odd
 * number of preceding backslashes), continue consuming with input() until
 * the real closing quote. The old yyless(yyleng-1);yymore() continuation
 * cannot work with the modern compat stubs (yyless only truncates yytext,
 * nothing is pushed back), so any \" inside a string was a fatal syntax
 * error. Escape sequences pass through RAW for the downstream .asciz
 * processing, exactly as a single-match string does. */
			{
			static char sbuf[4096];
			int slen = 0, i, bs, c = '"';
			for (i = 1; i < yyleng - 1 && slen < (int)sizeof(sbuf) - 1; i++)
				sbuf[slen++] = yytext[i];
			bs = 0; i = slen; while (i > 0 && sbuf[i-1] == '\\') { bs++; i--; }
			while (bs & 1) {   /* matched close-quote was escaped */
				if (slen < (int)sizeof(sbuf) - 1) sbuf[slen++] = '"';
				for (;;) {
					c = input();
					if (c <= 0 || c == '\n') { yyerror("unterminated string"); break; }
					if (c == '"') break;
					if (slen < (int)sizeof(sbuf) - 1) sbuf[slen++] = (char)c;
				}
				if (c != '"') break;
				bs = 0; i = slen; while (i > 0 && sbuf[i-1] == '\\') { bs++; i--; }
			}
			sbuf[slen] = '\0';
			yylval.str = savename(sbuf);
			return(STRING);
			}
		}
break;
case 61:
{
	iflag = 0;
	return (ABORT);
	}
break;
case 62:
{
	iflag = 0;
	return (F_ILE);
	}
break;
case 63:
{
	iflag = 0;
	return (LINE);
	}
break;
case 64:
{
	iflag = 0;
	return (DATA);
	}
break;
case 65:
{
	iflag = 0;
	return (TEXT);
	}
break;
case 66:
{
	iflag = 0;
	return (BSS_SEG);
	}
break;
case 67:
{
	iflag = 0;
	return (ALIGN);
	}
break;
case 68:
{
	iflag = 0;
	return (ORG);
	}
break;
case 69:
{
	iflag = 0;
	return (SPACE);
	}
break;
case 70:
{
	iflag = 0;
	return (FILL);
	}
break;
case 71:
{
	iflag = 0;
	return (BYTE);
	}
break;
case 72:
{
	iflag = 0;
	return (HALF);
	}
break;
case 73:
{
	iflag = 0;
	return (LONG);
	}
break;
case 74:
{
	iflag = 0;
	return (QUAD);
	}
break;
case 75:
{
	iflag = 0;
	return (FLOAT);
	}
break;
case 76:
{
	iflag = 0;
	return (DOUBLE);
	}
break;
case 77:
{
	iflag = 0;
	return (ASCII);
	}
break;
case 78:
{
	iflag = 0;
	return (ASCIZ);
	}
break;
case 79:
{
	iflag = 0;
	return (COMM);
	}
break;
case 80:
{
	iflag = 0;
	return (LCOMM);
	}
break;
case 81:
{
	iflag = 0;
	return (GLOBL);
	}
break;
case 82:
{
	iflag = 0;
	return (SET);
	}
break;
case 83:
{
	iflag = 0;
	return (STABS);
	}
break;
case 84:
{
	iflag = 0;
	return (STABN);
	}
break;
case 85:
{
	iflag = 0;
	return (STABD);
	}
break;
case 86:
{
	yylval.n = 0;
	return (INTNUM);
	}
break;
case 87:
{
	yylval.n = 4;
	return (INTNUM);
	}
break;
case 88:
{
	yylval.n = 8;
	return (INTNUM);
	}
break;
case 89:
{
	yylval.n = 12;
	return (INTNUM);
	}
break;
case 90:
{
	yylval.n = 16;
	return (INTNUM);
	}
break;
case 91:
{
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
break;
case 92:
{
	yytext[yyleng-1]='\0';	/* get rid of ":" */
	yylval.sym = lookup (yytext);
	return (LABEL);
	}
break;
case 93:
{
	yylval.n = O_SS;
	return (SIZE);
	}
break;
case 94:
{
	yylval.n = O_BS;
	return (SIZE);
	}
break;
case 95:
{
	yylval.n = O_HS;
	return (SIZE);
	}
break;
case 96:
{
	yylval.n = O_WS;
	return (SIZE);
	}
break;
case 97:
{
	yylval.n = O_DS;
	return (SIZE);
	}
break;
case -1:
break;
default:
fprintf(yyout,"bad switch yylook %d",nstr);
} return(0); }
/* end of yylex */

resynch() {
	register char ch;
	do {
		ch = input();
	} while ((ch != '\n') && (ch != 0));
}
int yyvstop[] ={
0,

23,
0,

5,
0,

16,
0,

45,
0,

12,
0,

13,
0,

21,
0,

22,
0,

10,
0,

8,
0,

18,
0,

9,
0,

11,
0,

55,
0,

55,
0,

20,
0,

19,
0,

7,
0,

91,
0,

15,
0,

91,
0,

91,
0,

91,
-30,
0,

91,
-29,
0,

91,
-27,
0,

91,
0,

91,
0,

91,
0,

91,
0,

91,
0,

91,
-28,
0,

14,
0,

17,
0,

9,
0,

6,
0,

6,
7,
0,

6,
0,

39,
91,
0,

91,
0,

38,
91,
0,

91,
0,

36,
91,
0,

34,
91,
0,

23,
0,

3,
5,
0,

16,
0,

45,
0,

12,
0,

13,
0,

21,
0,

22,
0,

10,
0,

8,
0,

18,
0,

9,
0,

11,
0,

55,
0,

55,
0,

20,
0,

19,
0,

7,
0,

91,
0,

15,
0,

91,
0,

91,
0,

91,
-30,
0,

91,
-29,
0,

91,
-27,
0,

91,
0,

91,
0,

91,
0,

91,
0,

91,
0,

91,
-28,
0,

14,
0,

17,
0,

60,
0,

4,
0,

56,
0,

58,
0,

1,
0,

57,
0,

54,
55,
0,

43,
0,

94,
0,

97,
0,

96,
0,

95,
0,

93,
0,

32,
0,

44,
0,

33,
0,

-92,
0,

91,
0,

91,
0,

91,
0,

46,
0,

91,
-25,
0,

91,
-26,
0,

30,
0,

30,
91,
0,

91,
0,

29,
0,

29,
91,
0,

27,
0,

27,
91,
0,

31,
91,
0,

91,
0,

91,
0,

91,
0,

47,
0,

48,
91,
0,

91,
0,

88,
91,
0,

28,
0,

28,
91,
0,

40,
0,

38,
0,

37,
0,

35,
0,

6,
32,
0,

6,
0,

6,
33,
0,

41,
91,
0,

91,
0,

3,
0,

3,
0,

60,
0,

3,
4,
0,

56,
0,

56,
0,

2,
0,

58,
0,

57,
0,

54,
55,
0,

43,
0,

94,
0,

97,
0,

96,
0,

95,
0,

93,
0,

32,
0,

44,
0,

33,
0,

-92,
0,

91,
0,

91,
0,

91,
0,

46,
0,

91,
-25,
0,

91,
-26,
0,

30,
0,

30,
91,
0,

91,
0,

29,
0,

29,
91,
0,

27,
0,

27,
91,
0,

31,
91,
0,

91,
0,

91,
0,

91,
0,

47,
0,

48,
91,
0,

91,
0,

88,
91,
0,

28,
0,

28,
91,
0,

57,
58,
0,

59,
0,

53,
0,

92,
0,

91,
0,

50,
91,
0,

89,
91,
0,

25,
0,

25,
91,
0,

26,
0,

26,
91,
0,

91,
0,

51,
91,
0,

91,
0,

91,
0,

49,
0,

91,
0,

42,
91,
0,

2,
0,

2,
0,

57,
58,
0,

59,
0,

53,
0,

92,
0,

3,
92,
0,

92,
0,

91,
0,

50,
91,
0,

89,
91,
0,

25,
0,

25,
91,
0,

26,
0,

26,
91,
0,

91,
0,

51,
91,
0,

91,
0,

91,
0,

49,
0,

91,
0,

58,
0,

66,
0,

68,
0,

82,
0,

57,
0,

52,
91,
0,

24,
91,
0,

90,
91,
0,

91,
0,

87,
91,
0,

58,
0,

66,
0,

68,
0,

82,
0,

57,
0,

52,
91,
0,

24,
91,
0,

90,
91,
0,

91,
0,

87,
91,
0,

71,
0,

79,
0,

64,
0,

62,
0,

70,
0,

72,
0,

63,
0,

73,
0,

74,
0,

65,
0,

57,
58,
0,

86,
91,
0,

71,
0,

79,
0,

64,
0,

62,
0,

70,
0,

72,
0,

63,
0,

73,
0,

74,
0,

65,
0,

57,
58,
0,

86,
91,
0,

61,
0,

67,
0,

77,
0,

78,
0,

75,
0,

81,
0,

80,
0,

69,
0,

85,
0,

84,
0,

83,
0,

61,
0,

67,
0,

77,
0,

78,
0,

75,
0,

81,
0,

80,
0,

69,
0,

85,
0,

84,
0,

83,
0,

76,
0,

76,
0,
0};
# define YYTYPE int
struct yywork { YYTYPE verify, advance; } yycrank[] ={
0,0,	0,0,	1,0,	1,0,	
1,0,	1,0,	1,0,	1,0,	
1,0,	1,0,	1,7,	1,8,	
1,0,	0,0,	1,0,	1,0,	
1,0,	1,0,	1,0,	1,0,	
1,0,	1,0,	1,0,	1,0,	
1,0,	1,0,	1,0,	1,0,	
1,0,	1,0,	1,0,	1,0,	
1,0,	57,57,	1,9,	1,10,	
1,11,	1,12,	1,13,	1,14,	
1,15,	1,16,	1,17,	1,18,	
1,19,	1,20,	1,21,	1,22,	
1,23,	1,24,	1,25,	1,25,	
1,25,	1,25,	1,25,	1,25,	
1,25,	1,25,	23,113,	1,26,	
1,27,	1,28,	1,29,	1,30,	
1,0,	1,0,	1,31,	68,169,	
7,7,	29,125,	1,31,	7,7,	
1,31,	28,124,	30,126,	47,155,	
47,156,	49,156,	49,156,	49,157,	
73,113,	78,195,	79,196,	80,197,	
100,223,	73,184,	75,185,	0,0,	
75,75,	1,31,	0,0,	7,7,	
1,0,	1,0,	1,0,	1,32,	
75,75,	1,0,	1,33,	1,34,	
0,0,	1,35,	0,0,	1,36,	
0,0,	1,37,	1,38,	39,143,	
0,0,	75,187,	0,0,	1,39,	
0,0,	1,40,	38,141,	1,41,	
1,42,	0,0,	0,0,	0,0,	
1,43,	0,0,	38,142,	42,148,	
1,0,	1,44,	1,0,	1,45,	
1,0,	2,0,	2,0,	2,0,	
2,0,	2,0,	2,0,	2,0,	
2,0,	40,144,	51,158,	2,0,	
103,228,	2,0,	2,0,	2,0,	
2,0,	2,0,	2,0,	2,0,	
2,0,	2,0,	2,0,	2,0,	
2,0,	2,0,	2,0,	2,0,	
2,0,	2,0,	2,0,	2,0,	
106,233,	2,9,	104,229,	2,11,	
2,12,	2,13,	2,14,	2,15,	
2,16,	2,17,	34,131,	54,148,	
2,20,	2,21,	2,22,	54,52,	
104,230,	2,25,	2,25,	2,25,	
2,25,	2,25,	2,25,	2,25,	
107,234,	109,238,	2,26,	2,27,	
2,28,	110,239,	2,30,	2,0,	
2,0,	25,114,	112,243,	25,25,	
25,25,	25,25,	25,25,	25,25,	
25,25,	25,25,	25,25,	25,25,	
25,25,	101,224,	33,128,	102,226,	
74,185,	128,250,	74,186,	129,251,	
101,225,	102,227,	33,129,	130,252,	
25,116,	136,257,	74,75,	2,0,	
2,0,	2,0,	2,32,	33,130,	
2,0,	2,33,	142,258,	143,259,	
2,35,	34,132,	2,36,	74,187,	
144,260,	2,38,	3,7,	3,8,	
105,231,	3,7,	2,39,	105,232,	
2,40,	146,261,	2,41,	2,42,	
147,262,	34,133,	153,152,	2,43,	
25,116,	155,156,	74,188,	2,0,	
2,44,	2,0,	2,45,	2,0,	
159,263,	3,7,	3,9,	3,10,	
3,11,	3,12,	3,13,	3,14,	
3,15,	3,16,	3,17,	3,18,	
3,19,	3,20,	3,46,	3,22,	
3,23,	3,24,	3,25,	3,25,	
3,25,	3,25,	3,25,	3,25,	
3,25,	3,25,	3,25,	3,26,	
3,27,	3,47,	3,48,	3,49,	
161,169,	164,264,	3,31,	3,31,	
3,31,	3,31,	3,31,	3,31,	
3,31,	3,31,	3,31,	3,31,	
3,31,	3,31,	3,31,	3,31,	
3,31,	3,31,	3,31,	3,31,	
3,31,	3,31,	3,31,	3,31,	
3,31,	3,31,	3,31,	3,31,	
166,265,	168,169,	169,184,	3,32,	
3,31,	26,118,	3,33,	3,34,	
3,50,	3,35,	3,31,	3,36,	
3,51,	3,37,	3,38,	3,31,	
3,52,	3,31,	3,31,	3,39,	
3,31,	3,40,	3,31,	3,53,	
3,54,	3,31,	3,31,	3,31,	
3,43,	3,31,	3,31,	3,55,	
5,56,	3,44,	171,267,	3,45,	
172,268,	174,272,	177,277,	108,235,	
5,57,	5,58,	26,119,	172,269,	
26,120,	108,236,	26,121,	111,240,	
26,122,	41,145,	173,270,	108,237,	
41,146,	41,146,	41,146,	41,146,	
173,271,	176,275,	111,241,	26,123,	
176,276,	178,278,	111,242,	26,121,	
5,59,	5,60,	5,61,	5,62,	
5,63,	5,64,	5,65,	5,66,	
5,67,	5,68,	5,69,	5,70,	
5,71,	5,72,	5,73,	5,74,	
5,75,	5,75,	5,75,	5,75,	
5,75,	5,75,	5,75,	5,75,	
180,282,	5,76,	5,77,	5,78,	
5,79,	5,80,	175,273,	46,151,	
5,81,	181,283,	183,287,	170,170,	
5,81,	184,288,	5,81,	46,152,	
41,147,	223,312,	182,284,	170,170,	
175,274,	224,313,	53,145,	46,153,	
225,314,	53,146,	53,146,	53,146,	
53,146,	182,285,	46,154,	5,81,	
170,266,	182,286,	226,315,	227,316,	
228,317,	5,82,	179,279,	229,318,	
5,83,	5,84,	230,319,	5,85,	
179,280,	5,86,	187,291,	5,87,	
5,88,	231,320,	179,281,	187,292,	
232,321,	5,89,	233,322,	5,90,	
234,323,	5,91,	5,92,	187,292,	
36,137,	235,324,	5,93,	36,137,	
236,325,	237,326,	238,327,	5,94,	
6,59,	5,95,	6,61,	6,62,	
6,63,	6,64,	6,65,	6,66,	
6,67,	53,159,	239,328,	6,70,	
6,71,	6,72,	240,329,	36,137,	
6,75,	6,75,	6,75,	6,75,	
6,75,	6,75,	6,75,	241,330,	
242,331,	6,76,	6,77,	6,78,	
243,332,	6,80,	250,336,	36,138,	
36,138,	36,138,	36,138,	36,138,	
36,138,	36,138,	36,138,	36,138,	
36,138,	244,333,	10,10,	186,185,	
185,289,	186,186,	257,337,	259,338,	
260,339,	262,340,	10,10,	10,10,	
185,289,	186,75,	11,11,	263,340,	
264,341,	265,342,	267,345,	268,346,	
269,347,	6,82,	11,11,	11,97,	
6,83,	185,290,	186,187,	6,85,	
270,348,	6,86,	271,349,	272,350,	
6,88,	244,333,	273,351,	10,96,	
274,352,	6,89,	275,353,	6,90,	
76,189,	6,91,	6,92,	10,10,	
10,10,	266,343,	6,93,	11,11,	
10,10,	10,10,	266,344,	6,94,	
276,354,	6,95,	277,355,	11,11,	
11,11,	10,10,	266,344,	278,356,	
11,11,	11,11,	10,10,	279,357,	
280,358,	281,359,	10,10,	15,98,	
282,360,	11,11,	10,10,	283,361,	
10,10,	284,362,	11,11,	15,98,	
15,0,	76,190,	11,11,	76,191,	
285,363,	76,192,	11,11,	76,193,	
11,11,	286,364,	287,365,	296,169,	
312,374,	10,10,	313,375,	290,367,	
314,376,	316,377,	76,194,	289,289,	
290,368,	317,378,	76,192,	10,10,	
15,98,	11,11,	188,293,	289,289,	
290,368,	10,10,	318,379,	291,292,	
15,98,	15,98,	188,293,	11,11,	
292,292,	15,98,	15,98,	291,292,	
289,366,	11,11,	319,380,	188,293,	
292,292,	320,381,	15,98,	188,293,	
321,383,	322,384,	323,385,	15,98,	
320,382,	324,386,	325,387,	15,98,	
326,388,	328,389,	330,390,	15,98,	
331,391,	15,98,	22,99,	22,99,	
22,99,	22,99,	22,99,	22,99,	
22,99,	22,99,	22,99,	22,99,	
332,392,	339,395,	341,396,	342,397,	
188,293,	345,398,	15,98,	22,100,	
115,115,	115,115,	115,115,	115,115,	
115,115,	115,115,	115,115,	115,115,	
15,98,	343,344,	346,399,	347,400,	
349,401,	350,402,	15,98,	351,403,	
24,114,	343,344,	24,115,	24,115,	
24,115,	24,115,	24,115,	24,115,	
24,115,	24,115,	24,25,	24,25,	
354,407,	356,409,	357,410,	22,101,	
22,102,	22,103,	22,104,	344,344,	
22,105,	22,106,	22,107,	24,116,	
358,411,	359,412,	22,108,	344,344,	
352,404,	22,109,	352,56,	22,110,	
352,56,	22,111,	22,112,	355,408,	
361,413,	355,56,	116,246,	355,56,	
116,246,	363,414,	24,117,	116,247,	
116,247,	116,247,	116,247,	116,247,	
116,247,	116,247,	116,247,	116,247,	
116,247,	365,416,	374,420,	24,116,	
375,421,	380,424,	31,31,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,127,	364,415,	383,425,	364,56,	
384,426,	364,56,	24,117,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	386,427,	390,428,	396,341,	
397,342,	31,31,	398,432,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	31,31,	31,31,	31,31,	
31,31,	35,134,	353,405,	366,417,	
35,134,	367,368,	376,422,	368,368,	
366,418,	353,406,	399,433,	37,139,	
293,293,	367,368,	37,139,	368,368,	
366,418,	391,429,	400,434,	404,436,	
293,293,	407,437,	408,438,	376,423,	
35,134,	410,439,	414,440,	391,430,	
417,418,	293,293,	418,418,	424,444,	
391,431,	293,293,	37,139,	400,435,	
417,418,	436,445,	418,418,	0,0,	
35,135,	35,135,	35,135,	35,135,	
35,135,	35,135,	35,135,	35,135,	
35,135,	35,135,	37,140,	37,140,	
37,140,	37,140,	37,140,	37,140,	
37,140,	37,140,	37,140,	37,140,	
43,149,	0,0,	293,293,	43,149,	
246,247,	246,247,	246,247,	246,247,	
246,247,	246,247,	246,247,	246,247,	
246,247,	246,247,	0,0,	0,0,	
56,56,	0,0,	0,0,	60,60,	
415,441,	0,0,	0,0,	43,149,	
56,56,	56,160,	0,0,	60,60,	
60,162,	0,0,	415,442,	0,0,	
0,0,	35,136,	0,0,	415,443,	
0,0,	0,0,	0,0,	43,150,	
43,150,	43,150,	43,150,	43,150,	
43,150,	43,150,	43,150,	43,150,	
43,150,	56,56,	0,0,	0,0,	
60,163,	0,0,	0,0,	0,0,	
0,0,	56,161,	56,56,	0,0,	
60,164,	60,60,	56,56,	56,56,	
0,0,	60,60,	60,60,	0,0,	
0,0,	0,0,	0,0,	56,56,	
0,0,	0,0,	60,60,	0,0,	
56,56,	0,0,	0,0,	60,60,	
56,56,	0,0,	61,61,	60,60,	
56,56,	65,167,	56,56,	60,60,	
0,0,	60,60,	61,61,	61,165,	
0,0,	65,167,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	56,56,	
0,0,	0,0,	60,60,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	56,56,	0,0,	61,61,	
60,60,	0,0,	65,167,	56,56,	
0,0,	0,0,	60,60,	61,166,	
61,61,	0,0,	65,168,	65,167,	
61,61,	61,61,	0,0,	65,167,	
65,167,	0,0,	0,0,	0,0,	
0,0,	61,61,	0,0,	0,0,	
65,167,	0,0,	61,61,	0,0,	
0,0,	65,167,	61,61,	0,0,	
72,56,	65,167,	61,61,	0,0,	
61,61,	65,167,	0,0,	65,167,	
72,56,	72,160,	310,311,	310,311,	
310,311,	310,311,	310,311,	310,311,	
310,311,	310,311,	310,311,	310,311,	
0,0,	61,61,	81,81,	0,0,	
65,167,	0,0,	0,0,	0,0,	
0,0,	0,0,	81,81,	61,61,	
81,198,	72,56,	65,167,	0,0,	
0,0,	61,61,	0,0,	81,81,	
65,167,	72,161,	72,56,	81,81,	
0,0,	81,81,	72,56,	72,170,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	72,170,	
0,0,	0,0,	0,0,	0,0,	
72,56,	0,0,	81,81,	0,0,	
72,171,	72,56,	72,56,	72,56,	
72,56,	72,56,	72,56,	83,81,	
81,81,	0,0,	0,0,	0,0,	
0,0,	0,0,	81,81,	83,81,	
0,0,	83,198,	0,0,	0,0,	
0,0,	0,0,	0,0,	72,56,	
83,81,	0,0,	0,0,	0,0,	
83,81,	0,0,	83,81,	85,205,	
72,172,	72,173,	72,174,	72,175,	
0,0,	72,176,	72,177,	72,178,	
0,0,	0,0,	0,0,	72,179,	
0,0,	86,208,	72,180,	83,81,	
72,181,	0,0,	72,182,	72,183,	
0,0,	0,0,	72,56,	0,0,	
84,202,	83,81,	84,81,	83,199,	
0,0,	0,0,	0,0,	83,81,	
0,0,	0,0,	84,81,	83,200,	
84,198,	0,0,	85,206,	0,0,	
0,0,	0,0,	0,0,	84,81,	
83,201,	0,0,	85,206,	84,81,	
85,198,	84,81,	0,0,	87,210,	
86,209,	0,0,	0,0,	85,81,	
0,0,	0,0,	0,0,	85,81,	
86,209,	85,81,	86,198,	0,0,	
88,81,	0,0,	84,81,	0,0,	
0,0,	86,81,	0,0,	0,0,	
88,81,	86,81,	88,198,	86,81,	
84,81,	0,0,	85,81,	0,0,	
0,0,	88,81,	84,81,	84,203,	
0,0,	88,81,	0,0,	88,81,	
85,81,	0,0,	87,211,	85,207,	
86,81,	0,0,	85,81,	0,0,	
0,0,	0,0,	87,211,	84,204,	
87,198,	0,0,	86,81,	0,0,	
88,81,	0,0,	0,0,	87,81,	
86,81,	0,0,	0,0,	87,81,	
0,0,	87,81,	88,81,	89,81,	
0,0,	0,0,	88,212,	0,0,	
88,81,	0,0,	0,0,	89,81,	
0,0,	89,198,	88,213,	90,81,	
0,0,	0,0,	87,81,	0,0,	
89,81,	0,0,	0,0,	90,81,	
89,81,	90,198,	89,81,	0,0,	
87,81,	0,0,	0,0,	0,0,	
90,81,	0,0,	87,81,	0,0,	
90,81,	0,0,	90,81,	0,0,	
0,0,	0,0,	0,0,	89,81,	
91,216,	93,220,	91,81,	91,217,	
91,217,	91,217,	91,217,	0,0,	
89,214,	89,81,	91,81,	90,81,	
91,198,	0,0,	0,0,	89,81,	
0,0,	0,0,	0,0,	91,81,	
0,0,	90,81,	92,81,	91,81,	
0,0,	91,81,	0,0,	90,81,	
0,0,	0,0,	92,81,	0,0,	
92,198,	0,0,	0,0,	0,0,	
0,0,	90,215,	0,0,	92,81,	
93,221,	0,0,	91,81,	92,81,	
0,0,	92,81,	0,0,	0,0,	
93,221,	0,0,	93,198,	0,0,	
91,81,	0,0,	0,0,	91,218,	
0,0,	93,81,	91,81,	0,0,	
0,0,	93,81,	92,81,	93,81,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
92,81,	0,0,	0,0,	0,0,	
0,0,	0,0,	92,81,	0,0,	
93,81,	0,0,	0,0,	0,0,	
0,0,	0,0,	92,219,	0,0,	
0,0,	0,0,	93,81,	0,0,	
0,0,	0,0,	0,0,	0,0,	
93,81,	99,99,	99,99,	99,99,	
99,99,	99,99,	99,99,	99,99,	
99,99,	99,99,	99,99,	114,244,	
114,244,	114,244,	114,244,	114,244,	
114,244,	114,244,	114,244,	114,244,	
114,244,	0,0,	99,222,	0,0,	
0,0,	0,0,	132,253,	0,0,	
0,0,	132,253,	0,0,	0,0,	
114,245,	0,0,	0,0,	0,0,	
0,0,	0,0,	117,248,	117,248,	
117,248,	117,248,	117,248,	117,248,	
117,248,	117,248,	117,248,	117,248,	
0,0,	132,253,	0,0,	0,0,	
0,0,	127,249,	99,222,	117,248,	
117,248,	117,248,	117,248,	117,248,	
117,248,	127,249,	127,249,	0,0,	
114,245,	132,254,	132,254,	132,254,	
132,254,	132,254,	132,254,	132,254,	
132,254,	132,254,	132,254,	334,335,	
334,335,	334,335,	334,335,	334,335,	
334,335,	334,335,	334,335,	334,335,	
334,335,	0,0,	127,249,	117,248,	
117,248,	117,248,	117,248,	117,248,	
117,248,	199,81,	127,249,	127,249,	
0,0,	0,0,	0,0,	127,249,	
127,249,	199,81,	0,0,	199,198,	
0,0,	0,0,	0,0,	0,0,	
127,249,	0,0,	199,81,	0,0,	
0,0,	127,0,	199,81,	0,0,	
199,81,	127,249,	0,0,	0,0,	
0,0,	127,249,	0,0,	127,249,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	199,81,	133,255,	0,0,	
0,0,	133,255,	0,0,	0,0,	
127,249,	0,0,	0,0,	199,81,	
0,0,	199,297,	0,0,	0,0,	
0,0,	199,81,	127,0,	198,294,	
127,0,	0,0,	127,0,	0,0,	
127,0,	133,255,	0,0,	198,294,	
198,295,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	127,0,	
0,0,	0,0,	0,0,	127,0,	
0,0,	133,256,	133,256,	133,256,	
133,256,	133,256,	133,256,	133,256,	
133,256,	133,256,	133,256,	203,300,	
198,294,	0,0,	200,81,	0,0,	
204,302,	0,0,	0,0,	201,81,	
198,296,	198,294,	200,81,	0,0,	
200,198,	198,294,	198,294,	201,81,	
0,0,	201,198,	0,0,	200,81,	
0,0,	0,0,	198,294,	200,81,	
201,81,	200,81,	0,0,	0,0,	
201,81,	0,0,	201,81,	198,294,	
0,0,	0,0,	0,0,	198,294,	
0,0,	198,294,	203,301,	0,0,	
0,0,	0,0,	200,81,	204,303,	
0,0,	0,0,	203,301,	201,81,	
203,198,	0,0,	0,0,	204,303,	
200,81,	204,198,	198,294,	203,81,	
0,0,	201,81,	200,81,	203,81,	
204,81,	203,81,	0,0,	201,81,	
204,81,	0,0,	204,81,	0,0,	
0,0,	0,0,	200,298,	0,0,	
0,0,	0,0,	206,81,	0,0,	
0,0,	0,0,	203,81,	201,299,	
0,0,	0,0,	206,81,	204,81,	
206,198,	0,0,	0,0,	0,0,	
203,81,	0,0,	0,0,	206,81,	
207,81,	204,81,	203,81,	206,81,	
0,0,	206,81,	0,0,	204,81,	
207,81,	0,0,	207,198,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	207,81,	209,81,	0,0,	
0,0,	207,81,	206,81,	207,81,	
0,0,	0,0,	209,81,	0,0,	
209,198,	0,0,	0,0,	0,0,	
206,81,	0,0,	0,0,	209,81,	
211,81,	0,0,	206,81,	209,81,	
207,81,	209,81,	0,0,	0,0,	
211,81,	0,0,	211,198,	0,0,	
0,0,	0,0,	207,81,	0,0,	
0,0,	211,81,	212,81,	0,0,	
207,81,	211,81,	209,81,	211,81,	
0,0,	0,0,	212,81,	0,0,	
212,198,	0,0,	0,0,	207,304,	
209,81,	0,0,	0,0,	212,81,	
213,81,	0,0,	209,81,	212,81,	
211,81,	212,81,	0,0,	0,0,	
213,81,	0,0,	213,198,	0,0,	
0,0,	0,0,	211,81,	0,0,	
0,0,	213,81,	214,81,	0,0,	
211,81,	213,81,	212,81,	213,81,	
0,0,	0,0,	214,81,	0,0,	
214,198,	0,0,	0,0,	0,0,	
212,81,	0,0,	0,0,	214,81,	
215,81,	0,0,	212,81,	214,81,	
213,81,	214,81,	0,0,	0,0,	
215,81,	0,0,	215,198,	0,0,	
0,0,	0,0,	213,81,	0,0,	
213,305,	215,81,	0,0,	0,0,	
213,81,	215,81,	214,81,	215,81,	
217,308,	0,0,	217,81,	0,0,	
0,0,	0,0,	0,0,	0,0,	
214,81,	0,0,	217,81,	0,0,	
217,198,	0,0,	214,81,	0,0,	
215,81,	0,0,	0,0,	217,81,	
218,81,	0,0,	0,0,	217,81,	
214,306,	217,81,	215,81,	0,0,	
218,81,	215,307,	218,198,	0,0,	
215,81,	0,0,	0,0,	0,0,	
0,0,	218,81,	0,0,	0,0,	
219,81,	218,81,	217,81,	218,81,	
0,0,	221,81,	0,0,	0,0,	
219,81,	0,0,	219,198,	0,0,	
217,81,	221,81,	0,0,	221,198,	
0,0,	219,81,	217,81,	0,0,	
218,81,	219,81,	221,81,	219,81,	
0,0,	0,0,	221,81,	0,0,	
221,81,	0,0,	218,81,	0,0,	
0,0,	0,0,	0,0,	0,0,	
218,81,	0,0,	0,0,	0,0,	
219,81,	0,0,	0,0,	0,0,	
0,0,	221,81,	0,0,	0,0,	
218,309,	0,0,	219,81,	0,0,	
0,0,	0,0,	0,0,	221,81,	
219,81,	222,310,	0,0,	222,310,	
0,0,	221,81,	222,311,	222,311,	
222,311,	222,311,	222,311,	222,311,	
222,311,	222,311,	222,311,	222,311,	
245,334,	0,0,	245,334,	0,0,	
0,0,	245,335,	245,335,	245,335,	
245,335,	245,335,	245,335,	245,335,	
245,335,	245,335,	245,335,	297,81,	
298,81,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	297,81,	
298,81,	297,198,	298,198,	0,0,	
0,0,	0,0,	0,0,	0,0,	
297,81,	298,81,	0,0,	0,0,	
297,81,	298,81,	297,81,	298,81,	
299,81,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
299,81,	0,0,	299,198,	0,0,	
301,81,	0,0,	0,0,	297,81,	
298,81,	299,81,	0,0,	0,0,	
301,81,	299,81,	301,198,	299,81,	
0,0,	297,81,	298,81,	0,0,	
0,0,	301,81,	0,0,	297,81,	
298,81,	301,81,	303,81,	301,81,	
0,0,	304,81,	0,0,	0,0,	
299,81,	297,369,	303,81,	0,0,	
303,198,	304,81,	0,0,	304,198,	
0,0,	0,0,	299,81,	303,81,	
301,81,	0,0,	304,81,	303,81,	
299,81,	303,81,	304,81,	305,81,	
304,81,	0,0,	301,81,	0,0,	
0,0,	0,0,	0,0,	305,81,	
301,81,	305,198,	0,0,	0,0,	
0,0,	0,0,	303,81,	0,0,	
305,81,	304,81,	0,0,	0,0,	
305,81,	306,81,	305,81,	0,0,	
303,81,	0,0,	0,0,	304,81,	
304,370,	306,81,	303,81,	306,198,	
0,0,	304,81,	0,0,	307,81,	
0,0,	0,0,	306,81,	305,81,	
0,0,	0,0,	306,81,	307,81,	
306,81,	307,198,	0,0,	0,0,	
0,0,	305,81,	0,0,	0,0,	
307,81,	0,0,	0,0,	305,81,	
307,81,	309,81,	307,81,	0,0,	
0,0,	306,81,	0,0,	0,0,	
0,0,	309,81,	0,0,	309,198,	
0,0,	0,0,	0,0,	306,81,	
0,0,	0,0,	309,81,	307,81,	
306,371,	306,81,	309,81,	0,0,	
309,81,	0,0,	0,0,	0,0,	
0,0,	307,81,	0,0,	0,0,	
0,0,	0,0,	0,0,	307,81,	
0,0,	0,0,	0,0,	0,0,	
0,0,	309,81,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	307,372,	309,373,	309,81,	
0,0,	333,393,	0,0,	333,393,	
0,0,	309,81,	333,394,	333,394,	
333,394,	333,394,	333,394,	333,394,	
333,394,	333,394,	333,394,	333,394,	
369,81,	370,81,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
369,81,	370,81,	369,198,	370,198,	
0,0,	0,0,	0,0,	0,0,	
0,0,	369,81,	370,81,	0,0,	
0,0,	369,81,	370,81,	369,81,	
370,81,	371,81,	372,81,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	371,81,	372,81,	371,198,	
372,198,	0,0,	0,0,	0,0,	
369,81,	370,81,	371,81,	372,81,	
0,0,	0,0,	371,81,	372,81,	
371,81,	372,81,	369,81,	370,81,	
0,0,	0,0,	0,0,	0,0,	
369,81,	370,81,	0,0,	0,0,	
0,0,	0,0,	373,81,	0,0,	
0,0,	371,81,	372,81,	0,0,	
0,0,	0,0,	373,81,	0,0,	
373,198,	0,0,	0,0,	371,81,	
372,419,	0,0,	372,81,	373,81,	
372,81,	371,81,	372,81,	373,81,	
0,0,	373,81,	393,394,	393,394,	
393,394,	393,394,	393,394,	393,394,	
393,394,	393,394,	393,394,	393,394,	
419,81,	0,0,	0,0,	0,0,	
0,0,	0,0,	373,81,	0,0,	
419,81,	0,0,	419,198,	0,0,	
0,0,	0,0,	0,0,	0,0,	
373,81,	419,81,	0,0,	0,0,	
0,0,	419,81,	373,81,	419,81,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
419,81,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	419,81,	0,0,	
0,0,	0,0,	0,0,	0,0,	
419,81,	0,0,	0,0,	0,0,	
0,0};
struct yysvf yysvec[] ={
0,	0,	0,
yycrank+-1,	0,		0,	
yycrank+-128,	yysvec+1,	0,	
yycrank+225,	0,		0,	
yycrank+0,	yysvec+3,	0,	
yycrank+-347,	0,		0,	
yycrank+-439,	yysvec+5,	0,	
yycrank+59,	0,		yyvstop+1,
yycrank+0,	0,		yyvstop+3,
yycrank+0,	0,		yyvstop+5,
yycrank+-513,	0,		0,	
yycrank+-525,	0,		0,	
yycrank+0,	0,		yyvstop+7,
yycrank+0,	0,		yyvstop+9,
yycrank+0,	0,		yyvstop+11,
yycrank+-578,	0,		0,	
yycrank+0,	0,		yyvstop+13,
yycrank+0,	0,		yyvstop+15,
yycrank+0,	0,		yyvstop+17,
yycrank+0,	0,		yyvstop+19,
yycrank+0,	0,		yyvstop+21,
yycrank+0,	0,		yyvstop+23,
yycrank+602,	0,		0,	
yycrank+16,	0,		yyvstop+25,
yycrank+638,	0,		yyvstop+27,
yycrank+147,	0,		yyvstop+29,
yycrank+260,	0,		yyvstop+31,
yycrank+0,	0,		yyvstop+33,
yycrank+13,	0,		0,	
yycrank+11,	0,		yyvstop+35,
yycrank+12,	0,		0,	
yycrank+694,	0,		yyvstop+37,
yycrank+0,	0,		yyvstop+39,
yycrank+106,	yysvec+31,	yyvstop+41,
yycrank+124,	yysvec+31,	yyvstop+43,
yycrank+808,	yysvec+31,	yyvstop+45,
yycrank+455,	yysvec+31,	yyvstop+48,
yycrank+818,	yysvec+31,	yyvstop+51,
yycrank+12,	yysvec+31,	yyvstop+54,
yycrank+10,	yysvec+31,	yyvstop+56,
yycrank+23,	yysvec+31,	yyvstop+58,
yycrank+319,	yysvec+31,	yyvstop+60,
yycrank+11,	yysvec+31,	yyvstop+62,
yycrank+867,	yysvec+31,	yyvstop+64,
yycrank+0,	0,		yyvstop+67,
yycrank+0,	0,		yyvstop+69,
yycrank+312,	0,		yyvstop+71,
yycrank+15,	0,		yyvstop+73,
yycrank+0,	yysvec+29,	yyvstop+75,
yycrank+17,	0,		yyvstop+78,
yycrank+0,	yysvec+31,	yyvstop+80,
yycrank+27,	yysvec+31,	yyvstop+83,
yycrank+0,	yysvec+31,	yyvstop+85,
yycrank+380,	yysvec+31,	yyvstop+88,
yycrank+59,	yysvec+31,	yyvstop+90,
yycrank+0,	yysvec+31,	yyvstop+93,
yycrank+-891,	0,		0,	
yycrank+-24,	yysvec+56,	yyvstop+96,
yycrank+0,	0,		yyvstop+98,
yycrank+0,	yysvec+56,	yyvstop+101,
yycrank+-894,	0,		0,	
yycrank+-957,	0,		0,	
yycrank+0,	yysvec+56,	yyvstop+103,
yycrank+0,	yysvec+56,	yyvstop+105,
yycrank+0,	yysvec+56,	yyvstop+107,
yycrank+-960,	yysvec+56,	0,	
yycrank+0,	yysvec+56,	yyvstop+109,
yycrank+0,	yysvec+56,	yyvstop+111,
yycrank+-20,	yysvec+56,	yyvstop+113,
yycrank+0,	yysvec+56,	yyvstop+115,
yycrank+0,	yysvec+56,	yyvstop+117,
yycrank+0,	yysvec+56,	yyvstop+119,
yycrank+-1023,	0,		0,	
yycrank+38,	0,		yyvstop+121,
yycrank+-162,	yysvec+56,	yyvstop+123,
yycrank+-40,	yysvec+56,	yyvstop+125,
yycrank+-491,	yysvec+56,	yyvstop+127,
yycrank+0,	yysvec+56,	yyvstop+129,
yycrank+-21,	yysvec+56,	0,	
yycrank+-24,	yysvec+56,	yyvstop+131,
yycrank+-21,	yysvec+56,	0,	
yycrank+-998,	yysvec+56,	yyvstop+133,
yycrank+0,	yysvec+56,	yyvstop+135,
yycrank+-1047,	yysvec+56,	yyvstop+137,
yycrank+-1098,	yysvec+56,	yyvstop+139,
yycrank+-1110,	yysvec+56,	yyvstop+141,
yycrank+-1124,	yysvec+56,	yyvstop+144,
yycrank+-1162,	yysvec+56,	yyvstop+147,
yycrank+-1136,	yysvec+56,	yyvstop+150,
yycrank+-1187,	yysvec+56,	yyvstop+152,
yycrank+-1199,	yysvec+56,	yyvstop+154,
yycrank+-1230,	yysvec+56,	yyvstop+156,
yycrank+-1250,	yysvec+56,	yyvstop+158,
yycrank+-1268,	yysvec+56,	yyvstop+160,
yycrank+0,	yysvec+56,	yyvstop+163,
yycrank+0,	yysvec+56,	yyvstop+165,
yycrank+0,	0,		yyvstop+167,
yycrank+0,	0,		yyvstop+169,
yycrank+0,	0,		yyvstop+171,
yycrank+1325,	0,		yyvstop+173,
yycrank+18,	0,		0,	
yycrank+97,	0,		0,	
yycrank+92,	0,		0,	
yycrank+29,	0,		0,	
yycrank+65,	0,		0,	
yycrank+131,	0,		0,	
yycrank+52,	0,		0,	
yycrank+87,	0,		0,	
yycrank+256,	0,		0,	
yycrank+71,	0,		0,	
yycrank+72,	0,		0,	
yycrank+262,	0,		0,	
yycrank+93,	0,		0,	
yycrank+0,	0,		yyvstop+175,
yycrank+1335,	0,		yyvstop+177,
yycrank+620,	yysvec+25,	yyvstop+179,
yycrank+679,	0,		0,	
yycrank+1362,	0,		0,	
yycrank+0,	0,		yyvstop+182,
yycrank+0,	0,		yyvstop+184,
yycrank+0,	0,		yyvstop+186,
yycrank+0,	0,		yyvstop+188,
yycrank+0,	0,		yyvstop+190,
yycrank+0,	0,		yyvstop+192,
yycrank+0,	0,		yyvstop+194,
yycrank+0,	0,		yyvstop+196,
yycrank+0,	0,		yyvstop+198,
yycrank+-1424,	0,		yyvstop+200,
yycrank+109,	yysvec+31,	yyvstop+202,
yycrank+95,	yysvec+31,	yyvstop+204,
yycrank+95,	yysvec+31,	yyvstop+206,
yycrank+0,	0,		yyvstop+208,
yycrank+1389,	yysvec+31,	yyvstop+210,
yycrank+1497,	yysvec+31,	yyvstop+213,
yycrank+0,	0,		yyvstop+216,
yycrank+0,	yysvec+31,	yyvstop+218,
yycrank+102,	yysvec+31,	yyvstop+221,
yycrank+0,	0,		yyvstop+223,
yycrank+0,	yysvec+31,	yyvstop+225,
yycrank+0,	0,		yyvstop+228,
yycrank+0,	yysvec+31,	yyvstop+230,
yycrank+0,	yysvec+31,	yyvstop+233,
yycrank+126,	yysvec+31,	yyvstop+236,
yycrank+113,	yysvec+31,	yyvstop+238,
yycrank+131,	yysvec+31,	yyvstop+240,
yycrank+0,	0,		yyvstop+242,
yycrank+195,	yysvec+31,	yyvstop+244,
yycrank+128,	yysvec+31,	yyvstop+247,
yycrank+0,	yysvec+31,	yyvstop+249,
yycrank+0,	0,		yyvstop+252,
yycrank+0,	yysvec+31,	yyvstop+254,
yycrank+0,	0,		yyvstop+257,
yycrank+0,	0,		yyvstop+259,
yycrank+130,	0,		yyvstop+261,
yycrank+0,	0,		yyvstop+263,
yycrank+188,	0,		yyvstop+265,
yycrank+0,	0,		yyvstop+268,
yycrank+0,	yysvec+155,	yyvstop+270,
yycrank+0,	yysvec+31,	yyvstop+273,
yycrank+140,	yysvec+31,	yyvstop+276,
yycrank+0,	0,		yyvstop+278,
yycrank+-241,	yysvec+56,	0,	
yycrank+0,	yysvec+10,	yyvstop+280,
yycrank+0,	yysvec+56,	yyvstop+282,
yycrank+-242,	yysvec+60,	0,	
yycrank+0,	0,		yyvstop+284,
yycrank+-269,	yysvec+61,	0,	
yycrank+0,	yysvec+56,	yyvstop+287,
yycrank+-270,	yysvec+56,	yyvstop+289,
yycrank+271,	0,		yyvstop+291,
yycrank+-367,	yysvec+56,	yyvstop+293,
yycrank+-284,	yysvec+56,	0,	
yycrank+-244,	yysvec+56,	0,	
yycrank+-251,	yysvec+56,	0,	
yycrank+-242,	yysvec+56,	0,	
yycrank+-313,	yysvec+56,	0,	
yycrank+-268,	yysvec+56,	0,	
yycrank+-246,	yysvec+56,	0,	
yycrank+-280,	yysvec+56,	0,	
yycrank+-343,	yysvec+56,	0,	
yycrank+-290,	yysvec+56,	0,	
yycrank+-296,	yysvec+56,	0,	
yycrank+-321,	yysvec+56,	0,	
yycrank+-313,	yysvec+56,	0,	
yycrank+-370,	yysvec+56,	0,	
yycrank+-468,	yysvec+56,	yyvstop+295,
yycrank+-469,	yysvec+56,	yyvstop+297,
yycrank+-407,	yysvec+56,	0,	
yycrank+-566,	yysvec+56,	0,	
yycrank+0,	yysvec+56,	yyvstop+300,
yycrank+0,	yysvec+56,	yyvstop+302,
yycrank+0,	yysvec+56,	yyvstop+304,
yycrank+0,	yysvec+56,	yyvstop+306,
yycrank+0,	yysvec+56,	yyvstop+308,
yycrank+0,	yysvec+56,	yyvstop+310,
yycrank+0,	yysvec+56,	yyvstop+312,
yycrank+0,	yysvec+56,	yyvstop+314,
yycrank+0,	yysvec+56,	yyvstop+316,
yycrank+-1522,	yysvec+56,	yyvstop+318,
yycrank+-1417,	yysvec+56,	yyvstop+320,
yycrank+-1510,	yysvec+56,	yyvstop+322,
yycrank+-1515,	yysvec+56,	yyvstop+324,
yycrank+0,	yysvec+56,	yyvstop+326,
yycrank+-1546,	yysvec+56,	yyvstop+328,
yycrank+-1551,	yysvec+56,	yyvstop+331,
yycrank+0,	yysvec+56,	yyvstop+334,
yycrank+-1582,	yysvec+56,	yyvstop+336,
yycrank+-1600,	yysvec+56,	yyvstop+339,
yycrank+0,	yysvec+56,	yyvstop+341,
yycrank+-1618,	yysvec+56,	yyvstop+343,
yycrank+0,	yysvec+56,	yyvstop+346,
yycrank+-1636,	yysvec+56,	yyvstop+348,
yycrank+-1654,	yysvec+56,	yyvstop+351,
yycrank+-1672,	yysvec+56,	yyvstop+354,
yycrank+-1690,	yysvec+56,	yyvstop+356,
yycrank+-1708,	yysvec+56,	yyvstop+358,
yycrank+0,	yysvec+56,	yyvstop+360,
yycrank+-1734,	yysvec+56,	yyvstop+362,
yycrank+-1752,	yysvec+56,	yyvstop+365,
yycrank+-1772,	yysvec+56,	yyvstop+367,
yycrank+0,	yysvec+56,	yyvstop+370,
yycrank+-1777,	yysvec+56,	yyvstop+372,
yycrank+1834,	0,		0,	
yycrank+342,	0,		0,	
yycrank+320,	0,		0,	
yycrank+329,	0,		0,	
yycrank+323,	0,		0,	
yycrank+323,	0,		0,	
yycrank+331,	0,		0,	
yycrank+327,	0,		0,	
yycrank+329,	0,		0,	
yycrank+345,	0,		0,	
yycrank+345,	0,		0,	
yycrank+347,	0,		0,	
yycrank+352,	0,		0,	
yycrank+354,	0,		0,	
yycrank+358,	0,		0,	
yycrank+359,	0,		0,	
yycrank+367,	0,		0,	
yycrank+385,	0,		0,	
yycrank+370,	0,		0,	
yycrank+398,	0,		0,	
yycrank+399,	0,		0,	
yycrank+380,	0,		0,	
yycrank+444,	yysvec+114,	yyvstop+375,
yycrank+1849,	0,		0,	
yycrank+832,	0,		0,	
yycrank+0,	yysvec+246,	yyvstop+378,
yycrank+0,	yysvec+117,	yyvstop+380,
yycrank+0,	0,		yyvstop+382,
yycrank+388,	yysvec+31,	yyvstop+384,
yycrank+0,	yysvec+31,	yyvstop+386,
yycrank+0,	yysvec+31,	yyvstop+389,
yycrank+0,	0,		yyvstop+392,
yycrank+0,	yysvec+31,	yyvstop+394,
yycrank+0,	0,		yyvstop+397,
yycrank+0,	yysvec+31,	yyvstop+399,
yycrank+419,	yysvec+31,	yyvstop+402,
yycrank+0,	yysvec+31,	yyvstop+404,
yycrank+416,	yysvec+31,	yyvstop+407,
yycrank+402,	yysvec+31,	yyvstop+409,
yycrank+0,	0,		yyvstop+411,
yycrank+424,	yysvec+31,	yyvstop+413,
yycrank+430,	yysvec+31,	yyvstop+415,
yycrank+-481,	yysvec+10,	yyvstop+418,
yycrank+-482,	yysvec+11,	yyvstop+420,
yycrank+-514,	yysvec+56,	0,	
yycrank+-451,	yysvec+56,	0,	
yycrank+-426,	yysvec+56,	0,	
yycrank+-433,	yysvec+56,	0,	
yycrank+-425,	yysvec+56,	0,	
yycrank+-426,	yysvec+56,	0,	
yycrank+-434,	yysvec+56,	0,	
yycrank+-430,	yysvec+56,	0,	
yycrank+-431,	yysvec+56,	0,	
yycrank+-442,	yysvec+56,	0,	
yycrank+-453,	yysvec+56,	0,	
yycrank+-455,	yysvec+56,	0,	
yycrank+-463,	yysvec+56,	0,	
yycrank+-464,	yysvec+56,	0,	
yycrank+-466,	yysvec+56,	0,	
yycrank+-467,	yysvec+56,	0,	
yycrank+-477,	yysvec+56,	0,	
yycrank+-486,	yysvec+56,	0,	
yycrank+-469,	yysvec+56,	0,	
yycrank+-495,	yysvec+56,	0,	
yycrank+-500,	yysvec+56,	0,	
yycrank+-478,	yysvec+56,	0,	
yycrank+0,	yysvec+169,	0,	
yycrank+-559,	yysvec+56,	yyvstop+422,
yycrank+-560,	yysvec+56,	0,	
yycrank+-571,	yysvec+56,	0,	
yycrank+-576,	yysvec+56,	yyvstop+425,
yycrank+-780,	yysvec+56,	yyvstop+427,
yycrank+0,	yysvec+56,	yyvstop+429,
yycrank+0,	0,		yyvstop+431,
yycrank+-552,	yysvec+56,	yyvstop+434,
yycrank+-1859,	yysvec+56,	yyvstop+436,
yycrank+-1860,	yysvec+56,	yyvstop+438,
yycrank+-1884,	yysvec+56,	yyvstop+441,
yycrank+0,	yysvec+56,	yyvstop+444,
yycrank+-1896,	yysvec+56,	yyvstop+446,
yycrank+0,	yysvec+56,	yyvstop+449,
yycrank+-1918,	yysvec+56,	yyvstop+451,
yycrank+-1921,	yysvec+56,	yyvstop+454,
yycrank+-1943,	yysvec+56,	yyvstop+456,
yycrank+-1965,	yysvec+56,	yyvstop+459,
yycrank+-1979,	yysvec+56,	yyvstop+461,
yycrank+0,	yysvec+56,	yyvstop+463,
yycrank+-2001,	yysvec+56,	yyvstop+465,
yycrank+986,	0,		0,	
yycrank+0,	yysvec+310,	yyvstop+467,
yycrank+518,	0,		0,	
yycrank+499,	0,		0,	
yycrank+499,	0,		0,	
yycrank+0,	0,		yyvstop+469,
yycrank+504,	0,		0,	
yycrank+500,	0,		0,	
yycrank+521,	0,		0,	
yycrank+532,	0,		0,	
yycrank+532,	0,		0,	
yycrank+539,	0,		0,	
yycrank+539,	0,		0,	
yycrank+536,	0,		0,	
yycrank+532,	0,		0,	
yycrank+541,	0,		0,	
yycrank+541,	0,		0,	
yycrank+0,	0,		yyvstop+471,
yycrank+545,	0,		0,	
yycrank+0,	0,		yyvstop+473,
yycrank+547,	0,		0,	
yycrank+550,	0,		0,	
yycrank+544,	0,		0,	
yycrank+2058,	0,		0,	
yycrank+1399,	0,		0,	
yycrank+0,	yysvec+334,	yyvstop+475,
yycrank+0,	yysvec+31,	yyvstop+477,
yycrank+0,	yysvec+31,	yyvstop+480,
yycrank+0,	yysvec+31,	yyvstop+483,
yycrank+563,	yysvec+31,	yyvstop+486,
yycrank+0,	yysvec+31,	yyvstop+488,
yycrank+-615,	yysvec+60,	0,	
yycrank+-616,	yysvec+61,	0,	
yycrank+-629,	yysvec+56,	0,	
yycrank+-655,	yysvec+56,	yyvstop+491,
yycrank+-583,	yysvec+56,	0,	
yycrank+-575,	yysvec+56,	0,	
yycrank+-574,	yysvec+56,	0,	
yycrank+0,	yysvec+56,	yyvstop+493,
yycrank+-579,	yysvec+56,	0,	
yycrank+-572,	yysvec+56,	0,	
yycrank+-586,	yysvec+56,	0,	
yycrank+-614,	yysvec+56,	0,	
yycrank+-717,	yysvec+56,	0,	
yycrank+-599,	yysvec+56,	0,	
yycrank+-621,	yysvec+56,	0,	
yycrank+-595,	yysvec+56,	0,	
yycrank+-589,	yysvec+56,	0,	
yycrank+-607,	yysvec+56,	0,	
yycrank+-606,	yysvec+56,	0,	
yycrank+0,	yysvec+56,	yyvstop+495,
yycrank+-620,	yysvec+56,	0,	
yycrank+0,	yysvec+56,	yyvstop+497,
yycrank+-626,	yysvec+56,	0,	
yycrank+-655,	yysvec+56,	0,	
yycrank+-621,	yysvec+56,	0,	
yycrank+-776,	yysvec+56,	0,	
yycrank+-773,	yysvec+56,	0,	
yycrank+-775,	yysvec+56,	yyvstop+499,
yycrank+-2068,	yysvec+56,	yyvstop+501,
yycrank+-2069,	yysvec+56,	yyvstop+504,
yycrank+-2093,	yysvec+56,	yyvstop+507,
yycrank+-2094,	yysvec+56,	yyvstop+510,
yycrank+-2130,	yysvec+56,	yyvstop+512,
yycrank+654,	0,		0,	
yycrank+630,	0,		0,	
yycrank+717,	0,		0,	
yycrank+0,	0,		yyvstop+515,
yycrank+0,	0,		yyvstop+517,
yycrank+0,	0,		yyvstop+519,
yycrank+633,	0,		0,	
yycrank+0,	0,		yyvstop+521,
yycrank+0,	0,		yyvstop+523,
yycrank+638,	0,		0,	
yycrank+648,	0,		0,	
yycrank+0,	0,		yyvstop+525,
yycrank+676,	0,		0,	
yycrank+0,	0,		yyvstop+527,
yycrank+0,	0,		yyvstop+529,
yycrank+0,	0,		yyvstop+531,
yycrank+685,	0,		0,	
yycrank+733,	0,		0,	
yycrank+0,	0,		yyvstop+533,
yycrank+2154,	0,		0,	
yycrank+0,	yysvec+393,	yyvstop+535,
yycrank+0,	yysvec+31,	yyvstop+538,
yycrank+-740,	yysvec+10,	0,	
yycrank+-741,	yysvec+11,	0,	
yycrank+-706,	yysvec+56,	0,	
yycrank+-716,	yysvec+56,	0,	
yycrank+-729,	yysvec+56,	0,	
yycrank+0,	yysvec+56,	yyvstop+541,
yycrank+0,	yysvec+56,	yyvstop+543,
yycrank+0,	yysvec+56,	yyvstop+545,
yycrank+-727,	yysvec+56,	0,	
yycrank+0,	yysvec+56,	yyvstop+547,
yycrank+0,	yysvec+56,	yyvstop+549,
yycrank+-721,	yysvec+56,	0,	
yycrank+-730,	yysvec+56,	0,	
yycrank+0,	yysvec+56,	yyvstop+551,
yycrank+-732,	yysvec+56,	0,	
yycrank+0,	yysvec+56,	yyvstop+553,
yycrank+0,	yysvec+56,	yyvstop+555,
yycrank+0,	yysvec+56,	yyvstop+557,
yycrank+-741,	yysvec+56,	0,	
yycrank+-796,	yysvec+56,	0,	
yycrank+0,	yysvec+56,	yyvstop+559,
yycrank+-796,	yysvec+56,	0,	
yycrank+-798,	yysvec+56,	yyvstop+561,
yycrank+-2164,	yysvec+56,	yyvstop+564,
yycrank+0,	0,		yyvstop+567,
yycrank+0,	0,		yyvstop+569,
yycrank+0,	0,		yyvstop+571,
yycrank+0,	0,		yyvstop+573,
yycrank+746,	0,		0,	
yycrank+0,	0,		yyvstop+575,
yycrank+0,	0,		yyvstop+577,
yycrank+0,	0,		yyvstop+579,
yycrank+0,	0,		yyvstop+581,
yycrank+0,	0,		yyvstop+583,
yycrank+0,	0,		yyvstop+585,
yycrank+0,	0,		yyvstop+587,
yycrank+0,	yysvec+56,	yyvstop+589,
yycrank+0,	yysvec+56,	yyvstop+591,
yycrank+0,	yysvec+56,	yyvstop+593,
yycrank+0,	yysvec+56,	yyvstop+595,
yycrank+-752,	yysvec+56,	0,	
yycrank+0,	yysvec+56,	yyvstop+597,
yycrank+0,	yysvec+56,	yyvstop+599,
yycrank+0,	yysvec+56,	yyvstop+601,
yycrank+0,	yysvec+56,	yyvstop+603,
yycrank+0,	yysvec+56,	yyvstop+605,
yycrank+0,	yysvec+56,	yyvstop+607,
yycrank+0,	yysvec+56,	yyvstop+609,
yycrank+0,	0,		yyvstop+611,
yycrank+0,	yysvec+56,	yyvstop+613,
0,	0,	0};
struct yywork *yytop = yycrank+2268;
struct yysvf *yybgin = yysvec+1;
char yymatch[] ={
00  ,01  ,01  ,01  ,01  ,01  ,01  ,01  ,
01  ,011 ,012 ,01  ,011 ,01  ,01  ,01  ,
01  ,01  ,01  ,01  ,01  ,01  ,01  ,01  ,
01  ,01  ,01  ,01  ,01  ,01  ,01  ,01  ,
011 ,01  ,'"' ,01  ,01  ,01  ,01  ,01  ,
01  ,01  ,'*' ,'+' ,01  ,'+' ,01  ,'/' ,
'0' ,'0' ,'0' ,'0' ,'0' ,'0' ,'0' ,'0' ,
'8' ,'8' ,01  ,01  ,01  ,'=' ,01  ,01  ,
01  ,'A' ,'A' ,'A' ,'A' ,'E' ,'A' ,'G' ,
'G' ,'G' ,'G' ,'G' ,'G' ,'G' ,'G' ,'G' ,
'G' ,'G' ,'G' ,'G' ,'G' ,'G' ,'G' ,'G' ,
'X' ,'G' ,'G' ,01  ,01  ,01  ,01  ,'G' ,
01  ,'A' ,'b' ,'A' ,'b' ,'E' ,'b' ,'G' ,
'h' ,'G' ,'G' ,'G' ,'G' ,'G' ,'G' ,'G' ,
'G' ,'G' ,'G' ,'h' ,'G' ,'G' ,'G' ,'h' ,
'X' ,'G' ,'G' ,01  ,01  ,01  ,01  ,01  ,
0};
char yyextra[] ={
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,1,1,1,1,1,1,0,
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,1,0,0,0,
0,0,0,0,0,0,0,0,
0};


/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *
 * static char *sccsid = "@(#) Release 3 NDIX    @(#) ncform 3.1 87/12/15"
 */

int yylineno =1;
# define YYU(x) x
# define NLSTATE yyprevious=YYNEWLINE
char yytext[YYLMAX];
struct yysvf *yylstate [YYLMAX], **yylsp, **yyolsp;
char yysbuf[YYLMAX];
char *yysptr = yysbuf;
int *yyfnd;
extern struct yysvf *yyestate;
int yyprevious = YYNEWLINE;
yylook(){
	register struct yysvf *yystate, **lsp;
	register struct yywork *yyt;
	struct yysvf *yyz;
	int yych;
	struct yywork *yyr;
# ifdef LEXDEBUG
	int debug;
# endif
	char *yylastch;
	/* start off machines */
# ifdef LEXDEBUG
	debug = 0;
# endif
	if (!yymorfg)
		yylastch = yytext;
	else {
		yymorfg=0;
		yylastch = yytext+yyleng;
		}
	for(;;){
		lsp = yylstate;
		yyestate = yystate = yybgin;
		if (yyprevious==YYNEWLINE) yystate++;
		for (;;){
# ifdef LEXDEBUG
			if(debug)fprintf(yyout,"state %d\n",yystate-yysvec-1);
# endif
			yyt = yystate->yystoff;
			if(yyt == yycrank){		/* may not be any transitions */
				yyz = yystate->yyother;
				if(yyz == 0)break;
				if(yyz->yystoff == yycrank)break;
				}
			*yylastch++ = yych = input();
		tryagain:
# ifdef LEXDEBUG
			if(debug){
				fprintf(yyout,"char ");
				allprint(yych);
				putchar('\n');
				}
# endif
			yyr = yyt;
			/* The old lex driver compared (int)yyt with (int)yycrank. On a 64-bit host that
			 * keeps only the low 32 bits of each address, as signed numbers. When ASLR loads
			 * the program so that yycrank (18184 bytes) spans an address whose low 32 bits are
			 * 0x80000000, a yyt above that address reads as smaller than yycrank and the lexer
			 * goes wrong. Measured on FL02.s: 5 SIGSEGV in 4,000,000 runs; the two crashes
			 * logged both had the program loaded at a base whose low 32 bits are 0x7ffe1000,
			 * which puts yycrank at 0x7ffffe20..0x80004528 (BUGS.md P8). Every yystoff in
			 * yysvec points into yycrank, so the pointers are compared as they are. */
			if (yyt > yycrank){
				yyt = yyr + yych;
				if (yyt <= yytop && yyt->verify+yysvec == yystate){
					if(yyt->advance+yysvec == YYLERR)	/* error transitions */
						{unput(*--yylastch);break;}
					*lsp++ = yystate = yyt->advance+yysvec;
					goto contin;
					}
				}
# ifdef YYOPTIM
			else if(yyt < yycrank) {		/* r < yycrank */
				yyt = yyr = yycrank+(yycrank-yyt);
# ifdef LEXDEBUG
				if(debug)fprintf(yyout,"compressed state\n");
# endif
				yyt = yyt + yych;
				if(yyt <= yytop && yyt->verify+yysvec == yystate){
					if(yyt->advance+yysvec == YYLERR)	/* error transitions */
						{unput(*--yylastch);break;}
					*lsp++ = yystate = yyt->advance+yysvec;
					goto contin;
					}
				yyt = yyr + YYU(yymatch[yych]);
# ifdef LEXDEBUG
				if(debug){
					fprintf(yyout,"try fall back character ");
					allprint(YYU(yymatch[yych]));
					putchar('\n');
					}
# endif
				if(yyt <= yytop && yyt->verify+yysvec == yystate){
					if(yyt->advance+yysvec == YYLERR)	/* error transition */
						{unput(*--yylastch);break;}
					*lsp++ = yystate = yyt->advance+yysvec;
					goto contin;
					}
				}
			if ((yystate = yystate->yyother) && (yyt= yystate->yystoff) != yycrank){
# ifdef LEXDEBUG
				if(debug)fprintf(yyout,"fall back to state %d\n",yystate-yysvec-1);
# endif
				goto tryagain;
				}
# endif
			else
				{unput(*--yylastch);break;}
		contin:
# ifdef LEXDEBUG
			if(debug){
				fprintf(yyout,"state %d char ",yystate-yysvec-1);
				allprint(yych);
				putchar('\n');
				}
# endif
			;
			}
# ifdef LEXDEBUG
		if(debug){
			fprintf(yyout,"stopped at %d with ",*(lsp-1)-yysvec-1);
			allprint(yych);
			putchar('\n');
			}
# endif
		while (lsp-- > yylstate){
			*yylastch-- = 0;
			if (*lsp != 0 && (yyfnd= (*lsp)->yystops) && *yyfnd > 0){
				yyolsp = lsp;
				if(yyextra[*yyfnd]){		/* must backup */
					while(yyback((*lsp)->yystops,-*yyfnd) != 1 && lsp > yylstate){
						lsp--;
						unput(*yylastch--);
						}
					}
				yyprevious = YYU(*yylastch);
				yylsp = lsp;
				yyleng = yylastch-yytext+1;
				yytext[yyleng] = 0;
# ifdef LEXDEBUG
				if(debug){
					fprintf(yyout,"\nmatch ");
					sprint(yytext);
					fprintf(yyout," action %d\n",*yyfnd);
					}
# endif
				return(*yyfnd++);
				}
			unput(*yylastch);
			}
		if (yytext[0] == 0  /* && feof(yyin) */)
			{
			yysptr=yysbuf;
			return(0);
			}
		yyprevious = yytext[0] = input();
		if (yyprevious>0)
			output(yyprevious);
		yylastch=yytext;
# ifdef LEXDEBUG
		if(debug)putchar('\n');
# endif
		}
	}
yyback(p, m)
	int *p;
{
if (p==0) return(0);
while (*p)
	{
	if (*p++ == m)
		return(1);
	}
return(0);
}
	/* the following are only used in the lex library */
yyinput(){
	return(input());
	}
yyoutput(c)
  int c; {
	output(c);
	}
yyunput(c)
   int c; {
	unput(c);
	}
