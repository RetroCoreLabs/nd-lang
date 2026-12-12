/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		Logica:	1.2
 *		UCB:	4.4
 *
 *	Ported to pcc-nd500 toolchain
 */

#ifndef	lint
static char *sccsid __attribute__((unused)) = "@(#) nd500-symorder.c 3.1 87/12/15 (ported)\n";
#endif	/* lint */

/*
 * nd500-symorder - reorder symbol table
 *
 * Reorders symbols in ND-500 a.out executable files according to
 * a specified order list. Used in kernel builds to optimize debugger
 * and profiler performance.
 *
 * Usage: nd500-symorder orderlist file
 *   orderlist - text file with symbol names (one per line)
 *   file      - target a.out executable (modified in-place)
 */

/*
 * jeb 26-02-85
 * 	- patched sort algorithm so that it works
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "nd500/a.out.h"

#define SPACE 100

/* Function prototypes */
static char *savestr(const char *cp);
static void show_usage(const char *progname);

/* Global state */
struct nlist order[SPACE];
struct nlist_ondisk nl1, nl2;	/* on-disk symbol records (12 bytes, big-endian) */
struct exec exec;
FILE *strf;
off_t sa, ss;
struct stat stb;
int nsym = 0;
int symfound = 0;
char asym[BUFSIZ];

int
main(int argc, char *argv[])
{
	register struct nlist *p;
	register FILE *f;
	register int na, i, j;
	int maxlen;
	int n, o;

	/* Parse command-line arguments */
	if (argc > 1 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
		show_usage(argv[0]);
		exit(0);
	}

	if (argc != 3) {
		fprintf(stderr, "Usage: %s orderlist file\n", argv[0]);
		fprintf(stderr, "Try '%s --help' for more information.\n", argv[0]);
		exit(1);
	}

	/* Read order list file */
	if ((f = fopen(argv[1], "r")) == NULL) {
		perror(argv[1]);
		exit(1);
	}

	maxlen = 0;
	for (p = order; fgets(asym, sizeof asym, f) != NULL; p++, nsym++) {
		/* Strip trailing newline */
		for (i = 0; asym[i] && asym[i] != '\n'; i++)
			continue;
		if (asym[i] == '\n')
			asym[i] = 0;

		p->n_un.n_name = savestr(asym);
		if (maxlen < (int)strlen(p->n_un.n_name))
			maxlen = strlen(p->n_un.n_name);
	}
	fclose(f);

	/* Open target a.out file for reading */
	if ((f = fopen(argv[2], "r")) == NULL) {
		perror(argv[2]);
		exit(1);
	}

	/* Open separate string table file handle */
	if ((strf = fopen(argv[2], "r")) == NULL) {
		perror(argv[2]);
		exit(1);
	}

	/* Open for writing (will modify in-place) */
	if ((o = open(argv[2], O_RDWR)) < 0) {
		perror(argv[2]);
		exit(1);
	}

	/* Read and validate a.out header (stored big-endian, target order) */
	{
		unsigned char hdrbuf[AOUT_EXEC_DISK_SIZE];
		if (fread(hdrbuf, AOUT_EXEC_DISK_SIZE, 1, f) != 1) {
			fprintf(stderr, "nd500-symorder: %s: bad format\n", argv[2]);
			exit(1);
		}
		aout_unpack_exec(hdrbuf, &exec);
	}
	if (N_BADMAG(exec)) {
		fprintf(stderr, "nd500-symorder: %s: bad format\n", argv[2]);
		exit(1);
	}

	if (exec.a_syms == 0) {
		fprintf(stderr, "nd500-symorder: %s is stripped\n", argv[2]);
		exit(1);
	}

	fstat(fileno(f), &stb);
	if (stb.st_size < (off_t)(N_STROFF(exec) + sizeof(off_t))) {
		fprintf(stderr, "nd500-symorder: %s is in old format or truncated\n", argv[2]);
		exit(1);
	}

	/* Calculate symbol and string table offsets */
	sa = N_SYMOFF(exec);
	na = sa;
	ss = sa + exec.a_syms;
	fseek(f, sa, 0);
	n = exec.a_syms;

	/* Main reordering loop */
repeat:
	while (n && symfound < nsym) {
		/* Read symbol table entry (12-byte big-endian on-disk record) */
		{
			unsigned char symbuf[AOUT_NLIST_DISK_SIZE];
			if (fread(symbuf, AOUT_NLIST_DISK_SIZE, 1, f) != 1) {
				fprintf(stderr, "nd500-symorder: short file ");
				perror(argv[2]);
				exit(1);
			}
			aout_unpack_nlist(symbuf, &nl1);
		}
		na += AOUT_NLIST_DISK_SIZE;
		n -= AOUT_NLIST_DISK_SIZE;

		/* Skip undefined symbols and STAB debug symbols */
		if (nl1.n_strx == 0 || nl1.n_type & N_STAB)
			continue;

		/* Read symbol name from string table */
		fseek(strf, ss + nl1.n_strx, 0);
		if (fread(asym, maxlen + 1, 1, strf) != 1) {
			/* Don't fail on partial read at end of string table */
			asym[0] = 0;
		}

		/* Search for match in order list */
		for (j = 0; j < nsym; j++) {
			/* Compare symbol names character by character */
			for (i = 0; asym[i]; i++)
				if (asym[i] != order[j].n_un.n_name[i])
					goto cont;

			/* Check for full match (null terminator) */
			if (order[j].n_un.n_name[i])
				goto cont;

			/* Skip if already found */
			if (order[j].n_value)
				goto cont;

			/* Mark as found and swap with desired position */
			order[j].n_value = 1;
			symfound++;

			/* Calculate target position for this symbol */
			i = (sa + (j * AOUT_NLIST_DISK_SIZE));

			/* Read symbol currently at target position */
			fseek(f, i, 0);
			{
				unsigned char symbuf[AOUT_NLIST_DISK_SIZE];
				if (fread(symbuf, AOUT_NLIST_DISK_SIZE, 1, f) != 1) {
					fprintf(stderr, "nd500-symorder: read error on 2nd symbol\n");
					exit(1);
				}
				aout_unpack_nlist(symbuf, &nl2);
			}

			/* Write current symbol to target position (repack big-endian) */
			lseek(o, i, 0);
			{
				unsigned char symbuf[AOUT_NLIST_DISK_SIZE];
				aout_pack_nlist(symbuf, &nl1);
				if (write(o, symbuf, AOUT_NLIST_DISK_SIZE) == -1) {
					perror("nd500-symorder: write1");
					exit(1);
				}
			}

			/* Write target symbol to current position (repack big-endian) */
			lseek(o, na - AOUT_NLIST_DISK_SIZE, 0);
			{
				unsigned char symbuf[AOUT_NLIST_DISK_SIZE];
				aout_pack_nlist(symbuf, &nl2);
				if (write(o, symbuf, AOUT_NLIST_DISK_SIZE) == -1) {
					perror("nd500-symorder: write2");
					exit(1);
				}
			}

			/* Reopen files to ensure consistency */
			close(o);
			if ((o = open(argv[2], O_RDWR)) < 0) {
				perror(argv[2]);
				exit(1);
			}
			fclose(f);
			if ((f = fopen(argv[2], "r")) == NULL) {
				perror(argv[2]);
				exit(1);
			}

			/* Reset position and continue from where we left off */
			na -= AOUT_NLIST_DISK_SIZE;
			n += AOUT_NLIST_DISK_SIZE;
			fseek(f, na, 0);
			goto repeat;

cont:
			;
		}
	}

	/* Report any symbols not found */
	if (symfound < nsym) {
		fprintf(stderr, "nd500-symorder: %d symbol(s) not found:\n", nsym - symfound);
		for (i = 0; i < nsym; i++) {
			if (order[i].n_value == 0)
				fprintf(stderr, "  %s\n", order[i].n_un.n_name);
		}
	}

	/* Cleanup */
	close(o);
	fclose(f);
	fclose(strf);

	return 0;
}

/* String memory pool allocation */
#define	NSAVETAB	4096
static char *savetab;
static int saveleft;

static char *
savestr(const char *cp)
{
	register int len;

	len = strlen(cp) + 1;
	if (len > saveleft) {
		saveleft = NSAVETAB;
		if (len > saveleft)
			saveleft = len;
		savetab = (char *)malloc(saveleft);
		if (savetab == 0) {
			fprintf(stderr, "nd500-symorder: ran out of memory (savestr)\n");
			exit(1);
		}
	}
	strncpy(savetab, cp, len);
	cp = savetab;
	savetab += len;
	saveleft -= len;
	return (char *)cp;
}

static void
show_usage(const char *progname)
{
	printf("Usage: %s orderlist file\n", progname);
	printf("\n");
	printf("Reorder symbol table in ND-500 a.out executable.\n");
	printf("\n");
	printf("Arguments:\n");
	printf("  orderlist   Text file with symbol names (one per line)\n");
	printf("  file        Target a.out executable (modified in-place)\n");
	printf("\n");
	printf("The symbol table is reordered to match the order specified in orderlist.\n");
	printf("This optimizes debugger and profiler performance. Commonly used in kernel builds.\n");
	printf("\n");
	printf("Example:\n");
	printf("  %s symbols.sort kernel\n", progname);
	printf("\n");
	printf("Note: The target file is modified in-place. Make a backup if needed.\n");
}
