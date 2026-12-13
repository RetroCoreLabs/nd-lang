/*============================== DESCRIPTION =================================
| SCCS ID	: @(#) 	3	87/01/23
| Function	: Main line program for the NDIX c compiler.
| Notes		: Only relevent global data is documented.
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|   char *tmp0	:
|   char *tmp1	: Output of pass1 file, input to pass2.
|   char *tmp2	:
|   char *tmp3	: Output of pass2 file, input to assembler.
|   char *tmp4	: Pre-processor output file, and pass1 input file.
|   char *tmp5	: Output of pass2 file, and input of optimiser, if optimiser
|		  used.
|   char *outfile: Executable output file.
|   char *xfile	: 
|   char ts[]	:
|   char *tsa	:
|   char *tsp	:
|   char **av	: Argument list passed to each pass.
|   char **clist: Source file names ???
|   char *llist[]: Library file names.
|   int convflag: Conversion flag.
|   Mflag, Fflag, flbsd, kflag, iflag, nflag, gflag, pflag, sflag, cflag, 
|   eflag, exflag, oflag, proflaf, lflag, qflag, vlag, cross: Option flags
|   int wflag	: Suppress warning flag.
|   int Lflag	: Save defined labels beginning with an 'L'(as5 option).
|   int Sflag	: Link editor option to strip output, remove symbol table.
|   int tflag	: Link Editor trace flag.
|   int MMflag  : Link Editor flag to create a primitive load map.
|   int rflag	: Link Editor flag, generate relocation bits.
|   int Xflag	: Link Editor, save local symbols except those starting 'L'.
|   int dflag	: debugging flag to produce intermediate code, and assembler.
|   int icflag	: Compile into intermediate code only in file suffixed .i
|   int entflag : entry point flag
|   char *chpass: Change pass file name.
|   char *npassname: 
|   char pass0[]	: Pass1 name.
|   char pass1[]	: Pass2 name.
|   char pass2[]	: Optimiser name.
|   char passp[]	: Pre-processor name.
|   char *pref	: Runtime startup crt0.
|   char *mpref : mcrt0.
|   char *gpref : gcrt0.o
|   char *vpref	: Runtime startup crt0 for SysV compatibility.
|   char *vmpref : mcrt0 for sysV.
|   char *vgpref : gcrt0 for sysV.
|   char a68[]	: Assembler file name.
|   char ld68[] : Link Editor file name.
|   char *prog	: Program name, ie cc.c.
|   char **list[]: Special argument list for each pass, given by -W option.
|   int nlist[] : Number of arguments for each pass.
|   char *DIUCerrors	: Defines, Includes, Undefines, C error flag.
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 19-Feb 1985	| Eric Padua	| Made compatible with portable c 
|	|		|		| compiler. Options adjusted.
|  1.8	| 28-MAR 1985	| Steve Marsden	| Add version reporting.
|  1.9	| 13-SEP 1985	| Steve Marsden	| Make sure that any files opened
|					| are closed on fork.
|  1.11	| 25-OCT 1985	| Steve Marsden	| Removed redundant conditional code.
|  1.15	| 30-OCT 1985	| Steve Marsden	| Support -V flag in all passes.
|  3.2	| 15-APR 1986	| Steve Marsden	| Correct support for profiling.
`---------------------------------------------------------------------------*/
# include <stdio.h>
# include <string.h>
# include <stdarg.h>
# include <stdlib.h>
# include <ctype.h>
# include <signal.h>
# include <sys/types.h>		/* stevem 13 Sept 1985 */
# include <sys/file.h>		/* stevem 13 Sept 1985 */
#include <unistd.h>
#include <sys/wait.h>	/* wait(); clang 16 refuses an undeclared function */
#include <limits.h>	/* PATH_MAX */
#ifdef __APPLE__
/*
 * _NSGetExecutablePath, declared here as in <mach-o/dyld.h>: that header pulls in
 * <mach/machine.h>, whose names clash with this compiler's own headers (macOS CI 2026-12-13:
 * "unknown type name 'integer_t'").
 */
#include <stdint.h>
extern int _NSGetExecutablePath(char *buf, uint32_t *bufsize);
#endif
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

# define logVersion(s1,s2,s3) fprintf( stderr, "%-10s%-20s%s\n", s1, s2, s3)

# define MAXINC 100
# define MAXFIL 1000
# define MAXLIB 1000
# define MAXOPT 1000
char	*tmp0;
char	*tmp1;
char	*tmp2;
char	*tmp3;
char	*tmp4;
char	*tmp5;
char	*outfile;
char	*xfile;
# define ALTPASS PATH_MAX	/* max length of a pass's full path name (was 60: too short for
				 * an install folder; the passes are now found at run time) */
# define CHSPACE 1000
char	ts[CHSPACE+50];
char	*tsa = ts;
char	*tsp = ts;
char	**av;
char	**clist;
char	*llist[MAXLIB];
int	convflag;
int	Mflag;
int	Fflag;
int	flbsd;
int	kflag;
int	mflag = 1;
int	iflag;
int	nflag;
int	gflag;
int	pflag;
int	sflag;
int	cflag;
int	eflag;
int	exflag;
int	oflag;
int	proflag;
int	lflag;
int	qflag;
int	vflag;
int 	wflag;	/* Suppress warnings flag */
int	Lflag;  /* Save defined labels beginning with an 'L'(as(1) option).*/
int	Sflag;	/* Link editor strip flag */
int	tflag;	/* Link editor trace flag */
int 	MMflag;	/* Link Editor flag to create a primitive load map.*/
int 	rflag;	/* Link Editor flag, generate relocation bits.	*/
int 	Xflag;	/* Link Editor, save local symbols except those starting 'L'.*/
int 	dflag; 	/* Debugging flag to produce intermediate code ans assembler */
int 	entflag;/* Specify an entry point other than 'start' 	*/
int	icflag;	/* Compile into intermediate code only in file suffixed .i */
int	Vflag;	/* Select system V compatibility includes, libraries */
int	cross;
char	obj_ext;
char	*chpass ;
char	*npassname ;
char *DIUCerrors = "Too many DIUC options";

/* define the system V compatibility include file directory */
#define SYSVINCLUDES	"-I/usr/5include"

/*
 * Define default names for programs :
 */
# ifndef PASS1NAME
# define PASS1NAME	"/lib/pcc1"
# endif PASS1NAME

# ifndef PASS2NAME
# define PASS2NAME	"/lib/pcc2"
# endif PASS2NAME

# ifndef CPPNAME
# define CPPNAME	"/lib/cpp"
# endif CPPNAME

# ifndef ASMNAME
# define ASMNAME	"/bin/as"
# endif ASMNAME

# ifndef LDNAME
# define LDNAME		"/bin/ld"
# endif LDNAME

# ifndef STARTNAME
# define STARTNAME	"/lib/crt0.o"
# endif STARTNAME

# ifndef MSTARTNAME
# define MSTARTNAME	"/lib/mcrt0.o"
# endif MSTARTNAME

# ifndef GSTARTNAME
# define GSTARTNAME	"/lib/gcrt0.o"
# endif GSTARTNAME

# ifndef VSTARTNAME
# define VSTARTNAME	"/usr/lib/vcrt0.o"
# endif VSTARTNAME

# ifndef VMSTARTNAME
# define VMSTARTNAME	"/usr/lib/vmcrt0.o"
# endif VMSTARTNAME

# ifndef VGSTARTNAME
# define VGSTARTNAME	"/usr/lib/vgcrt0.o"
# endif VGSTARTNAME
/*
 * 	Define the path names for NDIX
 */
# ifdef ND500
# define DONE
/*
 * The names for the various passes are provided by the makefile.
 * - stevem
 */
char	pass0[ALTPASS] = PASS1NAME ;
char	pass1[ALTPASS] = PASS2NAME ;
# ifdef PASS2OPT
char	pass2[ALTPASS] = PASS2OPT ;
# endif
char	passp[ALTPASS] = CPPNAME ;
char	*pref = STARTNAME ;
char	*mpref = MSTARTNAME ;
char	*gpref = GSTARTNAME ;
char	*vpref = VSTARTNAME ;
char	*vmpref = VMSTARTNAME ;
char	*vgpref = VGSTARTNAME ;
char	a68[ALTPASS] = ASMNAME ;
char	ld68[ALTPASS] = LDNAME ;
char	*size68 = "";
char	*xmacs = "";
# endif ND500

# ifndef DONE
char	pass0[ALTPASS] = "/lib/pcc1";
char	pass1[ALTPASS] = "/lib/pcc2";
char	pass2[ALTPASS] = "/lib/o68";
char	passp[ALTPASS] = "/lib/cpp";
char	*pref = "/lib/crt0.o";
char	*mpref = "/lib/mcrt0.o";
char	*gpref = "/lib/gcrt0.o";
char	*vpref = "/usr/lib/vcrt0.o";
char	*vmpref = "/usr/lib/vmcrt0.o";
char	*vgpref = "/usr/lib/vgcrt0.o";
char	a68[ALTPASS] = "/bin/as";
char	ld68[ALTPASS] = "/bin/ld";
char	*size68 = "/bin/size";
char	*xmacs = "/bin/xmacs";
# endif DONE

/*	Pass id numbers	*/
# define Xc0	0	/* Pass1 */
# define Xc1	1	/* Pass2 - code generator */
# define Xc2	2	/* Optimiser */
# define Xcp	3	/* Pre-processor */
# define Xas	4	/* Assembler pass */
# define Xld	5	/* Link editor pass */
# define NPASS	6	/* No pass */
char	**list[NPASS];
int	nlist[NPASS];
# define SCPTR sizeof(char *)

char	*prog;
char	*copy();
char	*stralloc();
char	*setsuf();
char	*setlsuf();
void error(char *s, ...);
int getsuf(char as[]);
int getXpass(int c, char *opt );
int nodup(char **l, char *os);
int callsys(char f[], char *v[], char *e[], int std);
void cunlink(char *);
void dexit(void);


/*
 * Find the folder this driver's own program file is in, as an absolute path without a
 * trailing '/'. Linux reads /proc/self/exe, macOS asks _NSGetExecutablePath; elsewhere, or
 * when those fail, argv[0] is used: a name with a '/' as it is, a bare name looked up in
 * PATH the way the shell found it. Returns 1 and fills out[] when found, else 0.
 */
static int self_dir(const char *argv0, char *out, size_t outsz)
{
	char buf[PATH_MAX];
	char real[PATH_MAX];
	char *slash;
	int ok = 0;

#if defined(__linux__)
	{
		ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
		if (n > 0) {
			buf[n] = '\0';
			ok = 1;
		}
	}
#elif defined(__APPLE__)
	{
		uint32_t sz = sizeof buf;
		if (_NSGetExecutablePath(buf, &sz) == 0)
			ok = 1;
	}
#endif
	if (!ok && argv0 != NULL && argv0[0] != '\0') {
		if (strchr(argv0, '/') != NULL) {
			if (strlen(argv0) < sizeof buf) {
				strcpy(buf, argv0);
				ok = 1;
			}
		} else {
			const char *path = getenv("PATH");
			while (!ok && path != NULL && *path != '\0') {
				const char *end = strchr(path, ':');
				size_t len = end ? (size_t)(end - path) : strlen(path);
				buf[0] = '\0';
				if (len == 0) {
					/* an empty PATH entry means the current folder */
					if (strlen(argv0) + 3 < sizeof buf)
						sprintf(buf, "./%s", argv0);
				} else if (len + strlen(argv0) + 2 < sizeof buf) {
					memcpy(buf, path, len);
					buf[len] = '/';
					strcpy(buf + len + 1, argv0);
				}
				if (buf[0] != '\0' && access(buf, X_OK) == 0)
					ok = 1;
				path = end ? end + 1 : NULL;
			}
		}
	}
	if (!ok || realpath(buf, real) == NULL)
		return 0;
	slash = strrchr(real, '/');
	if (slash == NULL)
		return 0;
	if (slash == real)
		slash[1] = '\0';	/* the program is in the root folder */
	else
		*slash = '\0';
	if (strlen(real) >= outsz)
		return 0;
	strcpy(out, real);
	return 1;
}

/*
 * make install of pcc-nd500 puts nd500-cc beside its passes (nd500-cc1, nd500-cc2,
 * nd500-cpp, nd500-as, nd500-ld) in one bin folder. Each pass is pointed at the copy in the
 * driver's own folder when it is there, so a moved or unpacked install finds its passes.
 * The names built in by the Makefile (PASS1NAME and the others: the build's own bin/ folder)
 * stay only as the last fall-back, because they are right for nothing but a driver run from
 * that build folder. -B and -t, read after this, still override.
 */
static void relocate_pass(char *pass, const char *dir)
{
	char cand[PATH_MAX];
	const char *base = strrchr(pass, '/');

	base = base ? base + 1 : pass;
	if (strlen(dir) + strlen(base) + 2 > sizeof cand)
		return;
	sprintf(cand, "%s/%s", dir, base);
	if (access(cand, X_OK) == 0)
		strcpy(pass, cand);
}

static void find_passes_beside_self(const char *argv0)
{
	char dir[PATH_MAX];

	if (!self_dir(argv0, dir, sizeof dir))
		return;
	relocate_pass(pass0, dir);
	relocate_pass(pass1, dir);
# ifdef PASS2OPT
	relocate_pass(pass2, dir);
# endif
	relocate_pass(passp, dir);
	relocate_pass(a68, dir);
	relocate_pass(ld68, dir);
}

main(argc, argv, envp)	/* stevem 12 Sept 1985 */
char *argv[], *envp[]; 	/* stevem 12 Sept 1985 */
{
	extern char *version[] ;
	char *t;
	char *savetsp;
	char *assource;
	char **pv, *ptemp[MAXOPT], **pvt;
	int nargs;
	int nc, nl, i, j, c, f20, nxo, na;
	int idexit();
	int tmpFD ;	/* stevem 13 Sept 1985 */
	char ic;

# ifdef REPORT
	logVersion( version[0], version[1], version[2] );
# endif REPORT

	prog = argv[0];
	find_passes_beside_self(argv[0]);
	j = SCPTR * argc;
	for( i = NPASS; i-- > 0; ) {
		nlist[i] = 0;
		list[i] = (char **)stralloc(j);
	}

	clist = (char **)stralloc( j );
	av = (char **)stralloc( j + 5*SCPTR );
	nargs = argc + 1;
	cross = (strcmp( setsuf( argv[0], 0 ), "c68" ) == 0);
	obj_ext = cross ? 'b' : 'o';
	i = nc = nl = f20 = nxo = 0;
	setbuf(stdout, (char *)NULL);
	pv = ptemp;
	while(++i < argc) {
		if(*argv[i] == '-') switch (argv[i][1]) {
		default:
			goto passa;
/*		case 'a':	FREE flag */
/*		case 'b':	FREE flag */
		case 'c':	/* cc flag, do not load */
			cflag++;
			break;
		case 'd':	/* Debugging, create intermediate files -EP */
			dflag++;
			if (argv[i][2] == '1'){ /* Terminate after pass1 */
				sflag++;
				cflag++;
				icflag++;
			}
			break;
		case 'e':	/* ld flag, next argument is entry point -EP */
			t = argv[i];
			list[ Xld ][ nlist[ Xld ]++ ] = t;
			entflag++;
			if (++i < argc-1){
				t = argv[i];
				list[ Xld ][ nlist[ Xld ]++ ] = t;
			}
			else{
				error("Illegal -e construct",NULL);
				exit(1);
			}
			break;
/*		case 'f':	FREE flag */
		case 'g':	/* pcc1, produce COFF definitions */
			gflag++;
			break;
/*		case 'h':	FREE flag */
		case 'i':	/* ld flag, sep. text and data, data at 0 */
			iflag++;
			break;
/*		case 'j':	FREE flag */
/* 	-k flag not implemented for portable code generator -EP	*/
/*		case 'k':	/* pcc2, no stack check instructions */
/*				/* NOTE: becomes -U for pcc2 */
/*			kflag++;	*/
/*			break;		*/
		case 'l':	/*	ld flag, lib. use -EP */
			t = argv[i];
			llist[nl++] = t;
			break;
		case 'm':	/* pcc1 : produce .comm iso .long */
			mflag ^= 1;	/* toggle */
			break;
		case 'n':	/* ld flag, separate text and data */
			nflag++;
			break;
		case 'o':	/* ld flag, next arg is output file iso a.out */
			if (++i < argc) {
				outfile = argv[i];
				if ((c=getsuf(outfile))=='c'||c==obj_ext) {
					error("Would overwrite %s", outfile);
					exit(8);
				}
			}
			break;
		case 'p':	/* cc, pcc1 : produce profiling */
			if (argv[i][2] == 'g'){
				mpref = gpref;	/* EP */
				vmpref = vgpref;
			}
			proflag++;
			break;
/*		case 'q':	FREE flag */
		case 'r':	/*	ld flag, relocation bits preserve -EP */
			rflag++;
			break;
		case 's':	/*	ld flag, strip -EP */
			Sflag++;
			break;
# ifndef ND500	/* Don't want other passes -EP	*/
		case 't':	/* cc flag, use other passes */
			if (chpass)
				error("-t overwrites earlier option", (char *)NULL);
			chpass = argv[i]+2;
			if (chpass[0]==0)
				chpass = "012apl";
			break;
# else ND500
		case 't':
			tflag++;
			break;
# endif ND500
		case 'u':	/* ld flag, undefine symbol -EP */
			t = argv[i];
			list[ Xld ][ nlist[ Xld ]++ ] = t;
			if (++i < argc-1){
				t = argv[i];
				list[ Xld ][ nlist[ Xld ]++ ] = t;
			}
			else{
				error("Illegal -u construct",NULL);
				exit(1);
			}
			break;
		case 'v':	/* System V compatibility mode */
			Vflag++;
			break;
		case 'w':	/* Suppress warnings - EP */
			wflag++;
			break;
		case 'x':	/* ld flag, remove local symbols -EP */
			break;	/* Default option so do nothing -EP */
		case 'y':	/* Indicate where next arg appears -EP */
			t = argv[i];
			list[ Xld ][ nlist[ Xld ]++ ] = t;
			break;
/*		case 'z':	FREE flag */
/*		case 'A':	FREE flag */
		case 'B':	/* cc flag, default directory for passes */
			if (npassname)
				error("-B overwrites earlier option", (char *)NULL);
			npassname = argv[i]+2;
			if (npassname[0]==0)
				npassname = "/usr/c/o";
			if( strlen( npassname ) > (ALTPASS-6) )
				error("-B argument string too long (max=%d)",
						(char *)(ALTPASS-6) );
			break;
		case 'C':	/* cpp flag, preserve comment */
			*pv++ = argv[i];
			if (pv >= ptemp+MAXOPT) {
				error(DIUCerrors, (char *)NULL);
				--pv;
			}
			break;
		case 'D':	/* cpp flag, Define name */
			*pv++ = argv[i];
			if (pv >= ptemp+MAXOPT) {
				error(DIUCerrors, (char *)NULL);
				--pv;
			}
			break;
		case 'E':	/* cc, cpp: run only cpp, output to stdout */
			exflag++;
			pflag++;
			*pv++ = argv[i];
			cflag++;
			break;
		case 'F':	/* cpp flag, do not use default include dirs */
			Fflag++;
			break;
/*		case 'G':	FREE flag */
/*		case 'H':	FREE flag */
		case 'I':	/* cpp flag, Include */
			*pv++ = argv[i];
			if (pv >= ptemp+MAXOPT) {
				error(DIUCerrors, (char *)NULL);
				--pv;
			}
			break;
/*		case 'J':	FREE flag */
/*		case 'K':	FREE flag */
		case 'L':	/* as, Save defined labels starting with 'L' */
			Lflag++;
			break;
/*		case 'M':	/* cc flag, run xmacs after load */
/*			Mflag++;	not implemented -EP 	*/
/*			break;		not implemented -EP 	*/
		case 'M':	/* Link Editor, produce load map -EP */
			MMflag++;
			break;
/*		case 'N':	ld flag, next arg is clicksize */
		case 'O':	/* cc flag, use ass. code optimiser */
/*			oflag++;	optimiser not implemented -EP	*/
			break;
		case 'P':	/* cc, cpp: run only cpp */
			pflag++;
			*pv++ = argv[i];
			cflag++;
			break;
/* 		case 'Q':	/* cc flag, run size after ld */
/* 			qflag++;	not implemented - EP */
/* 			break;		not implemented - EP */
/*		case 'R':	ld flag, start data at 'next arg' */
		case 'S':	/* cc flag, save assembly file, no load */
			sflag++;
			cflag++;
			break;
/*		case 'T':	 pcc1, pcc2 : perform extra type checking */
				/* NOTE: becomes -c (-cc) for pcc1 and pcc2 */
/*			convflag++;
			break;	*/
		case 'U':	/* cpp flag, Undefine name */
			*pv++ = argv[i];
			if (pv >= ptemp+MAXOPT) {
				error(DIUCerrors, (char *)NULL);
				--pv;
			}
			break;
		case 'V':	/* cc flag, verbose mode */
			logVersion( version[0], version[1], version[2] );
			vflag++;
			break;
		case 'W':	/* Give special flags */
			t = argv[i];
			if( (strlen( t ) < 5) || (t[3] != ',') ) {
				error( "invalid option %s", t );
				continue;
			}
			if( (j = getXpass( (ic = t[2]) , "-W")) == -1)
				continue;
			t = &t[3];
			while( *t == ',' ) {
				*t++ = '\0';
				if( nlist[j] > nargs ) {
					error("Too many arguments for pass -W%c",
						ic );
					continue;
				}
				list[j][nlist[j]++] = t;
				while( (*t != ',') && *t )
					t++;
			}
			break;
		case 'X':	/* ld flag,save local symbols,except .Lzzz-EP */
			Xflag++;
			break;
/*		case 'Y':	FREE flag */
/*		case 'Z':	FREE flag */
/*		case '0':	FREE flag */
/*		case '1':	FREE flag */
/*		case '2':	FREE flag */
/*		case '3':	FREE flag */
		case '4':	/* cpp, pcc1 : use longer names */
				/* NOTE: becomes -M for cpp and pcc1 */
			if( strcmp( argv[i], "-4.2" ) )
				goto passa;
			flbsd++;
			break;
/*		case '5':	FREE flag */
/*		case '6':	FREE flag */
/*		case '7':	FREE flag */
/*		case '8':	FREE flag */
/*		case '9':	FREE flag */
		} 
		else {
passa:
			t = argv[i];
			if((c=getsuf(t))=='c' || (c == (cross ? 'A' : 's'))
					|| exflag) {
				clist[nc++] = t;
				if (nc>=MAXFIL) {
					error("Too many source files", (char *)NULL);
					exit(1);
				}
				t = setsuf(t, obj_ext);
			}
			if (nodup(llist, t)) {
				llist[nl++] = t;
				if (nl >= MAXLIB) {
					error("Too many object/library files", (char *)NULL);
					exit(1);
				}
				if (getsuf(t)==obj_ext)
					nxo++;
			}
		}
	}
	if (npassname && chpass ==0)
		chpass = "012apl";
	if (chpass && npassname==0)
		npassname = "/usr/c/o";
	if (chpass)
		for (t=chpass; *t; t++) {
			switch (*t) {
			case '0':
				strcpy (pass0, npassname);
				strcat (pass0, "cc1");
				continue;
			case '1':
				strcpy (pass1, npassname);
				strcat (pass1, "cc2");
				continue;
			case '2':
# ifdef PASS2OPT
				strcpy (pass2, npassname);
				strcat (pass2, "o68");
# endif PASS2OPT
				continue;
			case 'p':
				strcpy (passp, npassname);
				strcat (passp, "cpp");
				continue;
			case 'a':
				strcpy (a68, npassname);
				strcat (a68, (cross ? "a68" : "as"));
				continue;
			case 'l':
				strcpy (ld68, npassname);
				strcat (ld68, (cross ? "ld68" : "ld"));
				continue;
			}
		}
		if (proflag){
			pref = mpref;
			vpref = vmpref;
		}
	if( !cross && !outfile ) outfile = "a.out";
	if(nc==0)
		goto nocom;
	if (signal(SIGINT, SIG_IGN) != SIG_IGN)
		signal(SIGINT, idexit);
	if (signal(SIGTERM, SIG_IGN) != SIG_IGN)
		signal(SIGTERM, idexit);
	if (pflag==0) {
		tmp0 = copy("/tmp/c680a");
		while (access(tmp0, 0)==0)
			tmp0[9]++;
		/* now use open instead of creat - stevem 12 Sept 1985 */
		while((tmpFD = open(tmp0, O_CREAT|O_EXCL, 0400))<0) {
			if (tmp0[9]=='z') {
				error("cc: cannot create temp", NULL);
				exit(1);
			}
			tmp0[9]++;
		}
		fcntl(tmpFD, F_SETFD, 1);	/* stevem 12 Sept 1985 */
		(tmp1 = copy(tmp0))[8] = '1';
		(tmp2 = copy(tmp0))[8] = '2';
		(tmp3 = copy(tmp0))[8] = '3';
		if (oflag)
			(tmp5 = copy(tmp0))[8] = '5';
		(tmp4 = copy(tmp0))[8] = '4';
	}
	pvt = pv;
	for (i=0; i<nc; i++) {
		if (nc>1)
			printf("%s:\n", clist[i]);
		/* Look for assembler file */
		if (getsuf(clist[i])==(cross ? 'A' : 's')) {
			assource = clist[i];
			goto assemble;
		} 
		else
			assource = tmp3;
		if (dflag){	/* Debug,produce intermediate code files EP */
			tmp1 = setsuf(clist[i],'i');
		}
		else
		if (pflag)
			tmp4 = setsuf(clist[i], 'i');
/*
 *	Pre-processor Pass		-EP
 */
		savetsp = tsp;
		j = 0;
		av[j++] = "cpp";
		if( cross ) {
			av[j++] = "-Dnd500";
# ifdef pdp11
			av[j++] = "-Updp11";
# endif pdp11
# ifdef vax
			av[j++] = "-Uvax";
# endif vax
		}
		if( Fflag )
			av[j++] = "-F";
		if( flbsd )
			av[j++] = "-M";
		if( vflag )	/* Verbose */
			av[j++] = "-V";
		av[j++] = clist[i];
		av[j++] = exflag ? "-" : tmp4;
		for( na = 0; na < nlist[ Xcp ]; na++ )
			av[ j++ ] = list[ Xcp ][ na ];
		for(pv=ptemp; pv <pvt; pv++)
			av[j++] = *pv;
		if (Vflag){	/* System V compatibility mode */
			av[j++] = "-DSYSV";
			av[j++] = SYSVINCLUDES;
		}
		av[j++]=0;
		/* use environment - stevem 12th Sept 1985 */
		if (callsys(passp, av, envp, 0)) {
			cflag++;
			eflag++;
			continue;
		}
/*
 *	Pass1 Pass		-EP
 */
		tsp = savetsp;
		j = 0;
		av[j++]= "cc1";
		if (pflag) {
			cflag++;
			continue;
		}
		if (proflag)
			av[j++] = "-XP";	/*SM*/
		if( gflag ) 
			av[ j++ ] = "-Xg";	/*SM*/
/*SM
		if( mflag ) 
			av[ j++ ] = "-m";
		if( flbsd )
			av[ j++ ] = "-M";
SM*/
		if (convflag) {
				/* additional type conversion checks */
			if (convflag>1)
				av[j++] = "-cc";
			else
				av[j++] = "-c";
		}
		if (wflag) {	/* suppress warnings - EP */
			av[j++] = "-w";
		}
		if( vflag )	/* Verbose */
			av[j++] = "-XV";	/*SM*/
		for( na = 0; na < nlist[ Xc0 ]; na++ )
			av[ j++ ] = list[ Xc0 ][ na ];
		av[j++] = tmp4; /* input pass1 */
		av[j++] = "-o";
		av[j++] = tmp1; /* output pass1 */
		av[j]=0;
		/* use environment - stevem 12th Sept 1985 */
		if (callsys(pass0, av, envp, 0)) {
			cflag++;
			eflag++;
			continue;
		}
		cunlink(tmp4);
		if (icflag)	/* Compile into intermediate code only */
			continue;
/*
 *	Code Generator Pass		-EP
 */
		j = 0; av[j++] = "cc2";
		if (sflag || dflag)	/* let debugflag preserve .s file -EP */
			assource = tmp3 =
				(cross ? setlsuf( clist[i], "a68") :
					setsuf( clist[i], 's' ) );
/*		if (lflag) {	No longer valid	-EP	*/
/*			av[j++] = "-l";	No longer valid	-EP	*/
/*		}						*/
		if (wflag) {	/* suppress warnings - EP */
			av[j++] = "-w";
		}
/*		if (!kflag)		Not valid for pcg	*/
/*			av[j++] = "-U";	Not valid for pcg	*/
		if( convflag ) {
			if( convflag>1 ) av[j++] = "-cc";
			else
				av[j++] = "-c";
		}
		if( vflag )	/* Verbose - EP */
			av[j++] = "-V";
		for( na = 0; na < nlist[ Xc1 ]; na++ )
			av[ j++ ] = list[ Xc1 ][ na ];
		av[j++] = tmp1; /* input pass2 */
		av[j++] = "-o";
		if (oflag)
			av[j++] = tmp5;
		else
			av[j++] = tmp3; /* output pass2 */
		av[j]=0;
		/* use environment - stevem 12th Sept 1985 */
		if(callsys(pass1, av, envp, 0)) {
			cflag++;
			eflag++;
			continue;
		}
		if (!dflag)	/* Want to save intermediate code file -EP */
			cunlink(tmp1);
/*
 *	Optimiser pass		-EP
 */
# ifdef PASS2OPT
		if (oflag) {
			j = 0; av[j++] = "o68";
			if (vflag) {
				av[j++] = "-n";
			}
			for( na = 0; na < nlist[ Xc2 ]; na++ )
				av[ j++ ] = list[ Xc2 ][ na ];
			av[j++] = tmp5;
			av[j++] = tmp3;
			av[j]=0;
			/* use environment - stevem 12th Sept 1985 */
			if (callsys(pass2, av, envp, 0)) {
				unlink(tmp3);
				tmp3 = assource = tmp5;
			}
			else
				unlink(tmp5);
		}
# endif PASS2OPT
		if (sflag)
			continue;
/*
 * 	Assembler Pass		-EP
 */
assemble:
		j = 0;
		av[j++] = (cross ? "a68" : "as" );
		av[j++] = assource;
		if (wflag) {	/* suppress warnings - EP */
			av[j++] = "-W";
		}
		if (Lflag) {	/* Save defined labels starting with 'L' */
			av[j++] = "-L";
		}
		if( vflag )	/* Verbose -EP */
			av[j++] = "-V";
		for( na = 0; na < nlist[ Xas ]; na++ )
			av[ j++ ] = list[ Xas ][ na ];
		av[j++] = "-o";
		av[j++] = setsuf( clist[i], obj_ext );
		av[j++]=0;
		if (!dflag)
			cunlink(tmp1);
		cunlink(tmp2);
		cunlink(tmp4);
		/* use environment - stevem 12th Sept 1985 */
		if (callsys(a68, av, envp, 0)) {
			cflag++;
			eflag++;
			continue;
		}
	}
/*
 *	Link Editor Pass		-EP
 * 	If No compilation, assume you only want loading
 */
nocom:
	if (cflag==0 && nl!=0) {
		i = 0; j=0;
		av[j++] = (cross ? "ld68" : "ld" );
		if (!Xflag)	/* do not save local symbols -EP */
			av[j++] = "-x";	/* discard local symbols */
		if( iflag )
			av[j++] = "-i";	/* output a 411 file */
		if( nflag )
			av[j++] = "-n";	/* output a 410 file */
		if (Sflag)	/* -s , strip output, remove symbol table -EP */
			av[j++] = "-s";
		if (tflag)	/* Link Editor trace	-EP	*/
			av[j++] = "-t";
		if (MMflag)	/* Produce a primitive load map -EP	*/
			av[j++] = "-M";
		if (rflag)	/* Generate relocation bits	-EP	*/
			av[j++] = "-r";
		if (Xflag)	/* Save local sybols except Lxxx -EP	*/
			av[j++] = "-X";
		if (vflag)	/* Verbose	-EP	*/
			av[j++] = "-V";
		av[j++] = (Vflag ? vpref : pref);	/* SYS V? */
		if (!entflag) { /*Entry point specified clobber '-e start'-EP */
			av[j++] = "-e"; 
			av[j++] = "start"; /* mark label start as entrypoint */
		}

		/* Load Special ld flags */
		for( na = 0; na < nlist[ Xld ]; na++ )
			av[ j++ ] = list[ Xld ][ na ];
/*
		if (noflflag) {
			av[j++] = "-lfpsim";
		}
*/

		if (outfile) {
			av[j++] = "-o";
			av[j++] = outfile;
		}
		while(i<nl)
			av[j++] = llist[i++];
/*
		if(f20)
			av[j++] = "-l2";
		else
*/
		if( Fflag == 0 ){
			if (Vflag){
				av[j++] = proflag ? "-lc_pV" : "-lcV" ;
			} else {
				av[j++] = proflag ? "-lc_p" : "-lc" ;	/*SM*/
			}
		}
		av[j++] = 0;
		/* use environment - stevem 12th Sept 1985 */
		eflag |= callsys(ld68, av, envp, 0);
		if (nc==1 && nxo==1 && eflag==0)
			cunlink(setsuf(clist[0], obj_ext));
		if (qflag) {
			av[0]= (cross ? "size68" : "size" );
			if (outfile)
				av[1] = outfile;
			else
				av[1] = "b.out";
			av[2] = 0;
			/* use environment - stevem 12th Sept 1985 */
			eflag |= callsys(size68, av, envp, 0);
		}
		if (Mflag) {
			av[0]="xmacs";
			if (outfile) {
				av[1] = outfile;
				xfile = copy( outfile );
				setsuf( xfile, 'x' );
				av[2] = xfile;
			} else {
				av[1] = "b.out";
				av[2] = "b.x";
			}
			av[3] = 0;
			/* use environment - stevem 12th Sept 1985 */
			eflag |= callsys(xmacs, av, envp, 0);
		}
	}
	dexit();
}

idexit()
{
	signal(SIGINT, SIG_IGN);
	signal(SIGTERM, SIG_IGN);
	eflag = 100;
	dexit();
}

void
dexit()
{
	if (!pflag) {
		if (!dflag)	/* Want to keep intermediate code file -EP */
			cunlink(tmp1);
		cunlink(tmp2);
		if (!sflag && !dflag)	/* Preserve .s files -EP */
			cunlink(tmp3);
		cunlink(tmp4);
		cunlink(tmp5);
		cunlink(tmp0);
	}
	exit(eflag);
}

void
error(char *s, ...)
{
	va_list ap;

	va_start(ap, s);
	vfprintf(exflag?stderr:stdout, s, ap);
	putc('\n', exflag? stderr : stdout);
	cflag++;
	eflag++;
}

int
getsuf(as)
char as[];
{
	register int c;
	register char *s;
	register int t;

	s = as;
	c = 0;
	while(t = *s++)
		if (t=='/')
			c = 0;
		else
			c++;
	s -= 3;
	if (c>2 && *s++=='.')
		return(*s);
/* special for .a68 files */
s -= 3;
if (c>4 && cross && *s++=='.' && *s++=='a' && *s++=='6' && *s++=='8')
	return( 'A' );
	return(0);
}

char *
setsuf(as, ch)
char *as;
{
	register char *s, *s1, *s2;

	s2 = 0;
	s = s1 = copy(as);
	while(*s) {
		if (*s == '/')
			s1 = s+1;
		if (*s++ == '.')
			s2 = s;
		}
	if( s2 ) {
		*s2++ = ch; *s2 = 0;
	}
	return(s1);
}

char *
setlsuf(as, ch)
char *as, *ch;
{
	register char *s, *s1;

	s = s1 = copy(as);
	while(*s)
		if (*s++ == '/')
			s1 = s;
	s--;
	while(*ch)
		(*s++ = *ch++);
	return(s1);
}

callsys(f, v, e, std)	/* stevem 12th Sept 1985 */
char f[], *v[], *e[]; 	/* stevem 12th Sept 1985 */
{
	int t, status;
	if (vflag) {
		printf("%s: ", f);
		for( t=0; v[t]; t++) printf( "%s ", v[t] );
		printf( "\n" );
	}

	if ((t=fork())==0) {
		execve(f, v, e);	/* stevem 12th Sept 1985 */
		perror("execv");
		printf("Can't find %s\n", f);
		exit(100);
	} else
		if (t == -1) {
			printf("Try again\n");
			return(100);
		}
	while(t!=wait(&status))
		;
	if (t = status&0377) {
		if (t!=SIGINT) {
			printf("%s: Fatal error in %s\n", prog, f);
			eflag = 8;
		}
		dexit();
	}
	return((status>>8) & 0377);
}

char *
copy(s)
char *s;
{
	register char *ns;

	ns = stralloc(strlen(s)+4);
		/* some extra for long extensions */
	return( strcpy( ns , s ) );
}

char *
stralloc(n)
int	n;
{
	register char *s;

	s = malloc(n+1);
	if( s == NULL ) {
		error("out of space", (char *)NULL );
		dexit();
	}
	return( s );
}

nodup(l, os)
char **l, *os;
{
	register char *t, *s;
	register int c;

	s = os;
	if (getsuf(s) != obj_ext)
		return(1);
	while(t = *l++) {
		while(c = *s++)
			if (c != *t++)
				break;
		if (*t=='\0' && c=='\0')
			return(0);
		s = os;
	}
	return(1);
}

void
cunlink(f)
char *f;
{
	if (f==NULL)
		return;
	unlink(f);
}

int
getXpass(c, opt )
char	*opt;
{
	switch( c ) {
	default:
		error("Unrecognized pass name: %s%c", opt, c );
		return( -1 );
	case '0':
	case '1':
	case '2':
		return( c - '0' );
	case 'p':
		return( Xcp );
	case 'a':
		return( Xas );
	case 'l':
		return( Xld );
	}
}

