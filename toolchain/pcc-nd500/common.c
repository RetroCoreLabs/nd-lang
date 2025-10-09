/* @(#)common.c	4.3	85/11/13	(c) ACE */
/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)common.c	3.1	 88/08/24
| Function	: Service routines common to both pass1 and pass2
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|  struct dopest indope[] : Array of structures of structure type dopest.
|			  indope[] holds op info.
|--------------------------------- HISTORY -----------------------------------
|Version:   Date	:    Author	:         Notes
|  1.1	| 18-NOV-1985	|		| Initial version.
`---------------------------------------------------------------------------*/

# ifdef PCC1
#  include "mfile1.h"
# endif
# ifdef PCC2
#  include "mfile2.h"
# endif
# ifdef INTCONV
#  include "intconv.h"
# endif

struct dopest indope[] = {
FREE,		"FREE",		LTYPE,
NAME,		"NAME",		LTYPE,
STRING,		"STRING",	LTYPE,
REG,		"REG",		LTYPE,
OREG,		"OREG",		LTYPE,
EADDR,		"EADDR",	LTYPE,
ICON,		"ICON",		LTYPE,
FCON,		"FCON",		LTYPE,
CCODES,		"CCODES",	LTYPE,
UNARY MINUS,	"U-",		UTYPE,
UNARY MUL,	"U*",		UTYPE,
UNARY AND,	"U&",		UTYPE,
UNARY CALL,	"UCALL",	UTYPE|CALLFLG,
UNARY FORTCALL,	"UFCALL",	UTYPE|CALLFLG,
NOT,		"!",		UTYPE|LOGFLG,
COMPL,		"~",		UTYPE,
FORCE,		"FORCE",	UTYPE,
INIT,		"INIT",		UTYPE,
SCONV,		"SCONV",	UTYPE,
PCONV,		"PCONV",	UTYPE,
PLUS,		"+",		BITYPE|FLOFLG|SIMPFLG|COMMFLG,
ASG PLUS,	"+=",		BITYPE|ASGFLG|ASGOPFLG|FLOFLG|SIMPFLG|COMMFLG,
MINUS,		"-",		BITYPE|FLOFLG|SIMPFLG,
ASG MINUS,	"-=",		BITYPE|FLOFLG|SIMPFLG|ASGFLG|ASGOPFLG,
MUL,		"*",		BITYPE|FLOFLG|MULFLG,
ASG MUL,	"*=",		BITYPE|FLOFLG|MULFLG|ASGFLG|ASGOPFLG,
AND,		"&",		BITYPE|SIMPFLG|COMMFLG,
ASG AND,	"&=",		BITYPE|SIMPFLG|COMMFLG|ASGFLG|ASGOPFLG,
QUEST,		"?",		BITYPE,
COLON,		":",		BITYPE,
ANDAND,		"&&",		BITYPE|LOGFLG,
OROR,		"||",		BITYPE|LOGFLG,
CM,		",",		BITYPE,
COMOP,		",OP",		BITYPE,
ASSIGN,		"=",		BITYPE|ASGFLG,
DIV,		"/",		BITYPE|FLOFLG|MULFLG|DIVFLG,
ASG DIV,	"/=",		BITYPE|FLOFLG|MULFLG|DIVFLG|ASGFLG|ASGOPFLG,
MOD,		"%",		BITYPE|DIVFLG,
ASG MOD,	"%=",		BITYPE|DIVFLG|ASGFLG|ASGOPFLG,
LS,		"<<",		BITYPE|SHFFLG,
ASG LS,		"<<=",		BITYPE|SHFFLG|ASGFLG|ASGOPFLG,
RS,		">>",		BITYPE|SHFFLG,
ASG RS,		">>=",		BITYPE|SHFFLG|ASGFLG|ASGOPFLG,
OR,		"|",		BITYPE|COMMFLG|SIMPFLG,
ASG OR,		"|=",		BITYPE|COMMFLG|SIMPFLG|ASGFLG|ASGOPFLG,
ER,		"^",		BITYPE|COMMFLG|SIMPFLG,
ASG ER,		"^=",		BITYPE|COMMFLG|SIMPFLG|ASGFLG|ASGOPFLG,
INCR,		"++",		BITYPE|ASGFLG,
DECR,		"--",		BITYPE|ASGFLG,
STREF,		"->",		BITYPE,
CALL,		"CALL",		BITYPE|CALLFLG,
FORTCALL,	"FCALL",	BITYPE|CALLFLG,
EQ,		"==",		BITYPE|LOGFLG,
NE,		"!=",		BITYPE|LOGFLG,
LE,		"<=",		BITYPE|LOGFLG,
LT,		"<",		BITYPE|LOGFLG,
GE,		">=",		BITYPE|LOGFLG,
GT,		">",		BITYPE|LOGFLG,
UGT,		"UGT",		BITYPE|LOGFLG,
UGE,		"UGE",		BITYPE|LOGFLG,
ULT,		"ULT",		BITYPE|LOGFLG,
ULE,		"ULE",		BITYPE|LOGFLG,
ARS,		"A>>",		BITYPE,
TYPE,		"TYPE",		LTYPE,
LB,		"[",		BITYPE,
CBRANCH,	"CBRANCH",	BITYPE,
FLD,		"FLD",		UTYPE,
PMCONV,		"PMCONV",	BITYPE,
PVCONV,		"PVCONV",	BITYPE,
RETURN,		"RETURN",	BITYPE|ASGFLG|ASGOPFLG,
CAST,		"CAST",		BITYPE|ASGFLG|ASGOPFLG,
GOTO,		"GOTO",		UTYPE,
STASG,		"STASG",	BITYPE|ASGFLG,
STARG,		"STARG",	UTYPE,
STCALL,		"STCALL",	BITYPE|CALLFLG,
UNARY STCALL,	"USTCALL",	UTYPE|CALLFLG,

-1,		0
};
