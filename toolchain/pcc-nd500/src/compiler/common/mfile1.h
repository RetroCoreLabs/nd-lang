/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)mfile1.h	3.1	 88/08/24
| Function	: Definitions mainly used in pass1.
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|   struct dnode	: Dimension table structure (pass1).
|   union ndu		: Tree node structure (pass 1 definition).
|   struct symtab	: Symbol table structure.
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 14-JAN 1985	| Steve Marsden	| Remove unused definitions.
|  1.3	| 25-JAN 1985	|  E.M.Padua	| Integrate ACE changes.
|  1.4	| 31-JAN 1985	|  E.M.Padua	| File header added.
|  2.1	| 04-FEB 1985	| Steve Marsden	| Increase symbol table size to 1500
|  2.2	| 06-FEB 1985	| Steve Marsden	| Implement code generator changes.
`---------------------------------------------------------------------------*/
# ifndef MFILE1_H
# define MFILE1_H

#include <stdarg.h>
#include <string.h>

# include "macdefs.h"
# include "manifest.h"

extern char *scnames();
/*	storage classes  */
# define SNULL 0
# define AUTO 1
# define EXTERN 2
# define STATIC 3
# define REGISTER 4
# define EXTDEF 5
# define LABEL 6
# define ULABEL 7
# define MOS 8
# define PARAM 9
# define STNAME 10
# define MOU 11
# define UNAME 12
# define TYPEDEF 13
# define FORTRAN 14
# define ENAME 15
# define MOE 16
# define UFORTRAN 17
# define USTATIC 18
	/* field size is ORed in */
# define FIELD 0100
# define FLDSIZ 077

/*	location counters */
# define PROG 0
# define DATA 1
# define ADATA 2
# define STRNG 3
# define ISTRNG 4
# define STAB 5
# define BSS 6

/* symbol table flags */
# define SMOS 01
# define SHIDDEN 02
# define SHIDES 04
# define SSET 010
# define SREF 020
# define SNONUNIQ 040
# define STAG 0100

# ifndef SETDCON
# define SETDCON(p) 0
# endif SETDCON

# define NCHNAM 32  /* number of significant chars in names */

struct symtab {
	char sname[NCHNAM];
	TWORD stype;  /* type word */
	char sclass;  /* storage class */
	char slevel;  /* scope level */
	char sflags;  /* flags for set, use, hidden, mos, etc. */
	int offset;  /* offset or value */
	short dimoff; /* offset into the dimension table */
	short sizoff; /* offset into the size table */
	short suse;  /* line number of last use of the variable */
	};


# ifdef ONEPASS
/* NOPREF must be defined for use in first pass tree machine */
# define NOPREF 020000  /* no preference for register assignment */
# else ONEPASS

union ndu {
	struct {
		int op;
		TWORD type;
		int cdim, csiz;
		}fn; /* front node */
	struct {
		int op;
		TWORD type;
		int cdim, csiz;
		NODE *left;
		NODE * right;
		}in; /* interior node */
	
	struct {
		/* this structure is the same as above,
		   but is used when a value, rather than
		   address, is kept in +left */
		int op;
		TWORD type;
		int cdim, csiz;
		CONSZ lval;
		int rval;
		}tn; /* terminal node */
	
	struct {
		/* this structure is used when a floating point constant
		   is being computed */
		int op;
		TWORD type;
		int cdim, csiz;
		double dval;
		}fpn; /* floating point node */

	};
# endif ONEPASS

extern struct sw swtab[];
extern struct sw *swp;
extern int swx;

extern int ftnno;
extern int blevel;
extern int instruct, stwart;

extern int lineno, nerrors;
typedef union {
	int intval;
	NODE * nodep;
	} YYSTYPE;
extern YYSTYPE yylval;

extern CONSZ lastcon;
extern double dcon;

extern char ftitle[];
# ifdef DBX
extern char ititle[];
# endif DBX
extern struct symtab stab[];
extern int curftn;
extern int curclass;
extern int curdim;
extern int dimtab[];
struct dnode {
	int index;
	short cextern;
	};
extern struct dnode *dimptr, dimrec[];
extern int paramstk[];
extern int paramno;
extern int autooff, argoff, strucoff;
extern int regvar;
extern int minrvar;
extern int brkflag;
extern char yytext[];

extern int strflg;

extern OFFSZ inoff;

extern int reached;
extern int reachflg;
extern int rnumber[];	/* BJN 831011 */

/*	tunnel to buildtree for name id's */

extern int idname;

extern NODE node[];
extern NODE *lastfree;

extern int cflag, hflag, pflag;

/* various labels */
extern int brklab;
extern int contlab;
extern int flostat;
extern int retlab;
extern int retstat;
extern int asavbc[], *psavbc;

/*	flags used in structures/unions */

# define SEENAME 01
# define INSTRUCT 02
# define INUNION 04
# define FUNNYNAME 010
# define TAGNAME 020

/*	flags used in the (elementary) flow analysis ... */

# define FBRK 02
# define FCONT 04
# define FDEF 010
# define FLOOP 020

/*	flags used for return status */

# define RETVAL 1
# define NRETVAL 2

/*	used to mark a constant with no name field */

# define NONAME 040000

	/* mark an offset which is undefined */

# define NOOFFSET (-10201)

/*	declarations of various functions */

extern NODE
	*buildtree(),
	*bdty(),
	*mkty(),
	*rstruct(),
	*dclstruct(),
	*getstr(),
	*tymerge(),
	*stref(),
	*offcon(),
	*bcon(),
	*bpsize(),
	*convert(),
	*pconvert(),
	*oconvert(),
	*ptmatch(),
	*tymatch(),
	*makety(),
	*block(),
	*doszof(),
	*talloc(),
	*optim(),
	*strargs(),
	*clocal();

OFFSZ	tsize(),
	psize();

TWORD	types();


double atof();

char *exname(), *exdcon();

# define checkst(x)

# ifndef CHARCAST
/* to make character constants into character constants */
/* this is a macro to defend against cross-compilers, etc. */
# define CHARCAST(x) (char)(x)
# endif CHARCAST

# define PASS1

# define BCSZ 100		/* table size to save break, continue labels */
# define SYMTSZ 1500	/* size of the symbol table */ /*-2.1-*/
# define DIMTABSZ 1800	/* size of the dimension/size table */
# define BNEST 30		/* Block Nesting Depth */
# define PARAMSZ 150	/* size of the parameter stack */
# ifndef LINT
extern char tmpname[];
extern char *opst[], *ticcode[];
extern FILE *outfile, *tempfile, *outf;
# endif LINT
extern FILE *finp;

extern int	aadebug,
		adebug,
		bdebug,
		cdebug,
		ddebug,
		edebug,
		gdebug,
		idebug,
		tdebug,
		xdebug;
extern unsigned int offsz;

extern int free_node();
extern int eprint();
extern unsigned caloff();

void beg_file(void);
void ftnend(void);
void asmout(void);
void bccode(void);
int locctr(int);
void plcstab(int);
void prcstab(int);
int bstruct(int, int);
void moedef(int);
void pfstab(char *);
void defid(NODE *, int);
void werror(char *, ...);
void uerror(char *, ...);
void cerror(char *, ...);
int lookup(char *, int);
void ftnarg(int);
void deflab(int);
void branch(int);
void resetbc(int);
void beginit(int);
void nidcl(NODE *);
void endinit(void);
void swend(void);
void adddef(void);
void savebc(void);
void doinit(NODE *);
void ecomp(NODE *);
void ecode(NODE *);
void tfree(NODE *);
void addcase(NODE *);
void ilbrace(void);
void swstart(void);
void irbrace(void);
int falloc(struct symtab *, int, int, NODE *);
int uclass(int);
int notlval(NODE *);
int icons(NODE *);
TWORD ctype(TWORD);
int getlab(void);
int yyparse(void);
int lxres(void);
int isitfloat(char *);
void clearst(int);
void ejobcode(int);
void iccode(int);
void putbyte(int);
void icnumcode(int, int);
void cleardim(void);
void lxtitle(void);
void lxinit(void);
void mkdope(void);
void yyaccpt(void);
void bycode(int, int);
void lxinit(void);
void tinit(void);
void setdim(void);
void dclargs(void);
void psline(void);
void efcode(void);
void tcheck(void);
void cendarg(void);
void gotscal(void);
void aobeg(void);
void aoend(void);
void pstab(char *, int, int);
void ictxtcode(int, char *);
void pstabdot(int, int);
void yyerror(char *);
void genswitch(struct sw *, int);
void tprint(FILE *, TWORD);
void fixtype(NODE *, int);
int fixclass(int, TWORD);
int oalloc(struct symtab *, int *);
void psave(int);
void defalign(int);
void bfcode(int *, int);
void outstruct(int, int);
int talign(unsigned, int);
int fldal(unsigned);
int noinit(void);
int cisreg(TWORD);
void dstash(int);
void commdec(int);
void lxstr(int);
void vfdzero(int);
void zecode(int);
void defnam(struct symtab *);
void clearst(int);
void instk(int, TWORD, int, int, OFFSZ);
int hide(struct symtab *);
void unhide(struct symtab *);
void outstab(struct symtab *);
void fixarg(struct symtab *);
void fldty(struct symtab *);
void aocode(struct symtab *);
void movestab(struct symtab *, struct symtab *);
void doinit(NODE *);
void incode(NODE *, int);
void cinit(NODE *, int);
void tyreduce(NODE *);
void fincode(double, int);
void fwalk(NODE *t, void (*f)(NODE *, int, int *, int *), int down);
int conval(NODE *, int, NODE *);
int opact(NODE *);
void chkpun(NODE *);
int moditype(TWORD);
void walkf(NODE *, void (*f)(NODE *));
int chkstr(int, int, TWORD );
void econvert(NODE *);
int andable(NODE *);
int nncon(NODE *);
void defexp(char *);
void undefimp(char *);
void putimplist(void);
void entermodule(void);
void exitmodule(void);
void maketemp(char *, char *);
int mainp1(int, char **);
void where(int);
void inittypes(void);
void gentype(struct symtab *);
void iclnumcode(int, long);
void prtree(NODE *);
void aceprtree(NODE *, int);

# endif MFILE1_H
