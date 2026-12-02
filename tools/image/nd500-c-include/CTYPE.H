/* NC - Norsk Data C - "ctype.h" std include file Apr-08-88 */
/* character predicates */
#ifndef _STD_CTYPE_INC
#define _STD_CTYPE_INC
#define _U 01
#define _L 02
#define _N 04
#define _S 010
#define _P 020
#define _C 040
#define _B 0100
#define _X 0200

/* array indexed with offset 1 returning 0 for EOF */
#ifdef ND100
extern unsigned char _ctype[257];
#else
extern unsigned char _ctype[];
#endif

#define isalpha(c)  (_ctype[(c)+1]&(_U|_L))
#define isupper(c)  (((c)>='A')&&((c)<='Z'))
#define islower(c)  (((c)>='a')&&((c)<='z'))
#define isdigit(c)  (((c)>='0')&&((c)<='9'))
#define isxdigit(c) (_ctype[(c)+1]&_X)
#define isalnum(c)  (_ctype[(c)+1]&(_U|_L|_N))
#define isspace(c)  (_ctype[(c)+1]&_S)
#define ispunct(c)  (_ctype[(c)+1]&_P)
#define isprint(c)  (_ctype[(c)+1]&(_P|_U|_L|_N|_B))
#define isgraph(c)  (_ctype[(c)+1]&(_P|_U|_L|_N))
#define iscntrl(c)  (((c)>=0200)||(_ctype[(c)+1]&_C))
#define isascii(c)  (((c)>=0)&&((c)<=0177))
#define _toupper(c) ((c)-32)
#define _tolower(c) ((c)+32)
#define toascii(c)  ((c)&0177)
#endif
