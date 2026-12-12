/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)mfile2.h	3.1	 88/08/24
| Function	: Second pass definitions
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|   union ndu	: Basic tree node structure.
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 29-JAN 1985	| Eric Padua	| Documentation.
|  2.1	| 06-FEB 1985	| Steve Marsden	| Implement code generator changes.
`---------------------------------------------------------------------------*/
# ifndef MFILE2_H
# define MFILE2_H

# include "macdefs.h"
# include "mac2defs.h"
# include "manifest.h"

#include <string.h>
#include <stdarg.h>

# ifdef ONEPASS

/*	bunch of stuff for putting the passes together... */
# define crslab crs2lab
# define where where2
# define xdebug x2debug
# define tdebug t2debug
# define deflab def2lab
# define edebug e2debug
# define eprint e2print
# define getlab get2lab
# define filename ftitle
# endif ONEPASS

/*	cookies, used as arguments to codgen */

# define FOREFF 01 /* compute for effects only */
# define INAREG 02 /* compute into a register */
# define INTAREG 04 /* compute into a scratch register */
# define INBREG 010 /* compute into a lvalue register */
# define INTBREG 020 /* compute into a scratch lvalue register */
# define FORCC 040 /* compute for condition codes only */
/* FORARG and INTEMP are carefully not conflicting with shapes */
# define INTEMP 010000 /* compute into a temporary location */
# define FORARG 020000 /* compute for an argument of a function */
# define FORREW 040000 /* search the table, looking for a rewrite rule */

	/* OP descriptors */
	/* the ASG operator may be used on some of these */

# define OPSIMP 010000    /* +, -, &, |, ^ */
# define OPCOMM 010002  /* +, &, |, ^ */
# define OPMUL 010004  /* *, / */
# define OPDIV 010006 /* /, % */
# define OPUNARY 010010  /* unary ops */
# define OPLEAF 010012  /* leaves */
# define OPANY 010014  /* any op... */
# define OPLOG 010016 /* logical ops */
# define OPFLOAT 010020 /* +, -, *, or / (for floats) */
# define OPSHFT 010022  /* <<, >> */
# define OPLTYPE 010024  /* leaf type nodes (e.g, NAME, ICON, etc. ) */

	/* match returns */

# define MNOPE 010000
# define MDONE 010001

	/* shapes */

# define SANY 01	/* same as FOREFF */
# define SAREG 02	/* same as INAREG */
# define STAREG 04	/* same as INTAREG */
# define SBREG 010	/* same as INBREG */
# define STBREG 020	/* same as INTBREG */
# define SCC 040	/* same as FORCC */
# define SNAME 0100
# define SCON 0200
# define SFLD 0400
# define SOREG 01000
# define STARNM 02000
# define STARREG 04000
# define SWADD 040000
# define SPECIAL 0100000

/* define subvalues for SPECIAL */

# define SPZERO 0
# define SPONE 1
# define SPMONE 2
# define SPFCON 4
# define SPFZERO 010

# define SZERO (SPECIAL|SPZERO)
# define SONE (SPECIAL|SPONE)
# define SMONE (SPECIAL|SPMONE)
# define SFCON (SPECIAL|SPFCON)
# define SFZERO (SPECIAL|SPFZERO)

	/* types */

# define TCHAR 01
# define TSHORT 02
# define TINT 04
# define TLONG 010
# define TFLOAT 020
# define TDOUBLE 040
# define TPOINT 0100
# define TUCHAR 0200
# define TUSHORT 0400
# define TUNSIGNED 01000
# define TULONG 02000
# define TPTRTO 04000  /* pointer to one of the above */
# define TANY 010000  /* matches anything within reason */
# define TSTRUCT 020000   /* structure or union */

	/* reclamation cookies */

# define RNULL 0    /* clobber result */
# define RLEFT 01
# define RRIGHT 02
# define RESC1 04
# define RESC2 010
# define RESC3 020
# define RESCC 04000
# define RNOP 010000   /* DANGER: can cause loops.. */

	/* needs */

# define NAREG 01
# define NACOUNT 03
# define NAMASK 017
# define NASL 04  /* share left register */
# define NASR 010 /* share right register */
# define NBREG 020
# define NBCOUNT 060
# define NBMASK 0360
# define NBSL 0100
# define NBSR 0200
# define NTEMP 0400
# define NTMASK 07400
# define REWRITE 010000
# define EITHER 040000 /* "either" modifier for needs */


# define MUSTDO 010000   /* force register requirements */
# define NOPREF 020000  /* no preference for register assignment */


	/* register allocation */

extern int rstatus[];
extern int busy[];

struct respref { int cform; int mform; };
extern struct respref respref[];

# define isbreg(r) (rstatus[r]&SBREG)
# define istreg(r) (rstatus[r]&(STBREG|STAREG))
# define istnode(p) (p->in.op==REG && istreg(p->tn.rval))

# define TBUSY 01000
# define REGLOOP(i) for(i=0;i<REGSZ;++i)

# define SETSTO(x,y) (stotree=(x),stocook=(y))
extern int language, strmask;
extern int stocook;
# define DELAYS 20
extern NODE *deltrees[DELAYS];
extern int deli;

extern NODE *stotree;
extern int callflag;

extern int fregs, maxargs;

# ifndef ONEPASS
union ndu {

	struct {
		int op;
		int rall;
		TWORD type;
		int su;
		char *name;
		NODE *left;
		NODE *right;
		}in; /* interior node */
	
	struct {
		int op;
		int rall;
		TWORD type;
		int su;
		char *name;
		CONSZ lval;
		int rval;
		}tn; /* terminal node */
	
	struct {
		int op, rall;
		TWORD type;
		int su;
		int label;  /* for use with branching */
		}bn; /* branch node */

	struct {
		int op, rall;
		TWORD type;
		int su;
		char *name;
		NODE *left;
		NODE *right;
		int stsize;  /* sizes of structure objects */
		int stalign;  /* alignment of structure objects */
		}stn; /* structure node */

	struct {
		/* this structure is used when a floating point constant
		   is being computed */
		int op, rall;
		TWORD type;
		int su;
		double dval;
		}fpn; /* floating point node */

	};
# endif ONEPASS


extern struct optab {
	int op;
	int visit;
	int lshape;
	int ltype;
	int rshape;
	int rtype;
	int needs;
	int rewrite;
	char * cstring;
	}
	table[];

extern NODE resc[];
extern unsigned int offsz;

extern OFFSZ tmpoff;
extern OFFSZ maxoff;
extern OFFSZ baseoff;
extern OFFSZ maxtemp;
extern int maxtreg;
extern int ftnno;
extern int rtyflg;

extern int nrecur;  /* flag to keep track of recursions */


extern NODE
	*talloc(),
	*eread(),
	*tcopy(),
	*getlr();

extern CONSZ rdin();
extern int order(), optim2();
extern int free_node();

extern char *rnames[];

extern int lineno;
extern char filename[];
extern int fldshf, fldsz;
extern int lflag,
	cdebug,
	edebug,
	mdebug,
	odebug,
	rdebug,
	radebug,
	sdebug,
	tdebug,
	udebug,
	xdebug,
	vdebug,
	aadebug,
	mmdebug,
	ssdebug;

# ifndef callchk
# define callchk(x) allchk()
# endif callchk

# define PUTCHAR(c) fputc(c,fout)

# ifdef MULTILEVEL

union mltemplate{
	struct ml_head{
		int tag; /* identifies class of tree */
		int subtag; /* subclass of tree */
		union mltemplate * nexthead; /* linked by mlinit() */
		} mlhead;
	struct ml_node{
		int op; /* either an operator or op description */
		int nshape; /* shape of node */
		/* both op and nshape must match the node.
		 * where the work is to be done entirely by
		 * op, nshape can be SANY, visa versa, op can
		 * be OPANY.
		 */
		int ntype; /* type descriptor from mfile2 */
		} mlnode;
	};
# endif MULTILEVEL

# define PASS2			/* indicate second pass */

extern NODE *deltrees[DELAYS];
extern FILE *finp, *fout;

void where(int);
void werror(char *, ...);
void uerror(char *, ...);
void cerror(char *, ...);
void fwalk(NODE *t, void (*f)(NODE *, int, int *, int *), int down);
void walkf(NODE *, void (*f)(NODE *));
void ncopy(NODE *, NODE *);
void store(NODE *);
void canon(NODE *);
void codgen(NODE *, int);
int tshape(NODE *, int);
int flshape(NODE *);
void rallo(NODE *, int);
void offstar(NODE *, int);
int deltest(NODE *);
void delay(NODE *);
int delay1(NODE *);
void delay2(NODE *);
void markcall(NODE *);
void mkadrs(NODE *);
void constore(NODE *);
void tfree(NODE *);
void tcheck(void);
void allchk(void);
void cbranch(NODE *, int, int);
int getlab(void);
int nextcook(NODE *, int);
int gencall(NODE *, int);
int genscall(NODE *, int);
int match(NODE *, int);
int setstr(NODE *, int);
int setincr(NODE *, int);
int setbin(NODE *, int);
int setasg(NODE *, int);
int setasop(NODE *, int);
void stoarg(NODE *, int);
void stoasg(NODE *, int);
int lastchance(NODE *, int);
int special(NODE *, int);
void reclaim(NODE *, int, int);
void deflab(int);
void rcount(void);
void adrput(NODE *);
void myreader(NODE *);
void lineid(int, char *);
void rdic(void);
void cbgen(int, int, int);
int notoff( TWORD, int, CONSZ, char *);
void eprint( NODE *p, int, int *a, int *b );
void tprint(FILE *, TWORD);
void rbusy(int, TWORD);
void rdic(void);
void allo0(void);
void mkdope(void);
void setrew(void);
void tinit(void);
void setregs(void);
void eobl2(void);
void conput(NODE *);
void zzzcode(NODE *, int);
void expand(NODE *, int, char *);
void hopcode(int, int);
void output(char *, ...);
void adrcon(CONSZ);
void prcook(int);
int allo(NODE *, struct optab *);
int shltype(int, NODE *);
int shumul(NODE *);
int shtemp(NODE *);
void rmove(int, int, TWORD);
int szty(TWORD);
void rfree(int , TWORD);
int ushare(NODE *, int, int);
int usable(NODE *, int, int);
int shareit(NODE *, int, int);
int freereg(NODE *, int);
int freetemp(int);
int callreg(NODE *);
int mainp2(int, char **);
void genargs(NODE *, NODE *);
int argsize(NODE *);
int canaddr(NODE *);
int tlen(NODE *);
void acon(NODE *);

# endif MFILE2_H
