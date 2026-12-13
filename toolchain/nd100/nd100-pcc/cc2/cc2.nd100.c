/*	$Id: cc2.nova.c,v 1.2 2021/12/18 13:26:32 ragge Exp $	*/

/*
 * Copyright (c) 2021 Anders Magnusson. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <ctype.h>
#include <err.h>
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "manifest.h"

/*
 * Peephole optimizer for ND100.
 * It is mandatory for this program to be run on the assembler file
 * after compilation, to cleanup short-distance jumps/loads/stores.
 * 
 */
#define BEGFTN	"#BEGFTN"
#define ENDFTN	"#ENDFTN"
#define BUFLEN	256

/*  constant lines */
struct symtab {
	DLIST_ENTRY(symtab) link;
	struct symtab *next;
	char *name;	/* e.g. "L345" */
	int off;	/* position in memory */
};

/* Definistion for exactly one word, as linked list in function */
struct mblk {
	DLIST_ENTRY(mblk) link;
	char *name;	/* input string */
	int off;	/* insn offset in memory */
	int base;	/* long address position in memory (if needed) */
	struct symtab *sp;	/* symbol this jmp wants */
	int flags;
#define	INSERTD		001	/* Is an inserted symbol */
#define	FIRST		002	/* First block in function (before moves) */
#define	LAST		004	/* Last block in function (before moves) */
};

struct mblk mpole;
struct symtab spole;

int lnum, vflag;
int curaddr, offb, offe;

#define	VPRINT(...)	if (vflag) fprintf(stderr, __VA_ARGS__)

static void readftn(void);
static void optfence(void);
static void optinsfence(void);
static void optload(void);
static void optdead(void);
static void printftn(void);

int
main(int argc, char *argv[])
{
	char buf[BUFLEN], *b, *pname;
	int ch;

	pname = argv[0];
	while ((ch = getopt(argc, argv, "v")) != -1) {
		switch (ch) {
		case 'v':
			vflag++;
			break;
		default:
			fprintf(stderr,
			    "usage: %s [-v] [infile [outfile]]\n", pname);
		}
	}
	argc -= optind;
	argv += optind;

	if (argc > 0)
		if (freopen(argv[0], "r", stdin) == NULL)
			err(1, "reopen stdin");
	if (argc > 1)
		if (freopen(argv[1], "w", stdout) == NULL)
			err(1, "reopen stdout");

	for (;;) {
		while ((b = fgets(buf, BUFLEN, stdin)) != NULL) {
			if (strncmp(b, BEGFTN, sizeof(BEGFTN) - 1) == 0)
				break;
			printf("%s", buf);
		}
		if (b == NULL)
			break;

		DLIST_INIT(&mpole,link);
		DLIST_INIT(&spole,link);
		curaddr = 0;

		readftn();	/* fetch all function lines until end */
		/* movecon/renum/jmpdist disabled for now.
		 * The ND100 assembler handles [.word X] literal
		 * placement internally.  cc2 is used only as a
		 * peephole optimization framework. */
		optfence();	/* remove redundant literal fences */
		optinsfence();	/* insert fences for long literal runs */
		optload();	/* store-load forwarding */
		optdead();	/* dead store elimination */

		printftn();
	}
	return 0;
}

static struct mblk *
mkmblk(char *s, int o)
{
	struct mblk *mb = malloc(sizeof(struct mblk));
	mb->name = s;
	mb->off = o;
	mb->base = mb->flags = 0;
	mb->sp = NULL;
	return mb;
}

static struct symtab *
mksp(char *s)
{
	struct symtab *sp = malloc(sizeof(struct symtab));
	sp->name = s;
	sp->off = 0;
	sp->next = 0;
	return sp;
}

/*
 * Readin function and store in linked list.
 * Check directives and do not save .globl.
 * This function expects the output syntax that pcc has, do not
 * try to parse anything else.
 */
static void
readftn(void)
{
	static struct symtab *savedsp;
	struct symtab *sp;
	struct mblk *mb;
	char buf[BUFLEN];
	char *b, *e;

	for (;;) {
		if ((b = fgets(buf, BUFLEN, stdin)) == NULL)
			err(1, "fgets");
		if (strncmp(b, ENDFTN, sizeof(ENDFTN)-1) == 0)
			break;
		while (*b == ' ' || *b == '\t')
			b++;
		for (e = b; *e; e++)
			;
		if (*--e != '\n')
			errx(1, "no lf line '%s'", buf);
		*e = 0; /* remove trailing lf */
		if (*b == '.') {
			if (strncmp(b, ".globl", 6) == 0) {
				printf("%s\n", buf);
				continue;
			} else if (strncmp(b, ".word", 5) != 0)
				errx(1, "bad dot dir %s", buf);
		}
		if (e[-1] == ':') {
			*--e = 0; /* remove : */
			sp = mksp(strdup(b));
			sp->next = savedsp;
			savedsp = sp;
			DLIST_INSERT_BEFORE(&spole, sp, link);
		} else {
			mb = mkmblk(strdup(b), curaddr);
			mb->sp = savedsp;
			if (curaddr == 0)
				mb->flags |= FIRST;
			curaddr++;
			savedsp = NULL;
			DLIST_INSERT_BEFORE(&mpole, mb, link);
		}
	}
	DLIST_PREV(&mpole, link)->flags |= LAST;
}

/*
 * Disabled: movecon/renum/jmpdist and helpers.
 * The ND100 assembler handles [.word X] literal placement natively.
 * These will be re-enabled when cc2 takes over literal management.
 */
#if 0
#define	IMCODE(a,b)	((a << 8) | b)
#define	IJMP	1
#define	IMREF	2
#define	ISKIP	3
#define	IALC	4
static struct im {
	int code;
	int type;
} imatch[] = {
	{ IMCODE('j','m'), IJMP },	/* jmp */
	{ IMCODE('j','p'), IMREF },	/* jpl */
	{ IMCODE('l','d'), IMREF },	/* lda, ldd, ldt, ldx */
	{ IMCODE('s','t'), IMREF },	/* sta, std, stt, stx */
	{ IMCODE('s','k'), ISKIP },	/* skp */
	{ IMCODE('b','s'), ISKIP },	/* bskp */
	{ IMCODE('r','a'), IALC },	/* radd */
	{ IMCODE('r','s'), IALC },	/* rsub */
	{ IMCODE('r','m'), IALC },	/* rmpy */
	{ IMCODE('r','d'), IALC },	/* rdiv */
	{ IMCODE('r','c'), IALC },	/* rclr */
	{ IMCODE('r','o'), IALC },	/* rora */
	{ IMCODE('r','e'), IALC },	/* rexo */
	{ IMCODE('r','i'), IALC },	/* rinc */
	{ IMCODE('c','o'), IALC },	/* copy */
	{ IMCODE('c','m'), IALC },	/* cm1 */
	{ IMCODE('a','a'), IALC },	/* aaa, aab, aat, aax */
	{ IMCODE('s','a'), IALC },	/* saa, sat */
	{ IMCODE('s','h'), IALC },	/* sha, shd, sht */
	{ IMCODE('l','b'), IALC },	/* lbyt */
	{ IMCODE('s','b'), IALC },	/* sbyt */
	{ IMCODE('m','p'), IALC },	/* mpy */
	{ IMCODE('m','i'), IALC },	/* min */
	{ IMCODE('i','o'), IALC },	/* iox */
	{ IMCODE('r','n'), IALC },	/* rneg */
	{ 0, 0 }
};

static int
itype(char *s)
{
	struct im *im = imatch;
	int c = IMCODE(s[0], s[1]);

	for (; im->code; im++)
		if (im->code == c)
			return im->type;
	return 0;
}

/*
 * Extract bracketed literal content from instruction line.
 * b points to the '[' character.
 * Returns strdup'd content between '[' and ']'.
 * Handles trailing comments after ']' (e.g., "[.word _x]\t# comment").
 */
static char *
getlit(char *b)
{
	char *cl, *s;

	cl = strchr(b, ']');
	if (cl == NULL)
		errx(1, "missing ] in: %s", b);
	*cl = 0;
	s = strdup(b + 1);
	*cl = ']';
	return s;
}

static struct symtab *
findsym(char *s)
{
	struct symtab *sp;

	DLIST_FOREACH(sp, &spole, link)
		if (strcmp(sp->name, s) == 0)
			return sp;
	return NULL;
}

static struct mblk *
findw(char *s, struct mblk *pole)
{
	struct mblk *mb;

	DLIST_FOREACH(mb, pole, link) {
		if (strcmp(s, mb->name) == 0)
			return mb;
	}
	return NULL;
}

static int
isskip(char *s)
{
	while (*s && *s != ' ' && *s != '\t')
		s++;
	while (*s == ' ' || *s == '\t')
		s++;
	if (s[3] == ',')
		return 1;
	return 0;
}

/*
 * Move constants to a reasonable place.
 * The first 128 slots are put on mfirst list, the last 127 on mlast.
 * If any place inbetween is needed it is inserted on the correct place
 * in the mpole list.
 */
static void
movecon(void)
{
	struct mblk mfirst, mlast;
	struct mblk *mb, *mb2, *mblow, *mbhigh, mtemp, *mbpout;
	struct symtab *sp;
	char buf[BUFLEN];
	char *b, *s;
	int curcnt;

	DLIST_INIT(&mfirst,link);
	if (curaddr > 128) {
		DLIST_FOREACH(mb, &mpole, link)
			if (mb->off == 128)
				break;
	} else
		mb = DLIST_PREV(&mpole, link);
	mblow = mb;
//printf("movecon1: mblow %p curaddr %d\n", mblow, curaddr);
	/*
	 * First handle constants at the beginning of the function.
	 * iterate backwards to get constants in the correct order.
	 */
	for (; mb != &mpole; mb = DLIST_PREV(mb, link)) {
		if ((b = strchr(mb->name, '['))) {
			s = getlit(b);
			if ((mb2 = findw(s, &mfirst)) == 0) {
				mb2 = mkmblk(s, 0);
				mb2->flags = INSERTD;
				DLIST_INSERT_AFTER(&mfirst, mb2, link);
			}
			if (mb2->sp == 0) {
				sprintf(buf, "LP%d", lnum++);
				sp = mksp(strdup(buf));
				mb2->sp = sp;
				DLIST_INSERT_BEFORE(&spole, sp, link);
			}
			strcpy(b, mb2->sp->name);
		}
	}
	/* move to main list */
	while (!DLIST_ISEMPTY(&mfirst, link)) {
		mb = DLIST_PREV(&mfirst, link);
		DLIST_REMOVE(mb, link);
		DLIST_INSERT_AFTER(&mpole, mb, link);
	}
	if (curaddr <= 128)
		return; /* <= 128 entries */
//printf("movecon2: mblow %p curaddr %d\n", mblow, curaddr);
	/*
	 * Second; move constants at the end of the function.
	 */
	DLIST_INIT(&mlast,link);
	if (curaddr <= 255) {
		mb = DLIST_NEXT(mblow, link);
	} else {
		DLIST_FOREACH_REVERSE(mb, &mpole, link)
			if (mb->off == curaddr-127)
				break;
	}
	mbhigh = mb;
//printf("movecon3: mbhigh %p curaddr %d\n", mbhigh, curaddr);
	for (; mb != &mpole; mb = DLIST_NEXT(mb, link)) {
		if ((b = strchr(mb->name, '['))) {
			s = getlit(b);
			if ((mb2 = findw(s, &mlast)) == 0) {
				mb2 = mkmblk(s, 0);
				mb2->flags = INSERTD;
				DLIST_INSERT_BEFORE(&mlast, mb2, link);
			}
			if (mb2->sp == 0) {
				sprintf(buf, "LP%d", lnum++);
				sp = mksp(strdup(buf));
				mb2->sp = sp;
				DLIST_INSERT_BEFORE(&spole, sp, link);
			}
			strcpy(b, mb2->sp->name);
		}
	}
	/* move to main list */
	while (!DLIST_ISEMPTY(&mlast, link)) {
		mb = DLIST_NEXT(&mlast, link);
		DLIST_REMOVE(mb, link);
		DLIST_INSERT_BEFORE(&mpole, mb, link);
	}
//printf("movecon5: mb %p curaddr %d\n", mb, curaddr);
	if (curaddr <= 255)
		return;
//printf("movecon6: mb %p curaddr %d\n", mb, curaddr);
	/*
	 * Here begins the tricky part.
	 * - Start at mblow. At the first memref insn start counting.
	 * - If a valid jmp is found, write out the collected data.
	 * - if passed 127 insns (or reached mbhigh) and no valid jmp,
	 *   go back (at least) one instruction, insert a jmp,
	 *   and write out the collected data. if passed mbhigh return.
	 * - go back and try again.
	 */
	DLIST_INIT(&mtemp, link);
	curcnt = 0;
	mbpout = NULL;

//printf("movecon7: mb %p curaddr %d\n", mb, curaddr);
	for (mb = DLIST_NEXT(mblow, link); mb != mbhigh;
	    mb = DLIST_NEXT(mb, link)) {
		int ityp = itype(mb->name);

//printf("movecon4: mb %p mbnum %d lnum %d line %s\n", mb, mb->off, curcnt, mb->name);
		if (curcnt)
			curcnt++;
		if (ityp == IMREF && (b = strchr(mb->name, '['))) {
			s = getlit(b);
			if ((mb2 = findw(s, &mtemp)) == 0) {
				mb2 = mkmblk(s, 0);
				mb2->flags = INSERTD;
				DLIST_INSERT_AFTER(&mtemp, mb2, link);
			}
			if (mb2->sp == 0) {
				sprintf(buf, "LP%d", lnum++);
				sp = mksp(strdup(buf));
				mb2->sp = sp;
				DLIST_INSERT_BEFORE(&spole, sp, link);
			}
			strcpy(b, mb2->sp->name);
			if (curcnt == 0)
				curcnt++;
		}
		if (curcnt && ityp == IJMP) {
			mb2 = DLIST_PREV(mb, link);
			if (itype(mb2->name) != IALC || !isskip(mb2->name)) {
				mbpout = DLIST_NEXT(mb, link);
				/* safe to print out words after jmp */
				while (!DLIST_ISEMPTY(&mtemp, link)) {
					mb2 = DLIST_NEXT(&mtemp, link);
					DLIST_REMOVE(mb2, link);
					DLIST_INSERT_AFTER(mb, mb2, link);
				}
				curcnt = 0;
			}
		}
		if (curcnt == 127)
			errx(1, "curcnt == 127");
	}
	if (curcnt) {
		if (mb->off - mbpout->off < 128) {
			/* can put constants at last position */
			while (!DLIST_ISEMPTY(&mtemp, link)) {
				mb2 = DLIST_PREV(&mtemp, link);
				DLIST_REMOVE(mb2, link);
				DLIST_INSERT_BEFORE(mbpout, mb2, link);
			}
		} else
			errx(1, "FIXME long distance");
	}
//printf("movecon8: mb %p mbnum %d\n", mb, mb->off);
}

/*
 * Update offset numbering in both words and symbols.
 */
static void
renum()
{
	struct symtab *sp;
	struct mblk *mb;
	int n = 0;

	DLIST_FOREACH(mb, &mpole, link) {
		if (mb->flags & FIRST)
			offb = n;
		if (mb->flags & LAST)
			offe = n;
		for (sp = mb->sp; sp; sp = sp->next)
			sp->off = n;
		mb->off = n++;
	}
}

/*
 * Check for all local jumps that the distance is inside offsets.
 * If it is not, insert an indirect word at a reasonable place.
 */
static void
jmpdist()
{
	struct symtab *sp;
	struct mblk *mb, *mb2, *mb3;
	char buf[80];
	int ityp;

	DLIST_FOREACH(mb, &mpole, link) {
		ityp = itype(mb->name);
		if (ityp != IJMP)
			continue;
		if (mb->name[4] != 'L')
			continue; /* not local jmp */
		if ((sp = findsym(&mb->name[4])) == NULL)
			errx(1, "sym '%s' undefined", &mb->name[4]);
		if (sp->off < mb->off && mb->off-sp->off < 128)
			continue;
		if (sp->off > mb->off && sp->off-mb->off < 127)
			continue;
		VPRINT("symbol %s too far away from %s: s=%d m=%d\n",
		    sp->name, mb->name, sp->off, mb->off);

		/* find where to insert the indirect word */
		if (DLIST_NEXT(mb, link)->flags & INSERTD) {
			/* hereafter */
			mb2 = mb;
			VPRINT("insert directly after\n");
		} else {
			/* search backwards for some place to insert word */
			for (mb2 = DLIST_PREV(mb, link); mb2 != &mpole;
			    mb2 = DLIST_PREV(mb2, link))
				if (mb2->flags & INSERTD)
					break;
			if (mb2 == &mpole || mb->off-mb2->off > 128) {
				for (mb2 = DLIST_NEXT(mb, link); mb2 != &mpole;
				    mb2 = DLIST_NEXT(mb2, link))
					if (mb2->flags & INSERTD)
						break;
				if (mb2 == &mpole || mb2->off-mb->off > 127) {
					errx(1,"FIXME: too long distance %d %d",
					    mb->off, mb2->off);
					continue;
				}
			}
		}
		sprintf(buf, ".word %s", &mb->name[4]);
		mb3 = mkmblk(strdup(buf), 0);
		mb3->flags = INSERTD;
		DLIST_INSERT_AFTER(mb2, mb3, link);
		sprintf(buf, "LP%d", lnum);
		mb3->sp = mksp(strdup(buf));
		sprintf(buf, "jmp @LP%d", lnum++);
		mb->name = strdup(buf);
		if (vflag)
			fprintf(stderr, "inserted %s at %d\n",
			    mb3->sp->name, mb2->off);
	}

}
#endif /* disabled movecon/renum/jmpdist */

/*
 * Count the number of bracketed literal references [.word X]
 * between the fence jmp and the previous unconditional jump
 * or function entry.  If there are enough pending literals,
 * keep the fence to give the assembler a dump point.
 *
 * Skip jpl instructions when counting: they are calls whose
 * literals are placed right after the call, not deferred.
 * The fence is only needed for accumulations of jmp i, ld*, st*
 * literals that haven't had a dump point yet.
 */
#define FENCE_LIT_THRESH 1	/* keep fence if >= this many literals */

static int
has_literals(struct mblk *mb)
{
	struct mblk *p;
	int count;

	count = 0;
	for (p = DLIST_PREV(mb, link); p != &mpole; p = DLIST_PREV(p, link)) {
		if (strchr(p->name, '[')) {
			/* jpl i [.word X] - call, literal placed inline */
			if (strncmp(p->name, "jpl", 3) == 0)
				;
			else
				count++;
		}
		/* stop at previous jump (dump point) or label */
		if (p->sp)
			break;
		if (strncmp(p->name, "jmp", 3) == 0)
			break;
	}
	return count >= FENCE_LIT_THRESH;
}

/*
 * Remove redundant literal fence jmps.
 * Pattern: "jmp LXXX" where LXXX is a label on the next mblk.
 * These are no-op jumps that ccom inserts to force the assembler's
 * literal pool dump.  Only safe to remove when no [.word] literals
 * appear in the same basic block (the assembler needs the fence
 * to know where to place its literal pool).
 */
static void
optfence(void)
{
	struct mblk *mb, *next, *prev;
	struct symtab *sp;
	char *target;

	DLIST_FOREACH(mb, &mpole, link) {
		/* match "jmp LXXX" (not "jmp i" or "jmp @") */
		if (strncmp(mb->name, "jmp ", 4) != 0)
			continue;
		if (mb->name[4] == 'i' || mb->name[4] == '@')
			continue;
		target = &mb->name[4];
		next = DLIST_NEXT(mb, link);
		if (next == &mpole)
			continue;
		/* check if target label is on the next mblk */
		for (sp = next->sp; sp; sp = sp->next)
			if (strcmp(sp->name, target) == 0)
				break;
		if (sp == NULL)
			continue;
		/* keep fence if there are literal refs in this block */
		if (has_literals(mb)) {
			VPRINT("optfence: keeping jmp %s (literals)\n",
			    target);
			continue;
		}
		VPRINT("optfence: removing jmp %s\n", target);
		/* move any labels from this mblk to the next one */
		if (mb->sp) {
			struct symtab *tail;
			for (tail = mb->sp; tail->next; tail = tail->next)
				;
			tail->next = next->sp;
			next->sp = mb->sp;
		}
		/* propagate FIRST flag */
		if (mb->flags & FIRST)
			next->flags |= FIRST;
		prev = DLIST_PREV(mb, link);
		DLIST_REMOVE(mb, link);
		mb = prev; /* continue from previous */
	}
}

/*
 * Insert literal fence jumps in long functions.
 * When too many [.word] literal references accumulate without
 * a dump point (label or jump), the assembler may fail with
 * "symbol distance too far".  This pass inserts periodic
 * "jmp LFnnn" / "LFnnn:" fence pairs to give the assembler
 * dump points for its literal pools.
 */
#define INSFENCE_THRESH 20

static void
optinsfence(void)
{
	struct mblk *mb, *next, *fence_mb;
	struct symtab *sp;
	int litcount;
	char buf[64];
	static int fencenum = 0;

	litcount = 0;
	DLIST_FOREACH(mb, &mpole, link) {
		/* labels and jumps are dump points - reset count */
		if (mb->sp || strncmp(mb->name, "jmp", 3) == 0)
			litcount = 0;

		/* count [.word] references (not jpl calls) */
		if (strchr(mb->name, '[') &&
		    strncmp(mb->name, "jpl", 3) != 0)
			litcount++;

		if (litcount < INSFENCE_THRESH)
			continue;

		/* don't insert after skip/bskp (next insn is target) */
		if (strncmp(mb->name, "skp", 3) == 0 ||
		    strncmp(mb->name, "bskp", 4) == 0)
			continue;

		next = DLIST_NEXT(mb, link);
		if (next == &mpole)
			continue;

		/* insert "jmp LFnnn" after current instruction */
		sprintf(buf, "jmp LF%d", fencenum);
		fence_mb = mkmblk(strdup(buf), 0);
		DLIST_INSERT_AFTER(mb, fence_mb, link);

		/* attach "LFnnn:" label to the next instruction */
		next = DLIST_NEXT(fence_mb, link);
		sprintf(buf, "LF%d", fencenum);
		sp = mksp(strdup(buf));
		sp->next = next->sp;
		next->sp = sp;

		VPRINT("optinsfence: inserted jmp LF%d after %d lits\n",
		    fencenum, litcount);

		litcount = 0;
		fencenum++;
		mb = fence_mb;
	}
}

/*
 * Parse a store/load instruction of the form "st[adtx] ,b N"
 * or "ld[adtx] ,b N".  Returns 1 if matched, filling in reg
 * letter and offset.  Also matches stz (store zero).
 */
static int
parse_stld(char *s, int *is_store, char *reg, int *off)
{
	char *p;
	int neg;

	if (s[0] == 's' && s[1] == 't') {
		*is_store = 1;
		if (s[2] == 'z') {
			/* stz ,b N - store zero, no source register */
			*reg = 'z';
			p = s + 3;
		} else if (s[2] == 'a' || s[2] == 't' || s[2] == 'x') {
			*reg = s[2];
			p = s + 3;
		} else
			/* skip std (double word: writes 2 locations) */
			return 0;
	} else if (s[0] == 'l' && s[1] == 'd') {
		*is_store = 0;
		if (s[2] == 'a' || s[2] == 't' || s[2] == 'x') {
			*reg = s[2];
			p = s + 3;
		} else
			/* skip ldd (double word: reads 2 locations) */
			return 0;
	} else
		return 0;

	/* skip whitespace */
	while (*p == ' ' || *p == '\t')
		p++;
	/* expect ",b " */
	if (p[0] != ',' || p[1] != 'b' || p[2] != ' ')
		return 0;
	p += 3;
	/* parse offset */
	neg = 0;
	if (*p == '-') {
		neg = 1;
		p++;
	}
	if (*p < '0' || *p > '9')
		return 0;
	*off = 0;
	while (*p >= '0' && *p <= '9') {
		*off = *off * 10 + (*p - '0');
		p++;
	}
	if (neg)
		*off = -*off;
	return 1;
}

/*
 * Check if an instruction is a control flow boundary:
 * jumps, calls, skips, or anything that could change the
 * program counter non-sequentially.
 */
static int
is_flowctl(char *s)
{
	if (strncmp(s, "jmp", 3) == 0)
		return 1;
	if (strncmp(s, "jpl", 3) == 0)
		return 1;
	if (strncmp(s, "skp", 3) == 0)
		return 1;
	if (strncmp(s, "bskp", 4) == 0)
		return 1;
	return 0;
}

/*
 * Store-load forwarding (immediate pairs only).
 * Match "stR ,b N" immediately followed by "ldR ,b N" (same
 * register, same offset) and remove the redundant load.
 * Also match cross-register: "stR ,b N" then "ldS ,b N"
 * becomes "copy sR dS".
 *
 * Only handles the immediately consecutive case to avoid
 * needing full register liveness tracking.
 */
static void
optload(void)
{
	struct mblk *mb, *next;
	int st_is_store, ld_is_store;
	char st_reg, ld_reg;
	int st_off, ld_off;

	DLIST_FOREACH(mb, &mpole, link) {
		/* must be a store */
		if (!parse_stld(mb->name, &st_is_store, &st_reg, &st_off))
			continue;
		if (!st_is_store)
			continue;
		if (st_reg == 'z')
			continue;	/* stz has no source register */

		next = DLIST_NEXT(mb, link);
		if (next == &mpole)
			continue;
		/* next must not have a label (branch target) */
		if (next->sp)
			continue;
		/* next must be a load from the same offset */
		if (!parse_stld(next->name, &ld_is_store, &ld_reg, &ld_off))
			continue;
		if (ld_is_store)
			continue;
		if (ld_off != st_off)
			continue;

		if (ld_reg == st_reg) {
			/* same register: remove the load */
			VPRINT("optload: removing ld%c ,b %d\n",
			    ld_reg, ld_off);
			DLIST_REMOVE(next, link);
			/* stay on mb, might chain with next */
		} else {
			/* different register: replace with copy */
			char buf[64];
			sprintf(buf, "copy s%c d%c", st_reg, ld_reg);
			VPRINT("optload: ld%c ,b %d -> %s\n",
			    ld_reg, ld_off, buf);
			free(next->name);
			next->name = strdup(buf);
		}
	}
}

/*
 * Parse a ",b N" memory reference anywhere in an instruction.
 * Returns the offset if found, or sets *found to 0.
 */
static int
parse_bref(char *s, int *found)
{
	char *p;
	int neg, off;

	*found = 0;
	p = strstr(s, ",b ");
	if (p == NULL)
		return 0;
	p += 3;
	neg = 0;
	if (*p == '-') {
		neg = 1;
		p++;
	}
	if (*p < '0' || *p > '9')
		return 0;
	off = 0;
	while (*p >= '0' && *p <= '9') {
		off = off * 10 + (*p - '0');
		p++;
	}
	*found = 1;
	return neg ? -off : off;
}

/*
 * Dead store elimination.
 * Within a basic block, track stores to stack offsets.
 * If a second store to the same offset appears with no
 * intervening read from that offset, the first store is dead.
 *
 * Any instruction referencing ",b N" that is not a recognized
 * store is treated as a read (conservative: covers mpy, radd, etc).
 */
#define	MAXTRACK	16

struct trackent {
	int off;	/* stack offset */
	char reg;	/* register letter (a/d/t/x, z for stz) */
};
static void
optdead(void)
{
	struct mblk *mb;
	struct trackent track[MAXTRACK];
	struct mblk *track_mb[MAXTRACK];
	int ntrack, i;
	int is_store;
	char reg;
	int off;
	int bref_found, bref_off;

	ntrack = 0;

	DLIST_FOREACH(mb, &mpole, link) {
		/* labels invalidate all tracking */
		if (mb->sp) {
			ntrack = 0;
		}

		/* control flow invalidates tracking */
		if (is_flowctl(mb->name)) {
			ntrack = 0;
			continue;
		}

		if (parse_stld(mb->name, &is_store, &reg, &off)) {
			if (!is_store) {
				/* ld* from offset: the store is needed */
				for (i = 0; i < ntrack; i++) {
					if (track[i].off == off) {
						track[i] = track[ntrack - 1];
						track_mb[i] =
						    track_mb[ntrack - 1];
						ntrack--;
						break;
					}
				}
				continue;
			}

			/* This is a store.  Check for dead previous */
			for (i = 0; i < ntrack; i++) {
				if (track[i].off == off) {
					struct mblk *dead = track_mb[i];
					VPRINT("optdead: removing st%c "
					    ",b %d\n", track[i].reg, off);
					if (dead->sp) {
						struct mblk *nx;
						nx = DLIST_NEXT(dead, link);
						if (nx != &mpole) {
							struct symtab *tail;
							for (tail = dead->sp;
							    tail->next;
							    tail = tail->next)
								;
							tail->next = nx->sp;
							nx->sp = dead->sp;
						}
					}
					DLIST_REMOVE(dead, link);
					track[i].reg = reg;
					track_mb[i] = mb;
					goto done;
				}
			}
			if (ntrack < MAXTRACK) {
				track[ntrack].off = off;
				track[ntrack].reg = reg;
				track_mb[ntrack] = mb;
				ntrack++;
			}
done:
			continue;
		}

		/* Not a store/load we recognize.  If the instruction
		 * references ",b N", treat as a read from that offset
		 * (covers mpy, radd, etc).
		 * std/ldd are double-word: they also touch offset+1. */
		bref_off = parse_bref(mb->name, &bref_found);
		if (bref_found) {
			int is_dbl = (strncmp(mb->name, "std ", 4) == 0 ||
			    strncmp(mb->name, "ldd ", 4) == 0);
			for (i = 0; i < ntrack; i++) {
				if (track[i].off == bref_off ||
				    (is_dbl && track[i].off == bref_off+1)) {
					track[i] = track[ntrack - 1];
					track_mb[i] = track_mb[ntrack - 1];
					ntrack--;
					i--;	/* re-check swapped entry */
				}
			}
		}
	}
}

/*
 * When everything is modified; print out the new function.
 */
static void
printftn(void)
{
	struct symtab *sp;
	struct mblk *mb;

	DLIST_FOREACH(mb, &mpole, link) {
		while ((sp = mb->sp) != NULL) {
			printf("%s:\n", sp->name);
			mb->sp = sp->next;
		}
		printf("	%s\n", mb->name);
	}
}
