

/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 */

#ifndef	lint
static char *sccsid = "@(#) ld.c 3.1 87/12/15\n";
#endif	/* lint */

/*
 * ld - string table version for ND-500
 */

/*
 *    23 August 198
 *	- the following fixes are to avoid bus errors on the Bleasdale
 *        which occur when moving shorts and longs twixt odd addresses.
 *	- this problem does not apply to Vax or Norsk architecture
 *
 *	- getlong() replaces tw = *(long *)cp
 *	- getshrt() replaces tw = *(short *)cp
 *
 *	- putlong() replaces *(long *)cp = tw
 *	- putshrt() replaces *(short *)cp = tw
 */

#include <sys/types.h>
#include <signal.h>
#include <stdio.h>
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>	/* for getenv() */
#include <string.h>	/* for strcmp() */
#include <arpa/inet.h>  /* For ntohl/ntohs/htonl/htons */
#include "../include/nd500/ar.h"
#include "../include/nd500/a.out.h"
#include "../include/nd500/ranlib.h"
#include <sys/stat.h>

/*
 * String table header size in a.out format
 * The string table starts with a 4-byte (int32_t) size field,
 * NOT sizeof(off_t) which is 8 bytes on 64-bit systems!
 */
#define STRTAB_HDR_SIZE 4

/*
 * Define standard headers for -lx option
 * - stevem 31st October 1985
 */
#define LOCDIRNM	"/usr/lib/lib"
#define DIRNM		"/lib/lib"
/*
 * Define library name templates
 * - stevem 31st October 1985
 */
#define LOCFILNM	"/usr/local/lib/libxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
#define FILNM		"/usr/lib/libxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"

/*
 * Version number macro - for baselining purposes. Will be removed in
 * delivered version 
 */
# define logVersion(s1,s2,s3) fprintf( stderr, "%-10s%-20s%s\n", s1, s2, s3)

/*
 * Basic strategy:
 *
 * The loader takes a number of files and libraries as arguments.
 * A first pass examines each file in turn.  Normal files are
 * unconditionally loaded, and the (external) symbols they define and require
 * are noted in the symbol table.   Libraries are searched, and the
 * library members which define needed symbols are remembered
 * in a special data structure so they can be selected on the second
 * pass.  Symbols defined and required by library members are also
 * recorded.
 *
 * After the first pass, the loader knows the size of the basic text
 * data, and bss segments from the sum of the sizes of the modules which
 * were required.  It has computed, for each ``common'' symbol, the
 * maximum size of any reference to it, and these symbols are then assigned
 * storage locations after their sizes are appropriately rounded.
 * The loader now knows all sizes for the eventual output file, and
 * can determine the final locations of external symbols before it
 * begins a second pass.
 *
 * On the second pass each normal file and required library member
 * is processed again.  The symbol table for each such file is
 * reread and relevant parts of it are placed in the output.  The offsets
 * in the local symbol table for externally defined symbols are recorded
 * since relocation information refers to symbols in this way.
 * Armed with all necessary information, the text and data segments
 * are relocated and the result is placed in the output file, which
 * is pasted together, ``in place'', by writing to it in several
 * different places concurrently.
 */

/*
 * Internal data structures
 *
 * All internal data structures are segmented and dynamically extended.
 * The basic structures hold 1103 (NSYM) symbols, ~~200 (NROUT)
 * referenced library members, and 100 (NSYMPR) private (local) symbols
 * per object module.  For large programs and/or modules, these structures
 * expand to be up to 40 (NSEG) times as large as this as necessary.
 */
#define	NSEG	40		/* Number of segments, each data structure */
#define	NSYM	1103		/* Number of symbols per segment */
#define	NROUT	250		/* Number of library references per segment */
#define	NSYMPR	100		/* Number of private symbols per segment */

/*
 * Structure describing each symbol table segment.
 * Each segment has its own hash table.  We record the first
 * address in and first address beyond both the symbol and hash
 * tables, for use in the routine symx and the lookup routine respectively.
 * The symfree routine also understands this structure well as it used
 * to back out symbols from modules we decide that we don't need in pass 1.
 *
 * Csymseg points to the current symbol table segment;
 * csymseg->sy_first[csymseg->sy_used] is the next symbol slot to be allocated,
 * (unless csymseg->sy_used == NSYM in which case we will allocate another
 * symbol table segment first.)
 */
struct	symseg {
	struct	nlist *sy_first;	/* base of this alloc'ed segment */
	struct	nlist *sy_last;		/* end of this segment, for n_strx */
	int	sy_used;		/* symbols used in this seg */
	struct	nlist **sy_hfirst;	/* base of hash table, this seg */
	struct	nlist **sy_hlast;	/* end of hash table, this seg */
} symseg[NSEG], *csymseg;

/*
 * The lookup routine uses quadratic rehash.  Since a quadratic rehash
 * only probes 1/2 of the buckets in the table, and since the hash
 * table is segmented the same way the symbol table is, we make the
 * hash table have twice as many buckets as there are symbol table slots
 * in the segment.  This guarantees that the quadratic rehash will never
 * fail to find an empty bucket if the segment is not full and the
 * symbol is not there.
 */
#define	HSIZE	(NSYM*2)

/*
 * Xsym converts symbol table indices (ala x) into symbol table pointers.
 * Symx (harder, but never used in loops) inverts pointers into the symbol
 * table into indices using the symseg[] structure.
 */
#define	xsym(x)	(symseg[(x)/NSYM].sy_first+((x)%NSYM))
/* symx() is a function, defined below */

struct	nlist cursym;		/* current symbol */
struct	nlist *lastsym;		/* last symbol entered */
struct	nlist *nextsym;		/* next available symbol table entry */
struct	nlist *addsym;		/* first sym defined during incr load */
int	nsym;			/* pass2: number of local symbols in a.out */
/* nsym + symx(nextsym) is the symbol table size during pass2 */

struct	nlist **lookup(), **slookup();
struct	nlist *p_etext, *p_edata, *p_end, *entrypt;

/*
 * Definitions of segmentation for library member table.
 * For each library we encounter on pass 1 we record pointers to all
 * members which we will load on pass 2.  These are recorded as offsets
 * into the archive in the library member table.  Libraries are
 * separated in the table by the special offset value -1.
 */
off_t	li_init[NROUT];
struct	libseg {
	off_t	*li_first;
	int	li_used;
	int	li_used2;
} libseg[NSEG] = {
	li_init, 0, 0,
}, *clibseg = libseg;

/*
 * In processing each module on pass 2 we must relocate references
 * relative to external symbols.  These references are recorded
 * in the relocation information as relative to local symbol numbers
 * assigned to the external symbols when the module was created.
 * Thus before relocating the module in pass 2 we create a table
 * which maps these internal numbers to symbol table entries.
 * A hash table is constructed, based on the local symbol table indices,
 * for quick lookup of these symbols.
 */
#define	LHSIZ	31
struct	local {
	int	l_index;		/* index to symbol in file */
	struct	nlist *l_symbol;	/* ptr to symbol table */
	struct	local *l_link;		/* hash link */
} *lochash[LHSIZ], lhinit[NSYMPR];
struct	locseg {
	struct	local *lo_first;
	int	lo_used;
} locseg[NSEG] = {
	lhinit, 0
}, *clocseg;

/*
 * Libraries are typically built with a table of contents,
 * which is the first member of a library with special file
 * name __.SYMDEF and contains a list of symbol names
 * and with each symbol the offset of the library member which defines
 * it.  The loader uses this table to quickly tell which library members
 * are (potentially) useful.  The alternative, examining the symbol
 * table of each library member, is painfully slow for large archives.
 *
 * See <ranlib.h> for the definition of the ranlib structure and an
 * explanation of the __.SYMDEF file format.
 */
int	tnum;		/* number of symbols in table of contents */
int	ssiz;		/* size of string table for table of contents */
struct	ranlib *tab;	/* the table of contents (dynamically allocated) */
char	*tabstr;	/* string table for table of contents */
int     lib_len;	/* Size library directory path name  */
int	lib_loc;	/* Size of local library directory pathname */

/*
 * We open each input file or library only once, but in pass2 we
 * (historically) read from such a file at 2 different places at the
 * same time.  These structures are remnants from those days,
 * and now serve only to catch ``Premature EOF''.
 * In order to make I/O more efficient, we provide routines which
 * work in hardware page sizes. The associated constants are defined 
 * as BLKSIZE, BLKSHIFT, and BLKMASK.
 */
#define BLKSIZE 2048
#define BLKSHIFT 11
#define BLKMASK (BLKSIZE - 1)
typedef struct {
	short	*fakeptr;
	int	bno;
	int	nibuf;
	int	nuser;
	char	buff[BLKSIZE];
} PAGE;

PAGE	page[2];

struct {
	short	*fakeptr;
	int	bno;
	int	nibuf;
	int	nuser;
} fpage;

typedef struct {
	char	*ptr;
	int	bno;
	int	nibuf;
	long	size;
	long	pos;
	PAGE	*pno;
} STREAM;

STREAM	text;
STREAM	reloc;

/*
 * Header from the a.out and the archive it is from (if any).
 */
struct	exec filhdr;
struct	ar_hdr archdr;
#define	OARMAG 0177545

/*
 * Options.
 */
int	trace;
int	xflag;		/* discard local symbols */
int	Xflag;		/* discard locals starting with 'L' */
int	Sflag;		/* discard all except locals and globals*/
int	rflag;		/* preserve relocation bits, don't define common */
int	arflag;		/* original copy of rflag */
int	sflag;		/* discard all symbols */
int	Mflag;		/* print rudimentary load map */
int	mflag;		/* generate final map file with relocated addresses */
int	mdflag;		/* include DATA segment in map file (with -m) */
int	iflag;		/* pure procedure only this or demand load will run */
int	dflag;		/* define common even with rflag */
int	zflag;		/* demand paged  */
int	Zflag;		/* debug: print detailed symbol/string table info */
long	hsize;		/* size of hole at beginning of data to be squashed */
int	Aflag;		/* doing incremental load */
/*
*	Not supported on ND-500
*
int	Nflag;		want impure a.out
*
*/
int	funding;	/* reading fundamental file for incremental load */
int	yflag;		/* number of symbols to be traced */
char	**ytab;		/* the symbols */

/*
 * Map file support for -m flag
 * Map files track source_file:line -> address mappings
 */
struct map_entry {
	char *source_file;		/* Source file path (.s or .c) */
	int line_number;		/* Line number in source */
	unsigned int address;		/* Address in object file (pre-relocation) */
	char segment;			/* 'T' = TEXT, 'D' = DATA, 'B' = BSS */
	char *label;			/* Label/function name (e.g. "_start", "L38") */
	struct map_entry *next;
};

struct obj_map {
	char *obj_filename;		/* Object filename (e.g. "file1.o") */
	struct map_entry *entries;	/* Linked list of map entries */
	long text_reloc;		/* ctrel when this file was loaded */
	long data_reloc;		/* cdrel when this file was loaded */
	long bss_reloc;			/* cbrel when this file was loaded */
	struct obj_map *next;
};

static struct obj_map *map_head = NULL;	/* All loaded maps */

/*
 * These are the cumulative sizes, set in pass 1, which
 * appear in the a.out header when the loader is finished.
 */
off_t	tsize, dsize, bsize, trsize, drsize, ssize;
/*
*  Pad the data segment to the indicated length
*/
off_t 	padsize = 0;			/* L00 1 */
/*
 * Symbol relocation: c?rel is a scale factor which is
 * added to an old relocation to convert it to new units;
 * i.e. it is the difference between segment origins.
 * (Thus if we are loading from a data segment which began at location
 * 4 in a .o file into an a.out where it will be loaded starting at
 * 2048, cdrel will be 1020.)
 */
long	ctrel, cdrel, cbrel;

/*
 * Textbase is the start address of all text, 0 unless given by -T.
 * Database is the base of all data, computed before and used during pass2.
 */
long	textbase, database;

/*
 * The base addresses for the loaded text, data and bss from the
 * current module during pass2 are given by torigin, dorigin and borigin.
 */
long	torigin, dorigin, borigin;

/*
 * Errlev is nonzero when errors have occured.
 * Delarg is an implicit argument to the routine delexit
 * which is called on error.  We do ``delarg = errlev'' before normal
 * exits, and only if delarg is 0 (i.e. errlev was 0) do we make the
 * result file executable.
 */
int	errlev;
int	delarg	= 4;

/*
 * The biobuf structure and associated routines are used to write
 * into one file at several places concurrently.  Calling bopen
 * with a biobuf structure sets it up to write ``biofd'' starting
 * at the specified offset.  You can then use ``bwrite'' and/or ``bputc''
 * to stuff characters in the stream, much like ``fwrite'' and ``fputc''.
 * Calling bflush drains all the buffers and MUST be done before exit.
 */
struct	biobuf {
	short	b_nleft;		/* Number free spaces left in b_buf */
/* Initialize to be less than BUFSIZ initially, to boundary align in file */
	char	*b_ptr;			/* Next place to stuff characters */
	char	b_buf[BUFSIZ];		/* The buffer itself */
	off_t	b_off;			/* Current file offset */
	struct	biobuf *b_link;		/* Link in chain for bflush() */
} *biobufs;
#define	bputc(c,b) ((b)->b_nleft ? (--(b)->b_nleft, *(b)->b_ptr++ = (c)) \
		       : bflushc(b, c))
int	biofd;
off_t	boffset;
struct	biobuf *tout, *dout, *trout, *drout, *sout, *strout, *strsizeout;

/*
 * Offset is the current offset in the string file.
 * Its initial value reflects the fact that we will
 * eventually stuff the size of the string table at the
 * beginning of the string table (i.e. offset itself!).
 * NOTE: String table header is 4 bytes (int32_t), not sizeof(off_t)!
 */
off_t	offset = STRTAB_HDR_SIZE;

int	ofilfnd;		/* -o given; otherwise move l.out to a.out */
char	*ofilename = "l.out";
int	ofilemode;		/* respect umask even for unsucessful ld's */
int	infil;			/* current input file descriptor */
char	*filname;		/* and its name */

/*
 * Base of the string table of the current module (pass1 and pass2).
 */
char	*curstr;

/*
 * Array to hold all string table pointers to prevent use-after-free.
 * String tables must remain allocated throughout the link process because
 * symbol names in the hash table point into these buffers.
 */
#define MAX_STRING_TABLES 1000
char	*string_tables[MAX_STRING_TABLES];
int	num_string_tables = 0;

/*
 * System software page size, as returned by getpagesize.
 */
int	pagesize;

char 	get();
int	delexit();
char	*savestr();
void	sig_delexit();
void	load_map_file();	/* used in load1 before its definition; clang refuses the
				   implicit int declaration followed by a void definition */

long getlong();
short getshrt();

/*
 * Convert between in-memory nlist (with n_hash) and on-disk format (12 bytes)
 * This fixes the bug where sizeof(struct nlist) != NLIST_SIZE due to:
 * 1. n_hash field which is linker-internal and NOT in the file format
 * 2. 64-bit host pointers being 8 bytes vs 4-byte ND-500 file format
 */
void nlist_to_disk(struct nlist *mem, struct nlist_ondisk *disk)
{
	/*
	 * NOTE: The cross-compiler tools run on little-endian x86_64 and write
	 * a.out files in NATIVE byte order, not big-endian ND-500 format.
	 * So NO byte-swapping is needed here - just copy the values directly.
	 */
	disk->n_strx = mem->n_un.n_strx;
	disk->n_type = mem->n_type;
	disk->n_other = mem->n_other;
	disk->n_desc = mem->n_desc;
	disk->n_value = mem->n_value;
}

void nlist_from_disk(struct nlist_ondisk *disk, struct nlist *mem)
{
	/*
	 * NOTE: The cross-compiler tools run on little-endian x86_64 and write
	 * a.out files in NATIVE byte order, not big-endian ND-500 format.
	 * So NO byte-swapping is needed here - just copy the values directly.
	 */
	mem->n_un.n_strx = disk->n_strx;
	mem->n_type = disk->n_type;
	mem->n_other = disk->n_other;
	mem->n_desc = disk->n_desc;
	mem->n_value = disk->n_value;
	mem->n_hash = 0;  /* Will be set by enter() if needed */
}

main(argc, argv)
char **argv;
{
	register int c, i;
	int num;
	register char *ap, **p;
	char save;
	char *env_val;			/* for environment variable checks */
	/*
		used for -C option
	*/
	padsize = 0;				/* L00 1 */
# ifdef REPORT
	/* Output version number */
	logVersion("ld","Version: 2.3","Last Modified: 17:07:19 86/07/23");
# endif

	if (signal(SIGINT, SIG_IGN) != SIG_IGN) {
		signal(SIGINT, sig_delexit);
		signal(SIGTERM, sig_delexit);
	}
	/*
	 * Get string lengths from standard headers
	 * - stevem 31st October 1985
	 */
	lib_len = strlen(DIRNM);
	lib_loc = strlen(LOCDIRNM);
	if (argc == 1)
		exit(4);
	p = argv+1;
	pagesize = 2048;	/* ND-500 */

	/* Check environment variables for map generation */
	if ((env_val = getenv("ND500_GENERATE_MAPS")) != NULL && strcmp(env_val, "1") == 0) {
		mflag = 1;
	}
	if ((env_val = getenv("ND500_LD_MAP")) != NULL && strcmp(env_val, "1") == 0) {
		mflag = 1;
	}
	if ((env_val = getenv("ND500_LD_MAP_DATA")) != NULL && strcmp(env_val, "1") == 0) {
		mdflag = 1;
	}

	/*
		Scan the command line for options to be considered
		position independent
		ie. can be used globaly
					L00 1
	*/
	for (c=1; c<argc; c++) {
		ap = *p++;
		if (*ap == '-') {
			for ( i=1 ; ap[i]; i++){
			switch (ap[i]) {

			/* Check for global options */
			case 'u':
			case 'e':
				if (++c >= argc)
					error(1, "-u or -e: arg missing");
				enter(slookup(*p++));
				if (ap[i]=='e')
					entrypt = lastsym;
				continue;

			case 'A':
				if (++c >= argc)
					error(1, "-A: arg missing");
				if (Aflag) 
					error(1, "-A: only one base file allowed");
				Aflag = 1;
				iflag = 0;
				funding = 1;
				load1arg(*p++);
				trsize = drsize = tsize = dsize = bsize = 0;
				ctrel = cdrel = cbrel = 0;
				funding = 0;
				addsym = nextsym;
				continue;

			case 'C':
				if (++c >= argc)
					error(1, "-C: arg missing");
				num = htoi(*p++);
				if (dsize > num)
					error(1, "-C: too small");
#ifdef DEBUG
	printf ("padsize = %x\n", padsize);
#endif
				padsize = num;	/* LOO 1 dsize = num; */
				continue;

			case 'D':
				if (++c >= argc)
					error(1, "-D: arg missing");
				database = htoi(*p++);
				continue;
			case 'T':
				if (++c >= argc)
					error(1, "-T: arg missing");
				textbase = htoi(*p++);
				continue;
			case 'y':
			case 'l':
				goto next_arg;
			case 'o':
				if (++c >= argc)
					error(1, "-o where?");
				ofilename = *p++;
				ofilfnd++;
				continue;
			case 'H':
				if (++c >= argc)
					error(1, "-H: arg missing");
				hsize = atoi(*p++);
				continue;
			case 't':
				trace++;
				continue;
			case 'Z':
				Zflag++;
				continue;
			case 'V':
				logVersion("ld","Version: 2.3","Last Modified: 17:07:19 86/07/23");
				continue;

			}
			}
		}
next_arg:
		;
	}

	/*
	 * Scan files once to find where symbols are defined.
	 */
	p = argv+1;
	for (c=1; c<argc; c++) {
		if (trace)
			printf("%s:\n", *p);
		filname = 0;
		ap = *p++;
		if (*ap != '-') {
			load1arg(ap);
			continue;
		}
		for (i=1; ap[i]; i++) switch (ap[i]) {
		case 'l':
			save = ap[--i]; 
			ap[i]='-';
			load1arg(&ap[i]); 
			ap[i]=save;
			goto next;
		case 'M':
			Mflag++;
			continue;
		case 'm':
			mflag++;
			/* Check if next character is 'd' for -md flag */
			if (ap[i+1] == 'd') {
				mdflag++;
				i++;  /* Skip the 'd' */
			}
			continue;
		case 'x':
			xflag++;
			continue;
		case 'X':
			Xflag++;
			continue;
		case 'S':
			Sflag++; 
			continue;
		case 'r':
			rflag++;
			arflag++;
			continue;
		case 's':
			sflag++;
			xflag++;
			continue;
	/*	
	*	Not supported for ND-500
	*
		case 'n'
			printf("ld: -i assumed on ND-500\n");
	*/
		case 'i':
			iflag++;
			zflag = 0;
			continue;
	/*	
	*	Not supported for ND-500
	*
		case 'N':
			Nflag++;
			iflag = zflag = 0;
			continue;
	*
	*/
		case 'd':
			dflag++;
			continue;
		case 't':
			continue;
		case 'y':
			if (ap[i+1] == 0)
				error(1, "-y: symbol name missing");
			if (yflag == 0) {
				ytab = (char **)calloc(argc, sizeof (char **));
				if (ytab == 0)
					error(1, "ran out of memory (-y)");
			}
			ytab[yflag++] = &ap[i+1];
			goto next;
		case 'z':
			zflag++;
			iflag = 0;
			continue;
		case 'Z':
			Zflag++;
			continue;
		case 'A':
		case 'C':
		case 'D':
		case 'H':
		case 'T':
		case 'e':
		case 'o':
		case 'u':
			c++; 
			p++;
			continue;
		case 'V':
			continue;
		default:
			filname = savestr("-x");	/* kludge */
			filname[1] = ap[i];		/* kludge */
			archdr.ar_name[0] = 0;		/* kludge */
			error(1, "bad flag");
		}
next:
		;
	}
	if (rflag == 0 && iflag == 0)
		zflag++;
#ifdef DEBUG
	printf ("padsize = %x\n", padsize);
#endif
	if (padsize != 0){
		if (padsize < dsize)
			error(1, "-C: too small");
		else
			dsize = padsize;	/* LOO 1	*/
	}

	/* 
	 * kludge - need 10 words for "extra data"	
	 * field in a syscall - see also sys/machine/trap.c
	 *	- but only if we are building an executable, not
	 * 	  if we are building a library file
	 *	  (assume this means -r flag not set)
	 */
	if ( rflag == 0 )
		tsize += 40;

	endload(argc, argv);
	exit(0);
}

/*
 * Convert a ascii string which is a hex number.
 * Used by -T and -D options.
 */
htoi(p)
	register char *p;
{
	register int c, n;

	n = 0;
	while (c = *p++) {
		n <<= 4;
		if (isdigit(c))
			n += c - '0';
		else if (c >= 'a' && c <= 'f')
			n += 10 + (c - 'a');
		else if (c >= 'A' && c <= 'F')
			n += 10 + (c - 'A');
		else
			error(1, "badly formed hex number");
	}
	return (n);
}

/* The signal handler: signal() takes a void (*)(int), and delexit is also called directly.
 * clang 16 and newer refuse an int () function as a handler. */
void
sig_delexit(sig)
	int sig;
{
	(void)sig;
	delexit();
}

delexit()
{
	struct stat stbuf;
	long size = 0;
	char c = 0;

	bflush();
	unlink("l.out");
	if (delarg==0 && Aflag==0)
		chmod(ofilename, ofilemode);
	/*
	 * We have to insure that the last block of the data segment
	 * is allocated a full BLKSIZE block. If the underlying
	 * file system allocates frags that are smaller than BLKSIZE,
	 * a full zero filled BLKSIZE block needs to be allocated so 
	 * that when it is demand paged, the paged in block will be 
	 * appropriately filled with zeros.
	 */
	fstat(biofd, &stbuf);
	if (iflag == 0) 	
		size = ld_round(stbuf.st_size, BLKSIZE);  
	if (!rflag && size > stbuf.st_size) {
		lseek(biofd, size - 1, 0);
		write(biofd, &c, 1);
	}
	exit (delarg);
}

endload(argc, argv)
	int argc; 
	char **argv;
{
	register int c, i; 
	long dnum;
	register char *ap, **p;

	clibseg = libseg;
	filname = 0;
	middle();
	setupout();
	p = argv+1;
	for (c=1; c<argc; c++) {
		ap = *p++;
		if (trace)
			printf("%s:\n", ap);
		if (*ap != '-') {
			load2arg(ap);
			continue;
		}
		for (i=1; ap[i]; i++) switch (ap[i]) {

		case 'C':
			/*
			dnum = htoi(*p);
			if (dorigin < dnum)
				while (dorigin < dnum)
					bputc(0, dout), dorigin++;
			*/
			/* fall into ... */
		case 'T':
		case 'D':
		case 'u':
		case 'e':
		case 'o':
		case 'H':
			++c; 
			++p;
			/* fall into ... */
		default:
			continue;
		case 'A':
			funding = 1;
			load2arg(*p++);
			funding = 0;
			c++;
			continue;
		case 'y':
			goto next;
		case 'l':
			ap[--i]='-'; 
			load2arg(&ap[i]);
			goto next;
		}
next:
		;
	}
	/*	L00 1	*/
	/*
	*	pad the data segment 
	*/
	if (padsize != 0){
		if (dorigin < padsize)
			while( dorigin < padsize)
				bputc(0, dout), dorigin++;
	}
	finishout();
}

/*
 * Scan file to find defined symbols.
 */
load1arg(cp)
	register char *cp;
{
	register struct ranlib *tp;
	off_t nloc;
	int kind;

	kind = getfile(cp);
	if (Mflag)
		printf("%s\n", filname);
	switch (kind) {

	/*
	 * Plain file.
	 */
	case 0:
		load1(0, 0L);
		break;

	/*
	 * Archive without table of contents.
	 * (Slowly) process each member.
	 */
	case 1:
		error(-1,
"warning: archive has no table of contents; add one using ranlib(1)");
		nloc = SARMAG;
		while (step(nloc))
			nloc += sizeof(archdr) +
			    ld_round(atol(archdr.ar_size), sizeof (short));
		break;

	/*
	 * Archive with table of contents.
	 * Read the table of contents and its associated string table.
	 * Pass through the library resolving symbols until nothing changes
	 * for an entire pass (i.e. you can get away with backward references
	 * when there is a table of contents!)
	 */
	case 2:
		nloc = SARMAG + sizeof (archdr);
		dseek(&text, nloc, sizeof (tnum));
		mget((char *)&tnum, sizeof (tnum), &text);
		nloc += sizeof (tnum);
		tab = (struct ranlib *)malloc(tnum);
		if (tab == 0)
			error(1, "ran out of memory (toc)");
		dseek(&text, nloc, tnum);
		mget((char *)tab, tnum, &text);
		nloc += tnum;
		tnum /= sizeof (struct ranlib);
		dseek(&text, nloc, sizeof (ssiz));
		mget((char *)&ssiz, sizeof (ssiz), &text);
		nloc += sizeof (ssiz);
		tabstr = (char *)malloc(ssiz);
		if (tabstr == 0)
			error(1, "ran out of memory (tocstr)");
		dseek(&text, nloc, ssiz);
		mget((char *)tabstr, ssiz, &text);
		for (tp = &tab[tnum]; --tp >= tab;) {
			if (tp->ran_strx < 0 ||
			    tp->ran_strx >= ssiz)
				error(1, "mangled archive table of contents");
			tp->ran_name = tabstr + tp->ran_strx;
		}
		while (ldrand())
			continue;
		free((char *)tab);
		free(tabstr);
		nextlibp(-1);
		break;

	/*
	 * Table of contents is out of date, so search
	 * as a normal library (but skip the __.SYMDEF file).
	 */
	case 3:
		error(-1,
"warning: table of contents for archive is out of date; rerun ranlib(1)");
		nloc = SARMAG;
		do
			nloc += sizeof(archdr) +
			    ld_round(atol(archdr.ar_size), sizeof(short));
		while (step(nloc));
		break;
	}
	close(infil);
}

/*
 * Advance to the next archive member, which
 * is at offset nloc in the archive.  If the member
 * is useful, record its location in the liblist structure
 * for use in pass2.  Mark the end of the archive in libilst with a -1.
 */
step(nloc)
	off_t nloc;
{

	dseek(&text, nloc, (long) sizeof archdr);
	if (text.size <= 0) {
		nextlibp(-1);
		return (0);
	}
	getarhdr();
	if (load1(1, nloc + (sizeof archdr)))
		nextlibp(nloc);
	return (1);
}

/*
 * Record the location of a useful archive member.
 * Recording -1 marks the end of files from an archive.
 * The liblist data structure is dynamically extended here.
 */
nextlibp(val)
	off_t val;
{

	if (clibseg->li_used == NROUT) {
		if (++clibseg == &libseg[NSEG])
			error(1, "too many files loaded from libraries");
		clibseg->li_first = (off_t *)malloc(NROUT * sizeof (off_t));
		if (clibseg->li_first == 0)
			error(1, "ran out of memory (nextlibp)");
	}
	clibseg->li_first[clibseg->li_used++] = val;
	if (val != -1 && Mflag)
		printf("\t%s\n", archdr.ar_name);
}

/*
 * One pass over an archive with a table of contents.
 * Remember the number of symbols currently defined,
 * then call step on members which look promising (i.e.
 * that define a symbol which is currently externally undefined).
 * Indicate to our caller whether this process netted any more symbols.
 */
ldrand()
{
	register struct nlist *sp, **hp;
	register struct ranlib *tp, *tplast;
	off_t loc;
	int nsymt = symx(nextsym);

	tplast = &tab[tnum-1];
	for (tp = tab; tp <= tplast; tp++) {
		if ((hp = slookup(tp->ran_name)) == 0)
			continue;
		sp = *hp;
		if (sp->n_type != N_EXT+N_UNDF)
			continue;
		step(tp->ran_off);
		loc = tp->ran_off;
		while (tp < tplast && (tp+1)->ran_off == loc)
			tp++;
	}
	return (symx(nextsym) != nsymt);
}

/*
 * Examine a single file or archive member on pass 1.
 */
load1(libflg, loc)
	off_t loc;
{
	register struct nlist *sp;
	struct nlist *savnext;
	int ndef, nlocal, type, size, nsymt;
	register int i;
	off_t maxoff;
	struct stat stb;

	readhdr(loc);
	if (Zflag) {
		fprintf(stderr, "[DEBUG] load1: file=%s\n", filname);
		fprintf(stderr, "[DEBUG]   a_syms=%u a_text=%u a_data=%u a_bss=%u\n",
			filhdr.a_syms, filhdr.a_text, filhdr.a_data, filhdr.a_bss);
	}
	if (filhdr.a_syms == 0) {
		if (filhdr.a_text+filhdr.a_data == 0)
			return (0);
		error(1, "no namelist");
	}
	if (libflg)
		maxoff = atol(archdr.ar_size);
	else {
		fstat(infil, &stb);
		maxoff = stb.st_size;
	}
	if (N_STROFF(filhdr) + STRTAB_HDR_SIZE >= maxoff)
		error(1, "too small (old format .o?)");
	ctrel = tsize; cdrel += dsize; cbrel += bsize;
	ndef = 0;
	nlocal = 0;		/* Count of local symbol table bytes (12 bytes each) */
	savnext = nextsym;
	if (Zflag) {
		fprintf(stderr, "[DEBUG] load1: savnext=%p nextsym=%p\n", savnext, nextsym);
	}
	loc += N_SYMOFF(filhdr);
	dseek(&text, loc, filhdr.a_syms);
	dseek(&reloc, loc + filhdr.a_syms, STRTAB_HDR_SIZE);
	{
		/* String table size prefix is stored big-endian (target order) */
		unsigned char szbuf[STRTAB_HDR_SIZE];
		mget((char *)szbuf, STRTAB_HDR_SIZE, &reloc);
		size = (int)aout_be_get32(szbuf);
	}
	if (Zflag) {
		fprintf(stderr, "[DEBUG]   String table size=%d (0x%x)\n", size, size);
		fprintf(stderr, "[DEBUG]   N_SYMOFF=%ld N_STROFF=%ld\n",
			(long)N_SYMOFF(filhdr), (long)N_STROFF(filhdr));
	}
	dseek(&reloc, loc + filhdr.a_syms+STRTAB_HDR_SIZE, size-STRTAB_HDR_SIZE);
	curstr = (char *)malloc(size);
	if (curstr == NULL)
		error(1, "no space for string table");
	memset(curstr, 0, STRTAB_HDR_SIZE);  /* Initialize first 4 bytes to zero */
	mget(curstr+STRTAB_HDR_SIZE, size-STRTAB_HDR_SIZE, &reloc);

	/* Save string table pointer to prevent use-after-free */
	if (num_string_tables >= MAX_STRING_TABLES)
		error(1, "too many string tables (increase MAX_STRING_TABLES)");
	string_tables[num_string_tables++] = curstr;
	while (text.size > 0) {
		struct nlist_ondisk disk_sym;
		unsigned char symbuf[AOUT_NLIST_DISK_SIZE];
		mget((char *)symbuf, NLIST_SIZE, &text);
		aout_unpack_nlist(symbuf, &disk_sym);  /* big-endian on disk */
		nlist_from_disk(&disk_sym, &cursym);
		if (cursym.n_un.n_strx) {
			if (Zflag) {
				fprintf(stderr, "[DEBUG]   Symbol: n_strx=%d n_type=0x%02x n_value=0x%08x\n",
					cursym.n_un.n_strx, cursym.n_type, cursym.n_value);
			}
			if (cursym.n_un.n_strx<sizeof(size) ||
			    cursym.n_un.n_strx>=size) {
				fprintf(stderr, "ERROR: bad string table index: n_strx=%d, strtab_size=%d, sizeof(size)=%zu\n",
					cursym.n_un.n_strx, size, sizeof(size));
				fprintf(stderr, "  File: %s\n", filname);
				fprintf(stderr, "  disk_sym raw: strx=%d type=0x%02x other=0x%02x desc=0x%04x value=0x%08x\n",
					disk_sym.n_strx, disk_sym.n_type, disk_sym.n_other,
					disk_sym.n_desc, disk_sym.n_value);
				error(1, "bad string table index (pass 1)");
			}
			/* Fix for assembler bug: n_strx values are 4 bytes too small
			 * because the assembler writes 4 extra null bytes at offset 4-7
			 * in the string table, but doesn't adjust n_strx values accordingly */
			cursym.n_un.n_name = curstr + cursym.n_un.n_strx;  /* n_strx is already correct offset! */
		}
		type = cursym.n_type;
		if ((type&N_EXT)==0) {
			if (Xflag==0 || cursym.n_un.n_name[0]!='L' ||
			    type & N_STAB)
				nlocal += NLIST_SIZE;
			continue;
		}
		symreloc();
		if (enter(lookup()))
			continue;
		if ((sp = lastsym)->n_type != N_EXT+N_UNDF)
			continue;
		if (cursym.n_type == N_EXT+N_UNDF) {
			if (cursym.n_value > sp->n_value)
				sp->n_value = cursym.n_value;
			continue;
		}
		if (sp->n_value != 0 && cursym.n_type == N_EXT+N_TEXT)
			continue;
		ndef++;
		sp->n_type = cursym.n_type;
		sp->n_value = cursym.n_value;
	}
	if (libflg==0 || ndef) {
		tsize += filhdr.a_text;
		dsize += ld_round(filhdr.a_data, sizeof (long));
		bsize += ld_round(filhdr.a_bss, sizeof (long));
		ssize += nlocal;
		/*
		 * Account for the file symbol that mkfsym() writes to the
		 * symbol table in pass 2 for each included module.  Without
		 * this, a_syms is undersized by one nlist per module and the
		 * symbol-table region overruns the string table (losing symbol
		 * names in the linked executable).  Also keeps nsym (= local
		 * symbol count, used for relocation symbol indexing) correct.
		 * Guard matches mkfsym(): it emits nothing under -s or -x.
		 */
		if (!sflag && !xflag)
			ssize += NLIST_SIZE;
		trsize += filhdr.a_trsize;
		drsize += filhdr.a_drsize;
		if (funding)
			textbase = (*slookup("_end"))->n_value;
		nsymt = symx(nextsym);
		if (Zflag) {
			fprintf(stderr, "[DEBUG] load1: before savestr - savnext=%p nextsym=%p nsymt=%d symx(savnext)=%d\n",
				savnext, nextsym, nsymt, symx(savnext));
		}
		for (i = symx(savnext); i < nsymt; i++) {
			sp = xsym(i);
			if (Zflag && i < symx(savnext)+5) {
				fprintf(stderr, "[DEBUG]   savestr[%d]: name='%s' -> ", i, sp->n_un.n_name);
			}
			sp->n_un.n_name = savestr(sp->n_un.n_name);
			if (Zflag && i < symx(savnext)+5) {
				fprintf(stderr, "'%s'\n", sp->n_un.n_name);
			}
		}
		/* Load map file if -m flag is set and this is a regular file */
		if (mflag && libflg == 0)
			load_map_file(filname);
		/* Don't free(curstr) - string table must remain allocated! */
		/* Symbol names in the hash table point into this buffer. */
		return (1);
	}
	/*
	 * No symbols defined by this library member.
	 * Rip out the hash table entries and reset the symbol table.
	 */
	symfree(savnext);
	/* Don't free(curstr) - string table must remain allocated! */
	/* Even though symbols are removed, other files may still have pointers. */
	return(0);
}

middle()
{
	register struct nlist *sp;
	long csize, t, corigin, ocsize;
	int nund, rnd;
	char s;
	register int i;
	int nsymt;

	torigin = 0; 
	dorigin = 0; 
	borigin = 0;

	p_etext = *slookup("_etext");
	p_edata = *slookup("_edata");
	p_end = *slookup("_end");
	/*
	 * If there are any undefined symbols, save the relocation bits.
	 */
	nsymt = symx(nextsym);
	if (rflag==0) {
		for (i = 0; i < nsymt; i++) {
			sp = xsym(i);
			if (sp->n_type==N_EXT+N_UNDF && sp->n_value==0 &&
			    sp!=p_end && sp!=p_edata && sp!=p_etext) {
				rflag++;
				dflag = 0;
				break;
			}
		}
	}
	if (rflag){ 
		sflag = zflag = 0;
		iflag=1;		/* ND-500 Native format */
	}
	/*
	 * Assign common locations.
	 */
	csize = 0;
	if (!Aflag)
		addsym = symseg[0].sy_first;

	/* i and z are split I&D on ND-500 
						L00 1
	database = round((iflag||zflag? 0 : tsize+textbase),
	        (iflag||zflag? pagesize : sizeof (long)));
	
		database += hsize;
	*/
	if (dflag || rflag==0) {
		ldrsym(p_etext, tsize, N_EXT+N_TEXT);
		ldrsym(p_edata, dsize, N_EXT+N_DATA);
		ldrsym(p_end, bsize, N_EXT+N_BSS);
		for (i = symx(addsym); i < nsymt; i++) {
			sp = xsym(i);
			if ((s=sp->n_type)==N_EXT+N_UNDF &&
			    (t = sp->n_value)!=0) {
				if (t >= sizeof (double))
					rnd = sizeof (double);
				else if (t >= sizeof (long))
					rnd = sizeof (long);
				else
					rnd = sizeof (short);
				csize = ld_round(csize, rnd);
				sp->n_value = csize;
				sp->n_type = N_EXT+N_COMM;
				ocsize = csize;	
				csize += t;
			}
			if (s&N_EXT && (s&N_TYPE)==N_UNDF && s&N_STAB) {
				sp->n_value = ocsize;
				sp->n_type = (s&N_STAB) | (N_EXT+N_COMM);
			}
		}
	}
	/*
	 * Now set symbols to their final value
	 */
	csize = ld_round(csize, sizeof (long));
	torigin = textbase;
	dorigin = database;
	corigin = dorigin + dsize;
	borigin = corigin + csize;
	nund = 0;
	nsymt = symx(nextsym);
	for (i = symx(addsym); i<nsymt; i++) {
		sp = xsym(i);
		switch (sp->n_type & (N_TYPE+N_EXT)) {

		case N_EXT+N_UNDF:
			if (arflag == 0)
				errlev |= 01;
			if ((arflag==0 || dflag) && sp->n_value==0) {
				if (sp==p_end || sp==p_etext || sp==p_edata)
					continue;
				if (nund==0)
					printf("Undefined:\n");
				nund++;
				printf("%s\n", sp->n_un.n_name);
			}
			continue;
		case N_EXT+N_ABS:
		default:
			continue;
		case N_EXT+N_TEXT:
			sp->n_value += torigin;
			continue;
		case N_EXT+N_DATA:
			sp->n_value += dorigin;
			continue;
		case N_EXT+N_BSS:
			sp->n_value += borigin;
			continue;
		case N_EXT+N_COMM:
			sp->n_type = (sp->n_type & N_STAB) | (N_EXT+N_BSS);
			sp->n_value += corigin;
			continue;
		}
	}
	if (sflag || xflag)
		ssize = 0;
	bsize += csize;
	nsym = ssize / NLIST_SIZE;	/* Number of symbols (12 bytes each on disk) */
	if (Aflag) {
		fixspec(p_etext,torigin);
		fixspec(p_edata,dorigin);
		fixspec(p_end,borigin);
	}
}

fixspec(sym,offset)
	struct nlist *sym;
	long offset;
{

	if(symx(sym) < symx(addsym) && sym!=0)
		sym->n_value += offset;
}

ldrsym(sp, val, type)
	register struct nlist *sp;
	long val;
{

	if (sp == 0)
		return;
	if ((sp->n_type != N_EXT+N_UNDF || sp->n_value) && !Aflag) {
		printf("%s: ", sp->n_un.n_name);
		error(0, "user attempt to redfine loader-defined symbol");
		return;
	}
	sp->n_type = type;
	sp->n_value = val;
}

off_t	wroff;
struct	biobuf toutb;

setupout()
{
	int bss;

	if( iflag || zflag )
		ofilemode = 0777 & ~umask(0);
	/*
	* Not valid for ND-500
	*
	else
		ofilemode = 0666 & ~umask(0);	 prevent execution of
						 impure a.outs
	*
	*/
	
	biofd = creat(ofilename, 0666 & ofilemode);
	if (biofd < 0) {
		filname = ofilename;		/* kludge */
		archdr.ar_name[0] = 0;		/* kludge */
		error(1, strerror(errno));	/* kludge */
	} else {
		struct stat mybuf;		/* kls kludge */
		fstat(biofd, &mybuf);		/* suppose file exists, wrong*/
		if(mybuf.st_mode & 0111) {	/* mode, ld fails? */
			chmod(ofilename, mybuf.st_mode & 0666);
			ofilemode = mybuf.st_mode;
		}
	}
	tout = &toutb;
	bopen(tout, 0);
	filhdr.a_magic = iflag ? IMAGIC : ZMAGIC;
	filhdr.a_text = iflag ? tsize :
	    ld_round(tsize, pagesize);
	filhdr.a_data = zflag ? ld_round(dsize, pagesize) : dsize;
	bss = bsize - (filhdr.a_data - dsize);
	if (bss < 0)
		bss = 0;
	filhdr.a_bss = bss;
	filhdr.a_trsize = trsize;
	filhdr.a_drsize = drsize;
	filhdr.a_syms = sflag? 0: (ssize + NLIST_SIZE*symx(nextsym));
	if (entrypt) {
		if (entrypt->n_type!=N_EXT+N_TEXT)
			error(0, "entry point not in text");
		else
			filhdr.a_entry = entrypt->n_value;
	} else
		filhdr.a_entry = 0;
	filhdr.a_trsize = (rflag ? trsize:0);
	filhdr.a_drsize = (rflag ? drsize:0);
	/* Serialize the header big-endian (ND-500 target byte order) */
	{
		unsigned char hdrbuf[AOUT_EXEC_DISK_SIZE];
		aout_pack_exec(hdrbuf, &filhdr);
		bwrite((char *)hdrbuf, AOUT_EXEC_DISK_SIZE, tout);
	}
	/*
	 * Text file offset is magic-dependent (N_TXTOFF in nd500/a.out.h):
	 * ZMAGIC demand-paged executables place text at the first 2048-byte
	 * page boundary - the NDIX kernel maps text pages from file pages
	 * starting at page 1 (vinifod bn=1) and data at page 1+btoc(tsize) -
	 * while IMAGIC keeps text right after the 32-byte header.  Pad the
	 * gap between the header and the ZMAGIC text with zeros so the text
	 * stream lands at N_TXTOFF; N_SYMOFF uses the same macro so all
	 * readers stay consistent.
	 */
	{
		uint32_t txtoff = N_TXTOFF(filhdr);
		uint32_t gap = txtoff - AOUT_EXEC_DISK_SIZE;
		while (gap > 0) {
			static char zpad[256];
			uint32_t n = gap > sizeof(zpad) ? sizeof(zpad) : gap;
			bwrite(zpad, n, tout);
			gap -= n;
		}
	}
	wroff = N_TXTOFF(filhdr) + filhdr.a_text;
	outb(&dout, filhdr.a_data);
	if (rflag) {
		outb(&trout, filhdr.a_trsize);
		outb(&drout, filhdr.a_drsize);
	}
	if (sflag==0 || xflag==0) {
		outb(&sout, filhdr.a_syms);
		/* Create a buffer for the 4-byte string table size header.
		 * IMPORTANT: Use sizeof(int32_t), NOT sizeof(offset)!
		 * offset is off_t which is 64-bit on 64-bit systems, but
		 * a.out format requires 32-bit (4-byte) string table size. */
		outb(&strsizeout, sizeof(int32_t));
#ifdef DEBUG
		printf("[setupout] sout->b_off = 0x%lx, filhdr.a_syms = 0x%x\n",
		       (long)sout->b_off, filhdr.a_syms);
		printf("[setupout] strsizeout->b_off = 0x%lx, sizeof(off_t)=%zu, sizeof(int32_t)=%zu\n",
		       (long)strsizeout->b_off, sizeof(off_t), sizeof(int32_t));
#endif
		outb(&strout, 0);
	}
}

outb(bp, inc)
	register struct biobuf **bp;
{

	*bp = (struct biobuf *)malloc(sizeof (struct biobuf));
	if (*bp == 0)
		error(1, "ran out of memory (outb)");
	bopen(*bp, wroff);
	wroff += inc;
}

load2arg(acp)
char *acp;
{
	register char *cp;
	off_t loc;

	cp = acp;
	if (getfile(cp) == 0) {
		while (*cp)
			cp++;
		while (cp >= acp && *--cp != '/');
		mkfsym(++cp);
		load2(0L);
	} else {	/* scan archive members referenced */
		for (;;) {
			if (clibseg->li_used2 == clibseg->li_used) {
				if (clibseg->li_used < NROUT)
					error(1, "libseg botch");
				clibseg++;
			}
			loc = clibseg->li_first[clibseg->li_used2++];
			if (loc == -1)
				break;
			dseek(&text, loc, (long)sizeof(archdr));
			getarhdr();
			mkfsym(archdr.ar_name);
			load2(loc + (long)sizeof(archdr));
		}
	}
	close(infil);
}

load2(loc)
long loc;
{
	int size;
	register struct nlist *sp;
	register struct local *lp;
	register int symno, i;
	int type;

	readhdr(loc);
	if (!funding) {
		ctrel = torigin;
		cdrel += dorigin;
		cbrel += borigin;
	}
	/*
	 * Reread the symbol table, recording the numbering
	 * of symbols for fixing external references.
	 */
	for (i = 0; i < LHSIZ; i++)
		lochash[i] = 0;
	clocseg = locseg;
	clocseg->lo_used = 0;
	symno = -1;
	loc += N_TXTOFF(filhdr);
	dseek(&text, loc+filhdr.a_text+filhdr.a_data+
		filhdr.a_trsize+filhdr.a_drsize+filhdr.a_syms, STRTAB_HDR_SIZE);
	{
		/* String table size prefix is stored big-endian (target order) */
		unsigned char szbuf[STRTAB_HDR_SIZE];
		mget((char *)szbuf, STRTAB_HDR_SIZE, &text);
		size = (int)aout_be_get32(szbuf);
	}
	dseek(&text, loc+filhdr.a_text+filhdr.a_data+
		filhdr.a_trsize+filhdr.a_drsize+filhdr.a_syms+STRTAB_HDR_SIZE,
		size - STRTAB_HDR_SIZE);
	curstr = (char *)malloc(size);
	if (curstr == NULL)
		error(1, "out of space reading string table (pass 2)");
	memset(curstr, 0, STRTAB_HDR_SIZE);  /* Initialize first 4 bytes to zero */
	mget(curstr+STRTAB_HDR_SIZE, size-STRTAB_HDR_SIZE, &text);
	if (Zflag) {
		fprintf(stderr, "[DEBUG] load2: string table size=%d curstr=%p\n", size, curstr);
		fprintf(stderr, "[DEBUG] load2: mget read into curstr[4..], first 32 bytes hex:\n  ");
		int i;	/* declared here: the file is compiled as C89 (Makefile) */
		for (i = 4; i < 36 && i < size; i++) {
			fprintf(stderr, "%02x ", (unsigned char)curstr[i]);
			if ((i-3) % 16 == 0) fprintf(stderr, "\n  ");
		}
		fprintf(stderr, "\n");
		fprintf(stderr, "[DEBUG] load2: first strings: '%s' '%s' '%s'\n",
			curstr+STRTAB_HDR_SIZE,
			curstr+STRTAB_HDR_SIZE+strlen(curstr+STRTAB_HDR_SIZE)+1,
			curstr+STRTAB_HDR_SIZE+strlen(curstr+STRTAB_HDR_SIZE)+1+strlen(curstr+STRTAB_HDR_SIZE+strlen(curstr+STRTAB_HDR_SIZE)+1)+1);
	}
	dseek(&text, loc+filhdr.a_text+filhdr.a_data+
		filhdr.a_trsize+filhdr.a_drsize, filhdr.a_syms);
	while (text.size > 0) {
		struct nlist_ondisk disk_sym;
		unsigned char symbuf[AOUT_NLIST_DISK_SIZE];
		int32_t saved_strx;  /* Save n_strx before pointer conversion */
		symno++;
		mget((char *)symbuf, NLIST_SIZE, &text);
		aout_unpack_nlist(symbuf, &disk_sym);  /* big-endian on disk */
		nlist_from_disk(&disk_sym, &cursym);
		if (cursym.n_un.n_strx) {
			if (cursym.n_un.n_strx<sizeof(size) ||
			    cursym.n_un.n_strx>=size)
				error(1, "bad string table index (pass 2)");
			saved_strx = cursym.n_un.n_strx;
			/* Fix for assembler bug: n_strx values are 4 bytes too small
			 * because the assembler writes 4 extra null bytes at offset 4-7
			 * in the string table, but doesn't adjust n_strx values accordingly */
			cursym.n_un.n_name = curstr + cursym.n_un.n_strx;  /* n_strx is already correct offset! */
			if (Zflag && symno <= 10) {
				fprintf(stderr, "[DEBUG] load2 sym#%d: n_strx=%d, n_name=%p, string='%s'\n",
					symno, saved_strx, cursym.n_un.n_name, cursym.n_un.n_name);
			}
		}
/* inline expansion of symreloc() */
		switch (cursym.n_type & 017) {

		case N_TEXT:
		case N_EXT+N_TEXT:
			cursym.n_value += ctrel;
			break;
		case N_DATA:
		case N_EXT+N_DATA:
			cursym.n_value += cdrel;
			break;
		case N_BSS:
		case N_EXT+N_BSS:
			cursym.n_value += cbrel;
			break;
		case N_EXT+N_UNDF:
			break;
		default:
			if (cursym.n_type&N_EXT)
				cursym.n_type = N_EXT+N_ABS;
		}
/* end inline expansion of symreloc() */
		type = cursym.n_type;
		if (yflag && cursym.n_un.n_name)
			for (i = 0; i < yflag; i++)
				/* fast check for 2d character! */
				if (ytab[i][1] == cursym.n_un.n_name[1] &&
				    !strcmp(ytab[i], cursym.n_un.n_name)) {
					tracesym();
					break;
				}
		if ((type&N_EXT) == 0) {
			if (!sflag&&!xflag&&
			    (!Xflag||cursym.n_un.n_name[0]!='L'||type&N_STAB))
				symwrite(&cursym, sout);
			continue;
		}
		if (funding)
			continue;
		if ((sp = *lookup()) == 0) {
			fprintf(stderr, "[ERROR] Symbol not found: '%s' (n_strx was %d)\n",
				cursym.n_un.n_name ? cursym.n_un.n_name : "(null)", saved_strx);
			error(1, "internal error: symbol not found");
		}
		if (cursym.n_type == N_EXT+N_UNDF) {
			if (clocseg->lo_used == NSYMPR) {
				if (++clocseg == &locseg[NSEG])
					error(1, "local symbol overflow");
				clocseg->lo_used = 0;
			}
			if (clocseg->lo_first == 0) {
				clocseg->lo_first = (struct local *)
				    malloc(NSYMPR * sizeof (struct local));
				if (clocseg->lo_first == 0)
					error(1, "out of memory (clocseg)");
			}
			lp = &clocseg->lo_first[clocseg->lo_used++];
			lp->l_index = symno;
			lp->l_symbol = sp;
			lp->l_link = lochash[symno % LHSIZ];
#ifdef DEBUG
	printf("Local symbol lookup hash index = %x\n", lp);
#endif
			lochash[symno % LHSIZ] = lp;
			continue;
		}
		if (cursym.n_type & N_STAB)
			continue;
		if (cursym.n_type!=sp->n_type || cursym.n_value!=sp->n_value) {
			if (Zflag) {
				fprintf(stderr, "[DEBUG] Multiply defined: cursym.n_name=%p, sp->n_name=%p\n",
					cursym.n_un.n_name, sp->n_un.n_name);
				fprintf(stderr, "[DEBUG]   cursym name: '%s', sp name: '%s'\n",
					cursym.n_un.n_name, sp->n_un.n_name);
			}
			printf("%s: ", cursym.n_un.n_name);
			error(0, "multiply defined");
		}
	}
	if (funding)
		return;
	dseek(&text, loc, filhdr.a_text);
	dseek(&reloc, loc+filhdr.a_text+filhdr.a_data, filhdr.a_trsize);
	load2td(ctrel, torigin - textbase, tout, trout);
	dseek(&text, loc+filhdr.a_text, filhdr.a_data);
	dseek(&reloc, loc+filhdr.a_text+filhdr.a_data+filhdr.a_trsize,
	    filhdr.a_drsize);
	load2td(cdrel, dorigin - database, dout, drout);
	while (filhdr.a_data & (sizeof(long)-1)) {
		bputc(0, dout);
		filhdr.a_data++;
	}
	/* Record relocation offsets for map file generation */
	if (mflag) {
		struct obj_map *obj;
		for (obj = map_head; obj; obj = obj->next) {
			if (strcmp(obj->obj_filename, filname) == 0) {
				obj->text_reloc = ctrel;
				obj->data_reloc = cdrel;
				obj->bss_reloc = cbrel;
				break;
			}
		}
	}
	torigin += filhdr.a_text;
	dorigin += ld_round(filhdr.a_data, sizeof (long));
	borigin += ld_round(filhdr.a_bss, sizeof (long));
	/* Don't free(curstr) - string table must remain allocated! */
}

struct tynames {
	int	ty_value;
	char	*ty_name;
} tynames[] = {
	N_UNDF,	"undefined",
	N_ABS,	"absolute",
	N_TEXT,	"text",
	N_DATA,	"data",
	N_BSS,	"bss",
	N_COMM,	"common",
	0,	0,
};

tracesym()
{
	register struct tynames *tp;

	if (cursym.n_type & N_STAB)
		return;
	printf("%s", filname);
	if (archdr.ar_name[0])
		printf("(%s)", archdr.ar_name);
	printf(": ");
	if ((cursym.n_type&N_TYPE) == N_UNDF && cursym.n_value) {
		printf("definition of common %s size %d\n",
		    cursym.n_un.n_name, cursym.n_value);
		return;
	}
	for (tp = tynames; tp->ty_name; tp++)
		if (tp->ty_value == (cursym.n_type&N_TYPE))
			break;
	printf((cursym.n_type&N_TYPE) ? "definition of" : "reference to");
	if (cursym.n_type&N_EXT)
		printf(" external");
	if (tp->ty_name)
		printf(" %s", tp->ty_name);
	printf(" %s\n", cursym.n_un.n_name);
}

/*
 * This routine relocates the single text or data segment argument.
 * Offsets from external symbols are resolved by adding the value
 * of the external symbols.  Non-external reference are updated to account
 * for the relative motion of the segments (ctrel, cdrel, ...).  If
 * a relocation was pc-relative, then we update it to reflect the
 * change in the positioning of the segments by adding the displacement
 * of the referenced segment and subtracting the displacement of the
 * current segment (creloc).
 *
 * If we are saving the relocation information, then we increase
 * each relocation datum address by our base position in the new segment.
 */
load2td(creloc, position, b1, b2)
	long creloc, position;
	struct biobuf *b1, *b2;
{
	register struct nlist *sp;
	register struct local *lp;
	long tw;
	register struct relocation_info *rp, *rpend;
	struct relocation_info *relp;
	char *codep;
	register char *cp;
	long relsz, codesz;  /* Changed from int to long to match STREAM.size type */

	relsz = reloc.size;
	relp = (struct relocation_info *)malloc(relsz);
	codesz = text.size;
	fprintf(stderr, "[DEBUG] load2td: text.size=%ld, codesz=%ld, malloc size=%ld\n",
		text.size, codesz, codesz);
	codep = (char *)malloc(codesz);
	if (relp == 0 || codep == 0)
		error(1, "out of memory (load2td)");
	fprintf(stderr, "[DEBUG] load2td: allocated codep=%p, about to mget %ld bytes\n",
		codep, codesz);
	mget((char *)relp, relsz, &reloc);
	/* Relocations are stored big-endian on disk; unpack each in place */
	{
		long ri, nrel = relsz / AOUT_RELOC_DISK_SIZE;
		unsigned char *rawr = (unsigned char *)relp;
		for (ri = 0; ri < nrel; ri++) {
			struct relocation_info tmp;
			aout_unpack_reloc(rawr + ri * AOUT_RELOC_DISK_SIZE, &tmp);
			relp[ri] = tmp;
		}
	}
	rpend = &relp[relsz / sizeof (struct relocation_info)];
	fprintf(stderr, "[DEBUG] load2td: before final mget, text.size=%ld\n", text.size);
	mget(codep, codesz, &text);
	for (rp = relp; rp < rpend; rp++) {
		cp = codep + rp->r_address;
		/*
		 * Pick up previous value at location to be relocated.
		 */
		switch (rp->r_length) {

		case 0:		/* byte */
			tw = *cp;
#ifdef DEBUG
	printf ("rp->r_length (char)tw = %x \n", tw);
#endif
			break;

		case 1:		/* short */
			tw = getshrt(cp);	
#ifdef DEBUG
	printf ("rp->r_length (short) tw = %x \n", tw);
#endif
			break;

		case 2:		/* long */
			tw = getlong(cp);	
#ifdef DEBUG
	printf ("rp->r_length (long) tw = %x \n", tw);
#endif
			break;

		default:
			error(1, "load2td botch: bad length");
		}
		/*
		 * If relative to an external which is defined,
		 * resolve to a simpler kind of reference in the
		 * result file.  If the external is undefined, just
		 * convert the symbol number to the number of the
		 * symbol in the result file and leave it undefined.
		 */
		if (rp->r_extern) {

			int rpr_sym = rp->r_symbolnum;

			/*
			 * Search the hash table which maps local
			 * symbol numbers to symbol tables entries
			 * in the new a.out file.
			 */
			lp = lochash[rpr_sym % LHSIZ];
#ifdef DEBUG
	printf("Pass2: local symbol search entry = %x and rpr_sym = %x\n", lp, rpr_sym);
#endif
			while (lp->l_index != rpr_sym) {
				lp = lp->l_link;
				if (lp == 0)
					error(1, "local symbol botch");
			}
			sp = lp->l_symbol;
			if (sp->n_type == N_EXT+N_UNDF)
				rp->r_symbolnum = nsym+symx(sp);
			else {
				rp->r_symbolnum = sp->n_type & N_TYPE;
				tw += sp->n_value;
				rp->r_extern = 0;
			}
		} else switch (rp->r_symbolnum & N_TYPE) {
		/*
		 * Relocation is relative to the loaded position
		 * of another segment.  Update by the change in position
		 * of that segment.
		 */
		case N_TEXT:
			tw += ctrel;
#ifdef DEBUG
	printf ("rp->r_symbolnum (N_TEXT) tw = %x \n", tw);
#endif
			break;
		case N_DATA:
			tw += cdrel;
#ifdef DEBUG
	printf ("rp->r_symbolnum (N_DATA) tw = %x \n", tw);
#endif
			break;
		case N_BSS:
			tw += cbrel;
#ifdef DEBUG
	printf ("rp->r_symbolnum (N_BSS) tw = %x \n", tw);
#endif
			break;
		case N_ABS:
			break;
		default:
			error(1, "relocation format botch (symbol type))");
		}
		/*
		 * Relocation is pc relative, so decrease the relocation
		 * by the amount the current segment is displaced.
		 * (E.g if we are a relative reference to a text location
		 * from data space, we added the increase in the text address
		 * above, and subtract the increase in our (data) address
		 * here, leaving the net change the relative change in the
		 * positioning of our text and data segments.)
		 */
		if (rp->r_pcrel)
			tw -= creloc;
		/*
		 * Put the value back in the segment,
		 * while checking for overflow.
		 */
		switch (rp->r_length) {

		case 0:		/* byte */
			if (tw < -128 || tw > 127)
				error(0, "byte displacement overflow");
			*cp = tw;
#ifdef DEBUG
	printf ("rp->r_length (char 1)tw = %x \n", tw);
#endif
			break;
		case 1:		/* word */
			if (tw < -32768 || tw > 32767)
				error(0, "word displacement overflow");
			putshrt(cp, tw);	
#ifdef DEBUG
	printf ("rp->r_length(short 1) tw = %x \n", tw);
#endif
			break;
		case 2:		/* long */
			putlong(cp, tw);
#ifdef DEBUG
	printf ("rp->r_length (long) tw = %x \n", tw);
#endif
			break;
		}
		/*
		 * If we are saving relocation information,
		 * we must convert the address in the segment from
		 * the old .o file into an address in the segment in
		 * the new a.out, by adding the position of our
		 * segment in the new larger segment.
		 */
		if (rflag)
			rp->r_address += position;
	}
	bwrite(codep, codesz, b1);
	if (rflag) {
		/* Re-serialize relocations big-endian before writing them out */
		long ri, nrel = relsz / AOUT_RELOC_DISK_SIZE;
		unsigned char *rawr = (unsigned char *)relp;
		for (ri = 0; ri < nrel; ri++) {
			unsigned char tmp[AOUT_RELOC_DISK_SIZE];
			aout_pack_reloc(tmp, &relp[ri]);
			memcpy(rawr + ri * AOUT_RELOC_DISK_SIZE, tmp, AOUT_RELOC_DISK_SIZE);
		}
		bwrite(relp, relsz, b2);
	}
	free((char *)relp);
	free(codep);
}

/*
 * Load map file (.map) corresponding to an object file (.o)
 * Map file format: source_file:line -> address (octal)
 * Stores map entries in memory for later relocation and output
 */
void
load_map_file(obj_filename)
	char *obj_filename;
{
	char map_filename[1024];
	FILE *map_fp;
	struct obj_map *obj_map;
	char line[2048];
	char source_file[1024];
	int line_num;
	unsigned int addr;
	struct map_entry *entry;
	char *dot;

	/* Construct .map filename from .o filename */
	strncpy(map_filename, obj_filename, sizeof(map_filename) - 1);
	map_filename[sizeof(map_filename) - 1] = '\0';

	/* Replace .o extension with .map */
	dot = strrchr(map_filename, '.');
	if (dot && strcmp(dot, ".o") == 0) {
		strcpy(dot, ".map");
	} else {
		/* No .o extension, just append .map */
		strcat(map_filename, ".map");
	}

	/* Try to open map file (silently skip if not found) */
	map_fp = fopen(map_filename, "r");
	if (!map_fp)
		return;

	/* Create obj_map structure */
	obj_map = (struct obj_map *)malloc(sizeof(struct obj_map));
	if (!obj_map) {
		fclose(map_fp);
		error(1, "ran out of memory (obj_map)");
	}
	obj_map->obj_filename = savestr(obj_filename);
	obj_map->entries = NULL;
	obj_map->text_reloc = 0;
	obj_map->data_reloc = 0;
	obj_map->bss_reloc = 0;
	obj_map->next = map_head;
	map_head = obj_map;

	/* Parse map file lines: "filename:line (SEG) -> address  # segment_name - label_name" */
	while (fgets(line, sizeof(line), map_fp)) {
		char segment_char = 'T';  /* Default to TEXT for old format compatibility */
		char seg_buf[10];
		char *label_start = NULL;
		char label_buf[256];

		/* Skip comment lines */
		if (line[0] == ';')
			continue;

		/* Try new format first: filename:line (SEG) -> address (octal) */
		if (sscanf(line, "%1023[^:]:%d (%9[^)]) -> %o",
		           source_file, &line_num, seg_buf, &addr) == 4) {
			/* Extract segment character */
			if (seg_buf[0] == 'T' || seg_buf[0] == 'D' || seg_buf[0] == 'B')
				segment_char = seg_buf[0];
		}
		/* Try old format: filename:line -> address (octal) */
		else if (sscanf(line, "%1023[^:]:%d -> %o",
		                source_file, &line_num, &addr) == 3) {
			/* Default to TEXT for backward compatibility */
			segment_char = 'T';
		}
		else {
			/* Line doesn't match either format, skip it */
			continue;
		}

		/* Parse label from comment if present: "# segment_name - label_name" */
		label_buf[0] = '\0';
		label_start = strchr(line, '#');
		if (label_start) {
			char *dash = strchr(label_start, '-');
			if (dash) {
				/* Skip the dash and whitespace to get to label */
				dash++;
				while (*dash == ' ' || *dash == '\t')
					dash++;
				/* Copy label name, trimming trailing whitespace/newline */
				int i = 0;
				while (dash[i] && dash[i] != '\n' && dash[i] != '\r' && i < 255) {
					label_buf[i] = dash[i];
					i++;
				}
				/* Trim trailing spaces */
				while (i > 0 && (label_buf[i-1] == ' ' || label_buf[i-1] == '\t'))
					i--;
				label_buf[i] = '\0';
			}
		}

		/* Allocate and add entry */
		entry = (struct map_entry *)malloc(sizeof(struct map_entry));
		if (!entry) {
			fclose(map_fp);
			error(1, "ran out of memory (map_entry)");
		}
		entry->source_file = savestr(source_file);
		entry->line_number = line_num;
		entry->address = addr;
		entry->segment = segment_char;
		entry->label = (label_buf[0] != '\0') ? savestr(label_buf) : NULL;
		entry->next = obj_map->entries;
		obj_map->entries = entry;
	}

	fclose(map_fp);
}

/*
 * Write final map file with relocated addresses
 * Combines and relocates all object file map entries
 */
void
write_final_map(exe_filename)
	char *exe_filename;
{
	char map_filename[1024];
	FILE *map_fp;
	struct obj_map *obj;
	struct map_entry *entry;
	unsigned int final_addr;

	/* Create output map filename: a.out -> a.out.map */
	snprintf(map_filename, sizeof(map_filename), "%s.map", exe_filename);
	map_fp = fopen(map_filename, "w");
	if (!map_fp) {
		error(0, "cannot create map file");
		return;
	}

	/* Write header */
	fprintf(map_fp, "; Final map file for %s\n", exe_filename);
	fprintf(map_fp, "; Format: filename:line (SEG) -> address (octal)  # segment_name\n");
	if (mdflag)
		fprintf(map_fp, "; TEXT and DATA segment entries included (-md flag)\n");
	else
		fprintf(map_fp, "; Only TEXT segment entries (executable code) included\n");
	fprintf(map_fp, ";\n");

	/* Process each object file's map data */
	for (obj = map_head; obj; obj = obj->next) {
		for (entry = obj->entries; entry; entry = entry->next) {
			const char *seg_name;

			/* Skip DATA and BSS entries unless -md flag is set */
			if (entry->segment == 'D' || entry->segment == 'B') {
				if (!mdflag)
					continue;  /* Default: skip DATA/BSS */
				seg_name = (entry->segment == 'D') ? "DATA" : "BSS";
				/* Apply correct relocation based on segment */
				final_addr = entry->address +
				            ((entry->segment == 'D') ? obj->data_reloc : obj->bss_reloc);
			} else {  /* TEXT */
				seg_name = "TEXT";
				final_addr = entry->address + obj->text_reloc;
			}

			/* Output with label if available */
			if (entry->label && entry->label[0] != '\0') {
				fprintf(map_fp, "%s:%d (%c) -> %06o  # %s - %s\n",
				        entry->source_file,
				        entry->line_number,
				        entry->segment,
				        final_addr,
				        seg_name,
				        entry->label);
			} else {
				fprintf(map_fp, "%s:%d (%c) -> %06o  # %s\n",
				        entry->source_file,
				        entry->line_number,
				        entry->segment,
				        final_addr,
				        seg_name);
			}
		}
	}

	fclose(map_fp);
}

finishout()
{
	register int i;
	int nsymt;
	int32_t strtab_size;

	if (sflag==0) {
		nsymt = symx(nextsym);
		for (i = 0; i < nsymt; i++)
			symwrite(xsym(i), sout);

		/* FIX: Write string table size to the strsizeout buffer.
		 * The file layout is:
		 *   [Symbol table] [4-byte string table size] [String table content]
		 * sout covers the symbol table, strsizeout covers the 4-byte size header,
		 * and strout covers the string table content.
		 * The size header must be the total size of the string table including itself. */
		strtab_size = (int32_t)offset;
#ifdef DEBUG
		printf("[finishout] Writing string table size = %d (0x%x) to strsizeout at offset 0x%lx\n",
		       strtab_size, strtab_size, (long)strsizeout->b_off);
#endif
		{
			/* String table size prefix is stored big-endian (target order) */
			unsigned char szbuf[4];
			aout_be_put32(szbuf, (uint32_t)strtab_size);
			bwrite((char *)szbuf, 4, strsizeout);
		}
	}
	if (!ofilfnd) {
		unlink("a.out");
		if (link("l.out", "a.out") < 0)
			error(1, "cannot move l.out to a.out");
		ofilename = "a.out";
	}
	/* Generate final map file if -m flag was set */
	if (mflag)
		write_final_map(ofilename);
	delarg = errlev;
#ifdef DEBUG
	printf("Final value of text origin = %x\n", torigin);
	printf("Final value of data origin = %x\n", dorigin);
#endif
	delexit();
}

mkfsym(s)
char *s;
{

	if (sflag || xflag)
		return;
	cursym.n_un.n_name = s;
	cursym.n_type = N_TEXT;
	cursym.n_value = torigin;
	symwrite(&cursym, sout);
}

getarhdr()
{
	register char *cp;

	mget((char *)&archdr, sizeof archdr, &text);
	for (cp=archdr.ar_name; cp<&archdr.ar_name[sizeof(archdr.ar_name)];)
		if (*cp++ == ' ') {
			cp[-1] = 0;
			return;
		}
}

mget(loc, n, sp)
register STREAM *sp;
register char *loc;
long n;  /* MUST be long to match STREAM.size and avoid truncation on 64-bit */
{
	register char *p;
	register long take;  /* Changed from int to long to match n */

top:
	if (n == 0)
		return;
	if (sp->size && sp->nibuf) {
		p = sp->ptr;
		take = sp->size;
		if (take > sp->nibuf)
			take = sp->nibuf;
		if (take > n)
			take = n;
		n -= take;
		sp->size -= take;
		sp->nibuf -= take;
		sp->pos += take;
		do
			*loc++ = *p++;
		while (--take > 0);
		sp->ptr = p;
		goto top;
	}
	if (n > BUFSIZ) {
		take = n - n % BLKSIZE;
		lseek(infil, (sp->bno+1)*BLKSIZE, 0);
		if (take > sp->size || read(infil, loc, take) != take)
			error(1, "premature EOF");
		loc += take;
		n -= take;
		sp->size -= take;
		sp->pos += take;
		dseek(sp, (sp->bno+1+take/BLKSIZE)*BLKSIZE, -1);
		goto top;
	}
	*loc++ = get(sp);
	--n;
	goto top;
}

symwrite(sp, bp)
	struct nlist *sp;
	struct biobuf *bp;
{
	register int len;
	register char *str;
	struct nlist_ondisk disk_sym;

	str = sp->n_un.n_name;
	if (str) {
		sp->n_un.n_strx = offset;
		len = strlen(str) + 1;
		bwrite(str, len, strout);
		offset += len;
	}
	nlist_to_disk(sp, &disk_sym);
	/* Serialize the symbol big-endian (ND-500 target byte order) */
	{
		unsigned char symbuf[AOUT_NLIST_DISK_SIZE];
		aout_pack_nlist(symbuf, &disk_sym);
		bwrite((char *)symbuf, AOUT_NLIST_DISK_SIZE, bp);
	}
	sp->n_un.n_name = str;
}

dseek(sp, loc, s)
register STREAM *sp;
long loc, s;
{
	register PAGE *p;
	register b, o;
	int n;

	b = loc>>BLKSHIFT;
	o = loc&BLKMASK;
	if (o&01)
		fprintf(stderr, "warning: odd offset\n");
	--sp->pno->nuser;
	if ((p = &page[0])->bno!=b && (p = &page[1])->bno!=b)
		if (p->nuser==0 || (p = &page[0])->nuser==0) {
			if (page[0].nuser==0 && page[1].nuser==0)
				if (page[0].bno < page[1].bno)
					p = &page[0];
			p->bno = b;
			lseek(infil, loc & ~(long)BLKMASK, 0);
			if ((n = read(infil, p->buff, sizeof(p->buff))) < 0)
				n = 0;
			p->nibuf = n;
	} else
		error(1, "botch: no pages");
	++p->nuser;
	sp->bno = b;
	sp->pno = p;
	if (s != -1) {sp->size = s; sp->pos = 0;}
	sp->ptr = (char *)(p->buff + o);
	if ((sp->nibuf = p->nibuf-o) <= 0)
		sp->size = 0;
}

char
get(asp)
STREAM *asp;
{
	register STREAM *sp;

	sp = asp;
	if ((sp->nibuf -= sizeof(char)) < 0) {
		dseek(sp, ((long)(sp->bno+1)<<BLKSHIFT), (long)-1);
		sp->nibuf -= sizeof(char);
	}
	if ((sp->size -= sizeof(char)) <= 0) {
		if (sp->size < 0)
			error(1, "premature EOF");
		++fpage.nuser;
		--sp->pno->nuser;
		sp->pno = (PAGE *) &fpage;
	}
	sp->pos += sizeof(char);
	return(*sp->ptr++);
}

getfile(acp)
char *acp;
{
	register char *cp;
	register int c;
	char arcmag[SARMAG+1];
	register char *ext = ".a";
	struct stat stb;

	cp = acp; 
	infil = -1;
	archdr.ar_name[0] = '\0';
	filname = cp;
	if (cp[0]=='-' && cp[1]=='l') {
		char *locfilname = "/usr/local/lib/libxxxxxxxxxxxxxxx";
		if(cp[2] == '\0')
			cp = "-la";
		filname = "/usr/lib/libxxxxxxxxxxxxxxx";
		for(c=0; cp[c+2]; c++) {
			filname[c+12] = cp[c+2];
			locfilname[c+18] = cp[c+2];
		}
		filname[c+12] = locfilname[c+18] = '.';
		filname[c+13] = locfilname[c+19] = 'a';
		filname[c+14] = locfilname[c+20] = '\0';
		if ((infil = open(filname+4, 0)) >= 0) {
			filname += 4;
		} else if ((infil = open(filname, 0)) < 0) {
			filname = locfilname;
		}
/*
		char *locfilname = LOCFILNM;			
		if(cp[2] == '\0')
			cp = "-la";
		cp += 2;	
		filname = FILNM;			
		*(filname + lib_len) = '\0';
		*(locfilname + lib_loc) = '\0';	
		strcat(filname, cp);
		strcat(filname, ext);
		strcat(locfilname, cp);
		strcat(locfilname, ext); */
		if( (infil = open(filname+4, 0)) >= 0 ){
			filname+=4;
		} else if ( (infil = open(filname, 0)) < 0) {
			filname = locfilname;	
		}			
	}
	if (infil == -1 && (infil = open(filname, 0)) < 0)
		error(1, "cannot open");
	page[0].bno = page[1].bno = -1;
	page[0].nuser = page[1].nuser = 0;
	text.pno = reloc.pno = (PAGE *) &fpage;
	text.ptr = reloc.ptr = (char *)0;
	text.nibuf = reloc.nibuf = 0;
	fpage.nuser = 2;
	dseek(&text, 0L, SARMAG);
	if (text.size <= 0)
		error(1, "premature EOF");
	mget((char *)arcmag, SARMAG, &text);
	arcmag[SARMAG] = 0;
	if (strcmp(arcmag, ARMAG))
		return (0);
	dseek(&text, SARMAG, sizeof archdr);
	if(text.size <= 0)
		return (1);
	getarhdr();
	if (strncmp(archdr.ar_name, "__.SYMDEF", sizeof(archdr.ar_name)) != 0)
		return (1);
	fstat(infil, &stb);
	return (stb.st_mtime > atol(archdr.ar_date) ? 3 : 2);
}

struct nlist **
lookup()
{
	register int sh; 
	register struct nlist **hp;
	register char *cp, *cp1;
	register struct symseg *gp;
	register int i;

	sh = 0;
	for (cp = cursym.n_un.n_name; *cp;)
		sh = (sh<<1) + *cp++;
	sh = (sh & 0x7fffffff) % HSIZE;
	if (Zflag && cursym.n_un.n_name) {
		fprintf(stderr, "[DEBUG lookup] Looking for: '%s' (ptr=%p, hash=%d)\n",
			cursym.n_un.n_name, cursym.n_un.n_name, sh);
	}
	for (gp = symseg; gp < &symseg[NSEG]; gp++) {
		if (gp->sy_first == 0) {
			gp->sy_first = (struct nlist *)
			    calloc(NSYM, sizeof (struct nlist));
			gp->sy_hfirst = (struct nlist **)
			    calloc(HSIZE, sizeof (struct nlist *));
			if (gp->sy_first == 0 || gp->sy_hfirst == 0)
				error(1, "ran out of space for symbol table");
			gp->sy_last = gp->sy_first + NSYM;
			gp->sy_hlast = gp->sy_hfirst + HSIZE;
		}
		if (gp > csymseg)
			csymseg = gp;
		hp = gp->sy_hfirst + sh;
		i = 1;
		do {
			if (*hp == 0) {
				if (gp->sy_used == NSYM)
					break;
				if (Zflag && cursym.n_un.n_name) {
					fprintf(stderr, "[DEBUG lookup] Not found, returning empty slot\n");
				}
				return (hp);
			}
			cp1 = (*hp)->n_un.n_name;
			if (Zflag && cursym.n_un.n_name && strncmp(cursym.n_un.n_name, "_m", 2) == 0) {
				fprintf(stderr, "[DEBUG lookup] Comparing with: '%s' (ptr=%p)\n",
					cp1 ? cp1 : "(null)", cp1);
			}
			for (cp = cursym.n_un.n_name; *cp == *cp1++;)
				if (*cp++ == 0)
					return (hp);
			hp += i;
			i += 2;
			if (hp >= gp->sy_hlast)
				hp -= HSIZE;
		} while (i < HSIZE);
		if (i > HSIZE)
			error(1, "hash table botch");
	}
	error(1, "symbol table overflow");
	/*NOTREACHED*/
}

symfree(saved)
	struct nlist *saved;
{
	register struct symseg *gp;
	register struct nlist *sp;

	for (gp = csymseg; gp >= symseg; gp--, csymseg--) {
		sp = gp->sy_first + gp->sy_used;
		if (sp == saved) {
			nextsym = sp;
			return;
		}
		for (sp--; sp >= gp->sy_first; sp--) {
			gp->sy_hfirst[sp->n_hash] = 0;
			gp->sy_used--;
			if (sp == saved) {
				nextsym = sp;
				return;
			}
		}
	}
	if (saved == 0)
		return;
	error(1, "symfree botch");
}

struct nlist **
slookup(s)
	char *s;
{

	cursym.n_un.n_name = s;
	cursym.n_type = N_EXT+N_UNDF;
	cursym.n_value = 0;
	return (lookup());
}

enter(hp)
register struct nlist **hp;
{
	register struct nlist *sp;

	if (*hp==0) {
		if (hp < csymseg->sy_hfirst || hp >= csymseg->sy_hlast)
			error(1, "enter botch");
		*hp = lastsym = sp = csymseg->sy_first + csymseg->sy_used;
		csymseg->sy_used++;
		sp->n_un.n_name = cursym.n_un.n_name;
		sp->n_type = cursym.n_type;
		sp->n_hash = hp - csymseg->sy_hfirst;
		sp->n_value = cursym.n_value;
		nextsym = lastsym + 1;
		return(1);
	} else {
		lastsym = *hp;
		return(0);
	}
}

symx(sp)
	struct nlist *sp;
{
	register struct symseg *gp;

	if (sp == 0)
		return (0);
	for (gp = csymseg; gp >= symseg; gp--)
		/* <= is sloppy so nextsym will always work */
		if (sp >= gp->sy_first && sp <= gp->sy_last)
			return ((gp - symseg) * NSYM + sp - gp->sy_first);
	error(1, "symx botch");
	/*NOTREACHED*/
}

symreloc()
{
	if(funding) return;
	switch (cursym.n_type & 017) {

	case N_TEXT:
	case N_EXT+N_TEXT:
		cursym.n_value += ctrel;
#ifdef DEBUG
	printf ("ctrel for N_EXT+N_TEXT = %x \n", ctrel);
	printf ("cursym.n_value for N_EXT+N_TEXT = %x \n", cursym.n_value);
#endif
		return;

	case N_DATA:
	case N_EXT+N_DATA:
		cursym.n_value += cdrel;
#ifdef DEBUG
	printf ("cdrel for N_EXT+N_DATA = %x \n", cdrel);
	printf ("cursym.n_value for N_EXT+N_DATA = %x \n", cursym.n_value);
#endif
		return;

	case N_BSS:
	case N_EXT+N_BSS:
		cursym.n_value += cbrel;
#ifdef DEBUG
	printf ("cbrel for N_EXT+N_BSS = %x \n", cbrel);
	printf ("cursym.n_value for N_EXT+N_BSS = %x \n", cursym.n_value);
#endif
		return;

	case N_EXT+N_UNDF:
		return;

	default:
		if (cursym.n_type&N_EXT)
			cursym.n_type = N_EXT+N_ABS;
		return;
	}
}

error(n, s)
char *s;
{

	if (errlev==0)
		printf("ld: ");	
	if (filname) {
		printf("%s", filname);
		if (n != -1 && archdr.ar_name[0])
			printf("(%s)", archdr.ar_name);
		printf(": ");
	}
	printf("%s\n", s);
	if (n == -1)
		return;
	if (n)
		delexit();
	errlev = 2;
}

readhdr(loc)
off_t loc;
{

	{
		/* The a.out header is stored big-endian (ND-500 target order) */
		unsigned char hdrbuf[AOUT_EXEC_DISK_SIZE];
		dseek(&text, loc, (long)AOUT_EXEC_DISK_SIZE);
		mget((char *)hdrbuf, AOUT_EXEC_DISK_SIZE, &text);
		aout_unpack_exec(hdrbuf, &filhdr);
	}
	if (N_BADMAG(filhdr)){
		if (filhdr.a_magic == OARMAG)
			error(1, "old archive");
		error(1, "bad magic number");
	}
	if (filhdr.a_text&01 || filhdr.a_data&01)
		fprintf(stderr, "warning: text/data segment size is odd\n");
	if (filhdr.a_magic == IMAGIC || filhdr.a_magic == ZMAGIC) {
/*		cdrel = -round(filhdr.a_text, pagesize);	*/
		cdrel = 0;
		cbrel = cdrel - filhdr.a_data;		
#ifdef DEBUG
	printf ("IMAGIC or ZMAGIC \n");
	printf ("cbrel for read_header = %x \n", cbrel);
	printf ("cdrel for read_header = %x \n", cdrel);
#endif
	} else if (filhdr.a_magic == OMAGIC) {
		fprintf(stderr, "warning: File %s impure format\n", filname);
		cdrel = -filhdr.a_text;
		cbrel = cdrel - filhdr.a_data;
#ifdef DEBUG
	printf ("OMAGIC \n");
	printf ("cbrel for read_header = %x \n", cbrel);
	printf ("cdrel for read_header = %x \n", cdrel);
#endif
	} else
		error(1, "bad format");
}

ld_round(v, r)
	int v;
	u_long r;
{

	r--;
	v += r;
	v &= ~(long)r;
	return(v);
}

#define	NSAVETAB	8192
char	*savetab;
int	saveleft;

char *
savestr(cp)
	register char *cp;
{
	register int len;

	len = strlen(cp) + 1;
	if (len > saveleft) {
		saveleft = NSAVETAB;
		if (len > saveleft)
			saveleft = len;
		savetab = (char *)malloc(saveleft);
		if (savetab == 0)
			error(1, "ran out of memory (savestr)");
	}
	strncpy(savetab, cp, len);
	cp = savetab;
	savetab += len;
	saveleft -= len;
	return (cp);
}

bopen(bp, off)
	struct biobuf *bp;
{

	bp->b_ptr = bp->b_buf;
	bp->b_nleft = BUFSIZ - off % BUFSIZ;
	bp->b_off = off;
	bp->b_link = biobufs;
	biobufs = bp;
}

int	bwrerror;

bwrite(p, cnt, bp)
	register char *p;
	register int cnt;
	register struct biobuf *bp;
{
	register int put;
	register char *to;
	int	i;

top:
	if (cnt == 0)
		return;
	if (bp->b_nleft) {
		put = bp->b_nleft;
		if (put > cnt)
			put = cnt;
		bp->b_nleft -= put;
		to = bp->b_ptr;
	/*	asm("movc3 r8,(r11),(r7)");	*/
		for(i = 0; i < put; i++)	/* Only valid for bleasdale */
			*(to++) = *(p++);

		bp->b_ptr += put;
	/*	p += put;			*/
		cnt -= put;
		goto top;
	}
	if (cnt >= BUFSIZ) {
		if (bp->b_ptr != bp->b_buf)
			bflush1(bp);
		put = cnt - cnt % BUFSIZ;
		if (boffset != bp->b_off)
			lseek(biofd, bp->b_off, 0);
		if (write(biofd, p, put) != put) {
			bwrerror = 1;
			error(1, "output write error");
		}
		bp->b_off += put;
		boffset = bp->b_off;
		p += put;
		cnt -= put;
		goto top;
	}
	bflush1(bp);
	goto top;
}

bflush()
{
	register struct biobuf *bp;

	if (bwrerror)
		return;
	for (bp = biobufs; bp; bp = bp->b_link)
		bflush1(bp);
}

bflush1(bp)
	register struct biobuf *bp;
{
	register int cnt = bp->b_ptr - bp->b_buf;

	if (cnt == 0)
		return;
#ifdef DEBUG
	/* Check if this is the strsizeout buffer */
	if (bp == strsizeout) {
		printf("[bflush1] Flushing strsizeout: bp->b_off=0x%lx, cnt=%d, writing from b_buf\n",
		       (long)bp->b_off, cnt);
		printf("[bflush1] First 4 bytes: %02x %02x %02x %02x\n",
		       (unsigned char)bp->b_buf[0], (unsigned char)bp->b_buf[1],
		       (unsigned char)bp->b_buf[2], (unsigned char)bp->b_buf[3]);
	}
#endif
	if (boffset != bp->b_off)
		lseek(biofd, bp->b_off, 0);
	if (write(biofd, bp->b_buf, cnt) != cnt) {
		bwrerror = 1;
		error(1, "output write error");
	}
	bp->b_off += cnt;
	boffset = bp->b_off;
	bp->b_ptr = bp->b_buf;
	bp->b_nleft = BUFSIZ;
}

bflushc(bp, c)
	register struct biobuf *bp;
{

	bflush1(bp);
	bputc(c, bp);
}

/*
 * getlong(cp) returns the long at cp, cp
 * may be odd
 */

long
getlong(cp)
	char *cp;
{
	register int i;
	register unsigned long tw = 0;
	unsigned long junk;

	for(i=0; i<4; i++){
		junk = (unsigned long)(*(cp+i))&0xFF;	/* get a byte */
#ifdef DEBUG
		printf("%lx\n",junk);
#endif
		tw = (tw << 8) | junk;
	}

	return((long)tw);
}

/*
 * putlong(cp, tw) puts the long value tw into cp,
 * this code is horrible
 */

putlong(cp, tw)
	char *cp;
	long tw;
{
	int i, j;

	for(i=0, j=3; i<4; i++, j--){
		*(cp+i) = (unsigned char)((tw >> (8*j)) & 0xff);
	}
}

/*
 * getshrt(cp) returns the short at cp, cp
 * may be odd
 */

short
getshrt(cp)
	char *cp;
{
	register int i;
	register unsigned int tw = 0;
	unsigned char junk;

	for(i=0; i<2; i++){
		junk = *(cp+i);				/* get a byte */
		tw = (tw << 8) | (unsigned long)junk;
	}

	return((short)tw);
}

/*
 * putshrt(cp, tw) puts the short value tw into cp,
 * this code is horrible
 */

putshrt(cp, tw)
	char *cp;
	long tw;
{
	int i, j;

	for(i=0, j=1; i<2; i++, j--){
		*(cp+i) = (unsigned char)((tw >> (8*j)) & 0xff);
	}
}
