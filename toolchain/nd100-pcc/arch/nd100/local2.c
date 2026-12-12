/*	$Id: local2.c,v 1.22 2022/12/04 17:02:54 ragge Exp $	*/
/*
 * Copyright (c) 2026 Anders Magnusson
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission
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


# include "pass2.h"
# include <ctype.h>
# include <string.h>
#include <stdlib.h>

void acon(NODE *p);
int argsize(NODE *p);

static int maxargsz;	/* max words to sub from stack for calls */
static int stkcallpos;	/* B relative position where args are stored */

/*
 * Static overflow spill for frames exceeding the ND100 8-bit
 * displacement limit (127 words).  When active, OREG nodes
 * with base=B and offset in the "far zone" are accessed via
 * indirect P-relative addressing through a .bss static area
 * instead of direct B-relative addressing.
 *
 * Future enhancement: use ND100 Alternative Page Table (APT)
 * via STS_PTM bit for per-process overflow areas, enabling
 * reentrant large frames for recursive functions.
 */
int spill_active;		/* nonzero if spill mode is on */
static int spill_label;		/* label number for LL<n>_ovf */
static int spill_p2max;		/* p2maxautooff when spill was set up */
int spill_near_limit;		/* max |offset| in near zone */

/*
 * Check if function calls itself (direct recursion).
 * Walks the interpass node list looking for CALL/UCALL
 * nodes whose target matches the function name.
 */
struct selfcall_arg { const char *name; int found; };

static void
check_selfcall(NODE *p, void *arg)
{
	struct selfcall_arg *sa = arg;

	if (sa->found)
		return;
	if (p->n_op == CALL || p->n_op == UCALL ||
	    p->n_op == STCALL || p->n_op == USTCALL) {
		NODE *l = p->n_left;
		if (l->n_op == ICON && l->n_name[0] != '\0' &&
		    strcmp(l->n_name, sa->name) == 0)
			sa->found = 1;
	}
}

static int
is_self_recursive(const char *name)
{
	struct interpass *ip;
	struct selfcall_arg sa;

	sa.name = name;
	sa.found = 0;
	DLIST_FOREACH(ip, &p2env.ipole, qelem) {
		if (ip->type == IP_NODE)
			walkf(ip->ip_node, check_selfcall, &sa);
		if (sa.found)
			return 1;
	}
	return 0;
}

void
deflab(int label)
{
	printf(LABFMT ":\n", label);
}

/*
 * Frame size computation: NNN = p2maxautooff + max(maxargsz, 8).
 *
 * p2maxautooff = ipp_autos from pass1 = AUTOINIT/SZINT = 96/16 = 6
 * for void functions with no locals (covering B-1..B-6: NNN, pad,
 * far scratch x3, _ovno).  User locals grow from B-7 onward.
 *
 * The max(maxargsz, 8) guarantee reserves at least 8 words below
 * locals for runtime helper scratch (__ldiv/__lrem/__lmul/FP staging).
 * All helpers compute scratch via stkcallpos = B - (NNN + 1),
 * reading NNN from B[-1] dynamically.  cptr_norm uses .comm (BSS).
 *
 * Minimum NNN with 0 locals, 0 call args: 6 + 8 = 14 words.
 * No additional floor is needed (was MIN_NNN=62, removed).
 */

/*
 * Emit `op ,b N' (lda/sta/ldd/std/etc) with spill awareness.
 * When spill is active, check if the offset falls in the far
 * zone (beyond spill_near_limit) and redirect to the static
 * overflow .bss area via Mode 2 indirect P-relative.
 * Otherwise, if N is in the 8-bit displacement range, emit
 * direct B-relative addressing.
 *
 * Bug #105 follow-up: ZW STASG and other emit sites that
 * directly printed `,b %d' bypassed adrput's spill check.
 *
 * Bug #107: the spill check MUST come before the 8-bit range
 * check.  With NNN clamped to 127, far-zone offsets (e.g. -124
 * with spill_near_limit=106) fit in 8 bits but must still be
 * redirected to _ovf.  The old order emitted direct ,b for
 * these offsets, clobbering the wrong stack locations.
 */
/* Emit literal fence: jmp L; L: forces assembler to dump pool */
static void
emit_literal_fence(void)
{
	int lab = getlab2();
	printf("\tjmp " LABFMT "\n", lab);
	printf(LABFMT ":\n", lab);
}

/* Emit add-immediate to A: aaa for small, add [.word] for large.
 * Large values create a literal pool entry; emit a fence after
 * to prevent drift beyond P-relative range (split I/D safety). */
static void
emit_add_imm(int val)
{
	if (val >= -128 && val <= 127)
		printf("\taaa %d\n", val);
	else {
		printf("\tadd [.word 0%o]\n", val & 0xFFFF);
		emit_literal_fence();
	}
}

static void
emit_b_op(const char *op, int boff)
{
	if (spill_active && boff < -(spill_near_limit)) {
		/*
		 * Far B-relative via indirect B[-3]/B[-4].
		 * emit_b_op knows the full instruction mnemonic.
		 */
		int is_store = (op[0] == 's' && op[1] == 't');
		int is_dbl = (op[2] == 'd' || op[2] == 'f');

		if (is_store && is_dbl) {
			/* std/stf: save AD to B[-3..], compute, restore */
			printf("\tstd ,b -3\n");
			printf("\tcopy sb da\n");
			emit_add_imm(boff);
			printf("\tsta ,b -5\n");
			printf("\tldd ,b -3\n");
			printf("\t%s i ,b -5\n", op);
		} else if (is_store) {
			/* sta/stx/stt/stz */
			if (op[2] == 'z') {
				/* stz: no value to save; keep A */
				printf("\tsta ,b -4\n");
				printf("\tcopy sb da\n");
				emit_add_imm(boff);
				printf("\tsta ,b -3\n");
				printf("\tlda ,b -4\n");
				printf("\tstz i ,b -3\n");
			} else {
				/* value to B[-3]; A kept in B[-5] */
				printf("\t%s ,b -3\n", op);
				if (op[2] != 'a')
					printf("\tsta ,b -5\n");
				printf("\tcopy sb da\n");
				emit_add_imm(boff);
				printf("\tsta ,b -4\n");
				if (op[2] == 'a')
					printf("\tlda ,b -3\n");
				else if (op[2] == 'x')
					printf("\tldx ,b -3\n");
				else
					printf("\tldt ,b -3\n");
				if (op[2] != 'a')
					printf("\tlda ,b -5\n");
				printf("\t%s i ,b -4\n", op);
			}
		} else if (op[2] == 'a' || is_dbl) {
			/* lda/ldd/ldf: A being loaded, no save */
			printf("\tcopy sb da\n");
			emit_add_imm(boff);
			printf("\tsta ,b -3\n");
			printf("\t%s i ,b -3\n", op);
		} else {
			/* ldx/ldt: A might be live, save it */
			printf("\tsta ,b -4\n");
			printf("\tcopy sb da\n");
			emit_add_imm(boff);
			printf("\tsta ,b -3\n");
			printf("\tlda ,b -4\n");
			printf("\t%s i ,b -3\n", op);
		}
	} else if (boff >= -128 && boff <= 127) {
		printf("\t%s ,b %d\n", op, boff);
	} else {
		comperr("emit_b_op: %s offset %d out of range "
		    "(spill_active=%d, near_limit=%d)",
		    op, boff, spill_active, spill_near_limit);
	}
}

/*
 * Far B-relative operand (offset beyond the near zone) of an
 * instruction that expand() still holds unprinted: emit the address
 * computation FIRST, then the held instruction as "<op> i ,b -3".
 * A is saved in B[-4] and restored, so every instruction (loads,
 * stores, mpy, add, sub, and, ora, ...) sees the registers exactly
 * as the template left them.  Returns 0 when the line was already
 * partly printed (mnemonic built by a Z code), leaving the caller to
 * the older after-the-fact sequence.
 */
static int
far_before_mnem(int boff)
{
	char *mp;
	int aload;

	if (expand_line_out || expand_pend_pos == 0 ||
	    expand_pend_pos != expand_mnem_pos)
		return 0;
	mp = expand_mnem;
	while (*mp == '\t' || *mp == ' ')
		mp++;
	/* lda/ldd/ldf overwrite A themselves: no save needed */
	aload = (mp[0] == 'l' && mp[1] == 'd' &&
	    (mp[2] == 'a' || mp[2] == 'd' || mp[2] == 'f'));
	if (!aload)
		printf("\tsta ,b -4\n");
	printf("\tcopy sb da\n");
	emit_add_imm(boff);
	printf("\tsta ,b -3\n");
	if (!aload)
		printf("\tlda ,b -4\n");
	expand_flush();
	printf("i ,b -3");
	return 1;
}

/*
 * The older sequence completes an already printed mnemonic with
 * ",b -3", which EXECUTES.  That is only harmless for loads and
 * stores; for anything else it would change A (mpy, add, ...).
 */
static void
far_after_check(const char *mnem)
{
	if (!((mnem[0] == 'l' && mnem[1] == 'd') ||
	    (mnem[0] == 's' && mnem[1] == 't')))
		comperr("far B-relative operand for '%s' after partial "
		    "output", mnem);
}

/*
 * Turn q into the memory slot reg+off (a pass2 spill or a spilled
 * TEMP).  The MI version builds UMUL(PLUS(reg, off)) typed as a pointer
 * to q's type; for a char that is a 2-word char pointer here, so the
 * store matched the SBYT byte-pointer template (ZS), which expects the
 * address in T:X, and wrote through stale registers: the value
 * (char)sc spilled in ((uc | -1L) - (char)sc) ^ (...) was lost.  A
 * frame slot is a word at reg+off, which is exactly an OREG.
 */
void
storemod(NODE *q, int off, int reg)
{
	q->n_op = OREG;
	q->n_rval = reg;
	setlval(q, off);
	q->n_name = "";
	q->n_su = 0;
}

void
prologue(struct interpass_prolog *ipp)
{
	int actual_NNN;

	/*
	 * Check for frame overflow before #BEGFTN so we can
	 * emit .comm outside the function body (cc2 peephole
	 * optimizer doesn't allow segment directives inside
	 * #BEGFTN/#ENDFTN).
	 */
	/*
	 * Bug #106: guarantee at least 8 words between the last
	 * local (B-p2maxautooff) and stkcallpos (B-(NNN+1)).
	 * This gap serves as scratch for runtime helpers:
	 *   __ldiv/__lrem/__lmul: 8 words (stkcallpos+0..+7)
	 *   FP staging (stf):    6 words (stkcallpos+0..+5)
	 *   cptr_norm:            3 words (stkcallpos+0..+2)
	 * Helpers read NNN from B[-1] to compute stkcallpos.
	 */
	{
		int argsz = maxargsz < 8 ? 8 : maxargsz;
		actual_NNN = p2maxautooff + argsz;
	}

	spill_active = 0;
	if (actual_NNN > 127) {
		/*
		 * Large frame: far-zone locals are on the STACK
		 * (re-entrant).  Accessed via indirect B[-3] with
		 * address computation preamble in adrput/upput.
		 * NNN is the TRUE frame size (no clamping).
		 */
		spill_p2max = p2maxautooff;
		{
			int argsz = maxargsz < 8 ? 8 : maxargsz;
			spill_near_limit = 127 - argsz;
			if (spill_near_limit < 0)
				spill_near_limit = 0;
		}
		spill_active = 1;
	}

	printf("#BEGFTN\n");
	if (ipp->ipp_flags & IF_VISIBLE)
		printf("	.globl %s\n", ipp->ipp_name);
	printf("%s:\n", ipp->ipp_name);
	printf("	ldt [.word 0%o ]\n", actual_NNN); /* NNN via P-rel (I-space safe for split I/D) */
	printf("	copy sl da\n"); /* put ret P in L */
	printf("	jpl i [.word csav ]\n");	/* jump to prolog */
	printf("	.word 0%o\n", actual_NNN); /* kept for non-split compat */
	/* Literal fence: flush the csav delayed literal.
	 * The assembler only dumps [.word] literals after a
	 * non-skip-preceded jmp.  Without this, the csav literal
	 * could drift >128 words from the jpl instruction. */
	{
		int lab = getlab2();
		printf("	jmp " LABFMT "\n", lab);
		deflab(lab);
	}

	stkcallpos = -(actual_NNN + 1);
}

void
eoftn(struct interpass_prolog *ipp)
{
	if (ipp->ipp_ip.ip_lbl == 0)
		return; /* no code needs to be generated */
	/*
	 * FP-returning functions must use fcret (preserves TAD).
	 * cret clobbers T register which destroys the FP return.
	 * ipp_type holds the TWORD function return type.
	 * For FTN|DOUBLE, the base type is DOUBLE (DECREF strips FTN).
	 */
	{
		TWORD rt = DECREF(ipp->ipp_type);
		if (rt == (PTR|CHAR) || rt == (PTR|UCHAR) ||
		    rt == (PTR|VOID)) {
			/*
			 * Charptr return: the register allocator
			 * may have placed the value in AD instead
			 * of TX.  Emit unconditional AD->TX copy.
			 * If already in TX, the copy is harmless.
			 */
			printf("	copy sa dt\n");
			printf("	copy sd dx\n");
			printf("	jmp i [.word cret ]\n");
		} else if (rt == FLOAT || rt == DOUBLE || rt == LDOUBLE)
			printf("	jmp i [.word fcret ]\n");
		else
			printf("	jmp i [.word cret ]\n");
	}
	printf("#ENDFTN\n");
	maxargsz = 0;	/* Clear max arg size for this function */
	spill_active = 0;
}

/*
 * add/sub/...
 *
 * Param given:
 */
void
hopcode(int f, int o)
{
	char *str = 0;

	switch (o) {
	case PLUS:
		str = "radd";
		break;
	case MINUS:
		str = "rsub";
		break;
	case AND:
		str = "rand";
		break;
	case OR:
		str = "rora";
		break;
	case ER:
		str = "rexo";
		break;
	default:
		comperr("hopcode2: %d", o);
		str = 0; /* XXX gcc */
	}
	printf("%s%c", str, f);
}

#if 0
/*
 * Return type size in bytes.  Used by R2REGS, arg 2 to offset().
 */
int
tlen(p) NODE *p;
{
	switch(p->n_type) {
		case CHAR:
		case UCHAR:
			return(1);

		case SHORT:
		case USHORT:
			return(SZSHORT/SZCHAR);

		case DOUBLE:
			return(SZDOUBLE/SZCHAR);

		case INT:
		case UNSIGNED:
		case LONG:
		case ULONG:
			return(SZINT/SZCHAR);

		case LONGLONG:
		case ULONGLONG:
			return SZLONGLONG/SZCHAR;

		default:
			if (!ISPTR(p->n_type))
				comperr("tlen type %d not pointer");
			return SZPOINT(p->n_type)/SZCHAR;
		}
}
#endif

static char *skpbrU[] = {
	"	skp dUL ueq sUR\n", /* EQ == */
	"	skp dUL eql sUR\n", /* NE != */
	"	skp dUL gre sUR\n", /* LE <= */
	"	skp dUR lst sUL\n", /* LT < */
	"	skp dUR gre sUL\n", /* GE <= */
	"	skp dUL lst sUR\n", /* GT < */
	"	skp dUL mgre sUR\n", /* ULE <= */
	"	skp dUR mlst sUL\n", /* ULT < */
	"	skp dUR mgre sUL\n", /* UGE <= */
	"	skp dUL mlst sUR\n", /* UGT < */
};

static char *skpbrL[] = {
	"	skp dAL ueq sAR\n", /* EQ == */
	"	skp dAL eql sAR\n", /* NE != */
	"	skp dAL gre sAR\n", /* LE <= */
	"	skp dAR lst sAL\n", /* LT < */
	"	skp dAR gre sAL\n", /* GE <= */
	"	skp dAL lst sAR\n", /* GT < */
	"	skp dAL mgre sAR\n", /* ULE <= */
	"	skp dAR mlst sAL\n", /* ULT < */
	"	skp dAR mgre sAL\n", /* UGE <= */
	"	skp dAL mlst sAR\n", /* UGT < */
};

/*
 * Emit code to compare two long numbers.
 */
static void
twolcomp(NODE *p)
{
	int u;
	int s = getlab2();
	int e = p->n_label;
	int cb1, cb2;

	cb1 = cb2 = 0;
	u = p->n_op;
	switch (p->n_op) {
	case EQ:
		cb1 = NE;
		cb2 = 0;
		break;
	case NE:
		cb1 = 0;
		cb2 = NE;
		break;
	/*
	 * Ordered comparisons: MSW first (skpbrL = A/T = MSW),
	 * LSW tiebreaker (skpbrU = D/X = LSW, always unsigned).
	 *
	 * Step 1 (cb2 -> jmp e): MSW definitively TRUE
	 * Step 2 (cb1 -> jmp s): MSW definitively FALSE
	 * Step 3 (u   -> jmp e): LSW tiebreaker
	 *
	 * Each SKP "skips if condition met", so we need the
	 * INVERSE condition as the skip (skip = "not yet decided").
	 */
	case LT:
		cb2 = LE;
		cb1 = GE;
		u = ULE;
		break;
	case LE:
		cb2 = LE;
		cb1 = GE;
		u = ULT;
		break;
	case GT:
		cb2 = GE;
		cb1 = LE;
		u = UGE;
		break;
	case GE:
		cb2 = GE;
		cb1 = LE;
		u = UGT;
		break;
	case ULT:
		cb2 = ULE;
		cb1 = UGE;
		u = ULE;
		break;
	case ULE:
		cb2 = ULE;
		cb1 = UGE;
		u = ULT;
		break;
	case UGT:
		cb2 = UGE;
		cb1 = ULE;
		u = UGE;
		break;
	case UGE:
		cb2 = UGE;
		cb1 = ULE;
		u = UGT;
		break;
	}

	if (p->n_op == EQ || p->n_op == NE) {
		/*
		 * EQ/NE: check both words, OR results.
		 * Original algorithm: LSW first, MSW tiebreaker.
		 */
		if (cb1) {
			expand(p, 0, skpbrU[cb1-EQ]);
			printf("	  jmp i [.word " LABFMT " ]\n", s);
		}
		if (cb2) {
			expand(p, 0, skpbrU[cb2-EQ]);
			printf("	  jmp i [.word " LABFMT " ]\n", e);
		}
		expand(p, 0, skpbrL[u-EQ]);
		printf("	  jmp i [.word " LABFMT " ]\n", e);
	} else {
		/*
		 * Ordered: MSW first (skpbrL), LSW tiebreaker (skpbrU).
		 * Step 1: if MSW shows definitively TRUE, branch to e
		 * Step 2: if MSW shows definitively FALSE, jump to s
		 * Step 3: MSW equal, LSW decides (unsigned)
		 */
		if (cb2) {
			expand(p, 0, skpbrL[cb2-EQ]);
			printf("	  jmp i [.word " LABFMT " ]\n", e);
		}
		if (cb1) {
			expand(p, 0, skpbrL[cb1-EQ]);
			printf("	  jmp i [.word " LABFMT " ]\n", s);
		}
		expand(p, 0, skpbrU[u-EQ]);
		printf("	  jmp i [.word " LABFMT " ]\n", e);
	}
	/* literal fence: flush all accumulated [.word] literals */
	{
		int f = getlab2();
		printf("	jmp " LABFMT "\n", f);
		deflab(f);
	}
	deflab(s);
}

/*
 * Char-pointer comparison skip strings for chpcomp(), where the LEFT
 * operand is held in a register pair and the RIGHT operand word has just
 * been loaded into scratch register A.  skpWL compares MSW halves
 * (left via AL, right = a); skpWU compares LSW halves (left via UL,
 * right = a).  Mirrors skpbrL/skpbrU with the right side pinned to a.
 */
static char *skpWL[] = {
	"	skp dAL ueq sa\n", /* EQ == */
	"	skp dAL eql sa\n", /* NE != */
	"	skp dAL gre sa\n", /* LE <= */
	"	skp da lst sAL\n", /* LT < */
	"	skp da gre sAL\n", /* GE >= */
	"	skp dAL lst sa\n", /* GT > */
	"	skp dAL mgre sa\n", /* ULE <= */
	"	skp da mlst sAL\n", /* ULT < */
	"	skp da mgre sAL\n", /* UGE >= */
	"	skp dAL mlst sa\n", /* UGT > */
};

static char *skpWU[] = {
	"	skp dUL ueq sa\n", /* EQ == */
	"	skp dUL eql sa\n", /* NE != */
	"	skp dUL gre sa\n", /* LE <= */
	"	skp da lst sUL\n", /* LT < */
	"	skp da gre sUL\n", /* GE >= */
	"	skp dUL lst sa\n", /* GT > */
	"	skp dUL mgre sa\n", /* ULE <= */
	"	skp da mlst sUL\n", /* ULT < */
	"	skp da mgre sUL\n", /* UGE >= */
	"	skp dUL mlst sa\n", /* UGT > */
};

/*
 * Compare a char pointer held in a register pair (left, via AL/UL) against
 * a char pointer that stays in memory (right, an SNAME or SOREG).  The
 * right operand's MSW (word address) and LSW (byte offset) are read one at
 * a time into scratch register A, so only one CLASSB pair is needed.
 *
 * MSW = word address, LSW = byte offset; same MSW-first, LSW-tiebreak
 * ordering as twolcomp.  "lda AR" loads the right MSW, "lda UR" the LSW.
 */
static void
chpcomp(NODE *p)
{
	int u;
	int s = getlab2();
	int e = p->n_label;
	int cb1, cb2;

	cb1 = cb2 = 0;
	u = p->n_op;
	switch (p->n_op) {
	case EQ:
		cb1 = NE;
		cb2 = 0;
		break;
	case NE:
		cb1 = 0;
		cb2 = NE;
		break;
	case LT:
		cb2 = LE;
		cb1 = GE;
		u = ULE;
		break;
	case LE:
		cb2 = LE;
		cb1 = GE;
		u = ULT;
		break;
	case GT:
		cb2 = GE;
		cb1 = LE;
		u = UGE;
		break;
	case GE:
		cb2 = GE;
		cb1 = LE;
		u = UGT;
		break;
	case ULT:
		cb2 = ULE;
		cb1 = UGE;
		u = ULE;
		break;
	case ULE:
		cb2 = ULE;
		cb1 = UGE;
		u = ULT;
		break;
	case UGT:
		cb2 = UGE;
		cb1 = ULE;
		u = UGE;
		break;
	case UGE:
		cb2 = UGE;
		cb1 = ULE;
		u = UGT;
		break;
	}

	if (p->n_op == EQ || p->n_op == NE) {
		/* EQ/NE: LSW first, MSW tiebreaker (as twolcomp). */
		expand(p, 0, "	lda UR\n");
		if (cb1) {
			expand(p, 0, skpWU[cb1-EQ]);
			printf("	  jmp i [.word " LABFMT " ]\n", s);
		}
		if (cb2) {
			expand(p, 0, skpWU[cb2-EQ]);
			printf("	  jmp i [.word " LABFMT " ]\n", e);
		}
		expand(p, 0, "	lda AR\n");
		expand(p, 0, skpWL[u-EQ]);
		printf("	  jmp i [.word " LABFMT " ]\n", e);
	} else {
		/* Ordered: MSW first, LSW tiebreaker (unsigned). */
		expand(p, 0, "	lda AR\n");
		if (cb2) {
			expand(p, 0, skpWL[cb2-EQ]);
			printf("	  jmp i [.word " LABFMT " ]\n", e);
		}
		if (cb1) {
			expand(p, 0, skpWL[cb1-EQ]);
			printf("	  jmp i [.word " LABFMT " ]\n", s);
		}
		expand(p, 0, "	lda UR\n");
		expand(p, 0, skpWU[u-EQ]);
		printf("	  jmp i [.word " LABFMT " ]\n", e);
	}
	/* literal fence: flush all accumulated [.word] literals */
	{
		int f = getlab2();
		printf("	jmp " LABFMT "\n", f);
		deflab(f);
	}
	deflab(s);
}


int
fldexpand(NODE *p, int cookie, char **cp)
{
	return 0;
}

#if 0
/*
 * Assign to a bitfield.
 * Clumsy at least, but what to do?
 */
static void
bfasg(NODE *p)
{
	NODE *fn = p->n_left;
	int shift = UPKFOFF(fn->n_rval);
	int fsz = UPKFSZ(fn->n_rval);
	int andval, tch = 0;

	/* get instruction size */
	switch (p->n_type) {
	case CHAR: case UCHAR: tch = 'b'; break;
	case SHORT: case USHORT: tch = 'w'; break;
	case INT: case UNSIGNED: tch = 'l'; break;
	default: comperr("bfasg");
	}

	/* put src into a temporary reg */
	printf("	mov%c ", tch);
	adrput(stdout, getlr(p, 'R'));
	printf(",");
	adrput(stdout, getlr(p, '1'));
	printf("\n");

	/* AND away the bits from dest */
	andval = ~(((1 << fsz) - 1) << shift);
	printf("	and%c $%d,", tch, andval);
	adrput(stdout, fn->n_left);
	printf("\n");

	/* AND away unwanted bits from src */
	andval = ((1 << fsz) - 1);
	printf("	and%c $%d,", tch, andval);
	adrput(stdout, getlr(p, '1'));
	printf("\n");

	/* SHIFT left src number of bits */
	if (shift) {
		printf("	sal%c $%d,", tch, shift);
		adrput(stdout, getlr(p, '1'));
		printf("\n");
	}

	/* OR in src to dest */
	printf("	or%c ", tch);
	adrput(stdout, getlr(p, '1'));
	printf(",");
	adrput(stdout, fn->n_left);
	printf("\n");
}
#endif

#if 0
/*
 * Push a structure on stack as argument.
 * the scratch registers are already free here
 */
static void
starg(NODE *p)
{
	int sz = attr_find(p->n_ap, ATTR_P2STRUCT)->iarg(0);
	printf("	subl $%d,%%esp\n", sz);
	printf("	pushl $%d\n", sz);
	expand(p, 0, "	pushl AL\n");
	expand(p, 0, "	leal 8(%esp),A1\n");
	expand(p, 0, "	pushl A1\n");
	printf("	call memcpy\n");
	printf("	addl $12,%%esp\n");
}
#endif

/*
 * Compare long against 0.
 * Value is in AC0/AC1.
 */
static void
lzero(NODE *p)
{
	int l = 0;

	switch (p->n_op) {
	case EQ:
		expand(p, 0, "	add# 0,1,snr\n");
		break;
	case NE:
		expand(p, 0, "	add# 0,1,szr\n");
		break;
	case GE:
		expand(p, 0, "	movl# 0,0,snc\n");
		break;
	case LT:
		expand(p, 0, "	movl# 0,0,szc\n");
		break;
	case GT:
		l = getlab2();
		expand(p, 0, "	movl# 0,0,szc\n"); /* high word */
		printf("	jmp " LABFMT "\n", l);
		expand(p, 0, "	add# 0,1,szr\n");
		break;
	case LE:
		expand(p, 0, "	movl# 0,0,szc\n jmp LC\n"); /* high word */
		expand(p, 0, "	add# 0,1,snr\n");
		break;
	default:
		comperr("lzero %d", p->n_op);
	}
	expand(p, 0, "	jmp LC\n");
	if (l)
		printf(LABFMT ":\n", l);
}

/*
 * Compare two long values.
 * Left value is in AC0/AC1, right in memory.
 * AC2 is available for use.
 */
static void
lcmp(NODE *p)
{

	expand(p, 0, "	lda 2,AR\n");
	expand(p, 0, "	sta 2,@sp\n");
	expand(p, 0, "	lda 2,UR\n");
	expand(p, 0, "	sta 2,@sp\n");

	switch (p->n_op) {
	case LE:
		expand(p, 0, "	jsr __pcc_lle\n");
		expand(p, 0, "	jmp LC\n");
		break;

	default:
		comperr("lcmp %d", p->n_op);
	}
}

/*
 * Emit X-relative load/store with automatic re-basing.
 * ND100 X-relative offsets are limited to [-128, 127].
 * For struct copies > 127 words, advance X periodically.
 * xbase tracks the accumulated X advance.
 */
static void
emit_lda_x(int i, int *xbase)
{
	int off = i - *xbase;
	while (off > 127) {
		printf("\taax 0177\n");
		*xbase += 127;
		off -= 127;
	}
	printf("\tlda ,x %d\n", off);
}

static void
emit_sta_x(int i, int *xbase)
{
	int off = i - *xbase;
	while (off > 127) {
		printf("\taax 0177\n");
		*xbase += 127;
		off -= 127;
	}
	printf("\tsta ,x %d\n", off);
}

/*
 * Bug #130: convert the double in TAD to a fixed point integer.
 *
 * DNZ produces only a 16-bit result in A and sets the Z error
 * indicator when the magnitude exceeds 32767, so a single
 * `dnz -020' cannot express a 32-bit long.  The value is instead
 * taken apart in the floating accumulator, one in-range piece at
 * a time (DNZ with scaling s yields value * 2^(16+s)):
 *
 *	hi  = |d| / 65536		dnz -040   (0..32767)
 *	r   = |d| - hi * 65536
 *	mid = r / 256			dnz -030   (0..255)
 *	lo  = r - mid * 256		dnz -020   (0..255)
 *
 * giving AD = (hi, mid*256+lo), negated afterwards if the source
 * was negative.  No step can overflow, so Z is never raised for a
 * value that fits.  With islong == 0 only the low word is kept.
 *
 * Scratch is the helper area at stkcallpos (8 words guaranteed):
 *	+0..+2	original d (sign)	+3..+5	working value
 *	+6	hi			+7	mid / low word
 */
int dtofix_lab;		/* label of the -65536.0 constant, 0 = unused */
int dtofix_lab2;	/* label of the -256.0 constant */

static void
dtofix(int islong)
{
	int pos, done, flab, flab2;

	if (dtofix_lab == 0) {
		dtofix_lab = getlab2();
		dtofix_lab2 = getlab2();
	}
	flab = dtofix_lab;
	flab2 = dtofix_lab2;
	pos = getlab2();
	done = getlab2();

	emit_b_op("stf", stkcallpos);		/* keep sign of original */
	printf("	bskp one 0170 dt\n");
	printf("	  jmp " LABFMT "\n", pos);
	printf("	bset bcm 0170 dt	# |d|\n");
	deflab(pos);
	emit_b_op("stf", stkcallpos + 3);

	printf("	dnz -040		# hi = |d| / 65536\n");
	emit_b_op("sta", stkcallpos + 6);
	printf("	nlz 020\n");
	printf("	fmu i [.word " LABFMT " ]\n", flab);
	emit_b_op("fad", stkcallpos + 3);	/* r = |d| - hi * 65536 */
	emit_b_op("stf", stkcallpos + 3);

	printf("	dnz -030		# mid = r / 256\n");
	emit_b_op("sta", stkcallpos + 7);
	printf("	nlz 020\n");
	printf("	fmu i [.word " LABFMT " ]\n", flab2);
	emit_b_op("fad", stkcallpos + 3);	/* r - mid * 256 */

	printf("	dnz -020		# lo\n");
	emit_b_op("sta", stkcallpos + 3);
	emit_b_op("lda", stkcallpos + 7);
	printf("	sha zin 010\n");
	emit_b_op("add", stkcallpos + 3);	/* A = mid * 256 + lo */

	if (islong) {
		printf("	copy sa dd\n");
		emit_b_op("lda", stkcallpos + 6);
	}

	/* restore the sign of the original value */
	emit_b_op("ldt", stkcallpos);
	printf("	bskp one 0170 dt\n");
	printf("	  jmp " LABFMT "\n", done);
	if (islong) {
		printf("	radd cm1 cld ad1 sd dd\n");
		printf("	radd cm1 cld adc sa da\n");
	} else {
		printf("	radd cm1 cld ad1 sa da\n");
	}
	deflab(done);

}

void
zzzcode(NODE *p, int c)
{
	struct attr *ap;
	NODE *l;
	int n;

	switch (c) {
	case 'A': /* Emit a/t/x depending on assigned reg */
		{
			const char *rn = rnames[regno(getlr(p, '1'))];
			printf("%s", rn);
			/* Append to mnemonic tracker for far B-rel */
			while (*rn && expand_mnem_pos <
			    (int)sizeof(expand_mnem)-1)
				expand_mnem[expand_mnem_pos++] = *rn++;
		}
		break;

	case 'a': /* Emit a/t/x depending on assigned reg 2 */
		printf("%s", rnames[regno(getlr(p, '2'))]);
		break;

	case 'B': /* emit store in a FUNARG (word) */
		{
			char mnem[8];
			int off = stkcallpos + p->n_rval;
			snprintf(mnem, sizeof(mnem), "st%s",
			    rnames[regno(getlr(p, 'L'))]);
			emit_b_op(mnem, off);
		}
		break;

	case 'C': /* emit store in a FUNARG (char *) */
		if (regno(getlr(p, 'L')) == RegAD) {
			emit_b_op("std", stkcallpos+p->n_rval);
		} else {
			emit_b_op("stt", stkcallpos+p->n_rval);
			emit_b_op("stx", stkcallpos+p->n_rval+1);
		}
		break;

	case 'D': /* Argument naming printout */
		printf("%c", rnames[regno(getlr(p, 'L'))][0]);
		break;

	case 'd': /* Upper naming printout */
		printf("%c", rnames[regno(getlr(p, 'L'))][1]);
		break;

	case 'E': /* Emit a/d/t/x depending on assigned reg */
		printf("%s", rnames[regno(getlr(p, 'R'))]);
		break;

	case 'e': /* Emit store instruction for right reg */
		{
			NODE *lp = getlr(p, 'L');
			const char *s;

			/*
			 * If OREG base is A or T, copy to X first.
			 */
			if (lp->n_op == OREG &&
			    (regno(lp) == RegA || regno(lp) == RegT)) {
				printf("copy s%s dx\n\t",
				    rnames[regno(lp)]);
				lp->n_rval = RegX;
				expand_mnem_pos = 0;
			}
			n = regno(getlr(p, 'R'));
			if (n == RegB) {
				/* no STB instruction; copy B to A first */
				printf("copy sb da\n\t");
				expand_mnem_pos = 0;
				s = "sta";
			} else {
				s = NULL;
				printf("st%s", rnames[n]);
			}
			/* Track mnemonic for far B-relative */
			if (s == NULL) {
				expand_mnem_pos = 0;
				expand_mnem[expand_mnem_pos++] = 's';
				expand_mnem[expand_mnem_pos++] = 't';
				expand_mnem[expand_mnem_pos++] =
				    rnames[n][0];
			} else {
				expand_mnem_pos = 0;
				while (*s)
					expand_mnem[expand_mnem_pos++] =
					    *s++;
			}
		}
		break;

	case 'f': /* fix left OREG base: copy A/T to X */
		{
			NODE *sp = getlr(p, 'L');
			if (sp->n_op == OREG &&
			    (regno(sp) == RegA || regno(sp) == RegT)) {
				printf("\tcopy s%s dx\n",
				    rnames[regno(sp)]);
				sp->n_rval = RegX;
				expand_mnem_pos = 0; /* newline resets */
			}
		}
		break;

	case 'j': /* fix right OREG base: copy A/T to X */
		{
			NODE *sp = getlr(p, 'R');
			if (sp->n_op == OREG &&
			    (regno(sp) == RegA || regno(sp) == RegT)) {
				printf("\tcopy s%s dx\n",
				    rnames[regno(sp)]);
				sp->n_rval = RegX;
			}
		}
		break;

	case 'T': /* load global char: word read or LBYT */
		/*
		 * Load a byte-packed global char.  Two cases:
		 *
		 * 1. Simple global (lval==0): word read + shift
		 *    right 8.  Does NOT clobber T or X.  When
		 *    target != A, save/restore A (sha only
		 *    operates on A).  Bug #036.
		 *
		 * 2. Array element (lval>0): compute word offset
		 *    (lval/2) and byte position (lval%2), use
		 *    LBYT.  Same as old Zb but with save/restore
		 *    when target != A.
		 */
		{
			NODE *rn = getlr(p, 'R');
			int dst = regno(getlr(p, '1'));
			CONSZ byteoff = getlval(rn);
			/* signed char: arithmetic shift extends bit 15 */
			const char *shr8 = rn->n_type == CHAR ?
			    "\tsha -010\n" : "\tsha zin -010\n";

			if (byteoff == 0) {
				/* Simple global: word read + shift */
				if (dst == RegA) {
					printf("\tlda ");
					adrput(stdout, rn);
					printf("\t# opltype char\n");
					printf("%s", shr8);
				} else {
					printf("\tcopy sa dd\n");
					printf("\tlda ");
					adrput(stdout, rn);
					printf("\t# opltype char\n");
					printf("%s", shr8);
					printf("\tcopy sa d%c\n",
					    rnames[dst][0]);
					printf("\tcopy sd da\n");
				}
			} else {
				/* Array element: LBYT approach */
				int woff = (int)(byteoff / 2);
				int bidx = (int)(byteoff % 2);
				CONSZ sav = getlval(rn);

				if (dst != RegA)
					printf("\tcopy sa dd\n");
				setlval(rn, woff);
				printf("\tlda [.word ");
				conput(stdout, rn);
				printf("]\n");
				setlval(rn, sav);
				printf("\tcopy sa dt\n");
				if (bidx)
					printf("\tsaa 01\n");
				else
					printf("\trclr da\n");
				printf("\tcopy sa dx\n");
				printf("\tlbyt\n");
				if (rn->n_type == CHAR)
					printf("\tsha 010\n\tsha -010\n");
				if (dst != RegA) {
					printf("\tcopy sa d%c\n",
					    rnames[dst][0]);
					printf("\tcopy sd da\n");
				}
			}
		}
		break;

	case 'F': /* == 0 */
		expand(p, 0, "	skp dAL ueq 0\n");
		expand(p, 0, "	  jmp i [.word LC ]\n");
		/* FALLTHROUGH to literal fence */

	case 'q': /* literal fence: flush assembler delay pool */
		{
			int lab = getlab2();
			printf("\tjmp " LABFMT "\n", lab);
			deflab(lab);
		}
		break;

	case 'w': /* FP comparison: after FSB, test T register */
		/*
		 * After FSB, TAD holds (left - right).
		 * T bit 15 = sign (1 if negative).
		 * Zero if T=0, A=0, D=0.
		 * LC expands to the CBRANCH target label.
		 */
		{
			int o = p->n_op;
			int flab;

			switch (o) {
			case EQ:
				/* true if zero (T&A&D == 0) */
				printf("\tskp dt eql 0\n");
				flab = getlab2();
				printf("\t  jmp " LABFMT "\n", flab);
				printf("\tskp da eql 0\n");
				printf("\t  jmp " LABFMT "\n", flab);
				printf("\tskp dd eql 0\n");
				printf("\t  jmp " LABFMT "\n", flab);
				expand(p, 0,
				    "	jmp i [.word LC ]\n");
				deflab(flab);
				break;
			case NE:
				/* true if non-zero: branch if any != 0 */
				printf("\tskp dt eql 0\n");
				expand(p, 0,
				    "	  jmp i [.word LC ]\n");
				printf("\tskp da eql 0\n");
				expand(p, 0,
				    "	  jmp i [.word LC ]\n");
				printf("\tskp dd eql 0\n");
				expand(p, 0,
				    "	  jmp i [.word LC ]\n");
				break;
			case LT:
				/* true if negative (sign set) */
				printf("\tbskp zro 0170 dt\n");
				expand(p, 0,
				    "	  jmp i [.word LC ]\n");
				break;
			case GE:
				/* true if positive or zero */
				printf("\tbskp one 0170 dt\n");
				expand(p, 0,
				    "	  jmp i [.word LC ]\n");
				break;
			case GT:
				/* true if positive and non-zero */
				printf("\tbskp zro 0170 dt\n");
				flab = getlab2();
				printf("\t  jmp " LABFMT "\n", flab);
				printf("\tskp dt ueq 0\n");
				expand(p, 0,
				    "	  jmp i [.word LC ]\n");
				printf("\tskp da ueq 0\n");
				expand(p, 0,
				    "	  jmp i [.word LC ]\n");
				printf("\tskp dd ueq 0\n");
				expand(p, 0,
				    "	  jmp i [.word LC ]\n");
				deflab(flab);
				break;
			case LE:
				/* true if negative or zero */
				printf("\tbskp zro 0170 dt\n");
				expand(p, 0,
				    "	  jmp i [.word LC ]\n");
				printf("\tskp dt eql 0\n");
				flab = getlab2();
				printf("\t  jmp " LABFMT "\n", flab);
				printf("\tskp da eql 0\n");
				printf("\t  jmp " LABFMT "\n", flab);
				printf("\tskp dd eql 0\n");
				printf("\t  jmp " LABFMT "\n", flab);
				expand(p, 0,
				    "	jmp i [.word LC ]\n");
				deflab(flab);
				break;
			}
			/* literal fence */
			{
				int f = getlab2();
				printf("\tjmp " LABFMT "\n", f);
				deflab(f);
			}
		}
		break;

	case 'm': /* long in memory -> double via NLZ */
		/*
		 * Convert 32-bit long (2 words at AL/UL) to 48-bit FP.
		 * MSW * 65536.0 + unsigned(LSW).
		 * NLZ treats A as signed, so for LSW >= 32768 we
		 * add 65536.0 to correct the sign.
		 */
		{
			int flab, skip, f2;

			flab = getlab2();

			/* MSW -> FP */
			expand(p, 0, "	lda AL\n");
			printf("	nlz 020\n");
			/* save to scratch */
			emit_b_op("stf", stkcallpos);

			/* LSW -> unsigned FP */
			expand(p, 0, "	lda UL\n");
			printf("	nlz 020\n");
			/* if NLZ produced negative (bit 15 set),
			 * the unsigned value needs +65536.0 */
			skip = getlab2();
			printf("	bskp one 0170 dt\n");
			printf("	  jmp " LABFMT "\n", skip);
			printf("	fad i [.word " LABFMT
			    " ]\n", flab);
			deflab(skip);

			/* save LSW FP, load MSW FP, mul 65536, add */
			emit_b_op("stf", stkcallpos + 3);
			emit_b_op("ldf", stkcallpos);
			printf("	fmu i [.word " LABFMT
			    " ]\n", flab);
			emit_b_op("fad", stkcallpos + 3);

			/* literal fence + 65536.0 constant */
			f2 = getlab2();
			printf("	jmp " LABFMT "\n", f2);
			deflab(flab);
			/* 65536.0 = T:040021 A:0100000 D:0 */
			printf("	.word 040021\n");
			printf("	.word 0100000\n");
			printf("	.word 0\n");
			deflab(f2);
		}
		break;

	case 'X': /* double in TAD -> 32-bit long in AD */
		dtofix(1);
		break;

	case 'x': /* double in TAD -> 16-bit int in A */
		dtofix(0);
		break;

	case 'p': /* emit STF in a FUNARG (double/float) */
		emit_b_op("stf", stkcallpos + p->n_rval);
		break;

	case 'G': /* shift constant */
		l = getlr(p, 'R');
		printf("0%o", (int)getlval(l));
		break;

	case 'g': /* negated shift constant (for right shift) */
		l = getlr(p, 'R');
		printf("-0%o", (int)getlval(l));
		break;

	case 'H': /* load into B class */
		{
			/*
			 * For OREG with A/T base, copy to X first.
			 * For OPLTYPE, p is the OREG itself (leaf type).
			 */
			NODE *sp = getlr(p, 'L');
			if (sp->n_op == OREG &&
			    (regno(sp) == RegA || regno(sp) == RegT)) {
				printf("\tcopy s%s dx\n",
				    rnames[regno(sp)]);
				sp->n_rval = RegX;
			}
			if (regno(getlr(p, '1')) == RegAD) {
				expand(p, 0, "	ldd AL\n");
			} else if (regno(getlr(p, '1')) == RegTX) {
				expand(p, 0, "	ldt AL\n	ldx UL\n");
			} else
				comperr("ZH");
		}
		break;

	case 'h': /* load long from right SOREG into result BREG */
		{
			NODE *sp = getlr(p, 'R');
			if (sp->n_op == OREG &&
			    (regno(sp) == RegA || regno(sp) == RegT)) {
				printf("\tcopy s%s dx\n",
				    rnames[regno(sp)]);
				sp->n_rval = RegX;
			}
			if (regno(getlr(p, '1')) == RegAD) {
				expand(p, 0, "	ldd AR\n");
			} else if (regno(getlr(p, '1')) == RegTX) {
				expand(p, 0, "	ldt AR\n	ldx UR\n");
			} else
				comperr("Zh");
		}
		break;

	case 'y': /* load long constant into result BREG pair */
		if (regno(getlr(p, '1')) == RegAD) {
			expand(p, 0, "	lda UR\n	copy sa dd\n	lda AR\n");
		} else if (regno(getlr(p, '1')) == RegTX) {
			expand(p, 0, "	ldt AR\n	ldx UR\n");
		} else
			comperr("Zy");
		break;

	case 'I': /* AL from a B class */
		printf("%c", rnames[regno(getlr(p, 'L'))][0]);
		break;

	case 'i': /* A1 from a B class */
		printf("%c", rnames[regno(getlr(p, '1'))][0]);
		break;

	case 'J': /* long comparison */
		twolcomp(p);
		break;

	case 'K': /* Store B reg */
		{
			NODE *lp = getlr(p, 'L');
			int rr = regno(getlr(p, 'R'));

			/*
			 * If OREG base is A or T, copy to X first.
			 * ND100 only supports B and X relative addressing.
			 */
			if (lp->n_op == OREG &&
			    (regno(lp) == RegA || regno(lp) == RegT)) {
				if (rr == RegTX) {
					/*
					 * Value in TX, base in A/T:
					 * copy sa dx clobbers X (byte
					 * index).  Use D as scratch
					 * (NEVER(RegD) in template).
					 */
					printf("\tcopy sx dd\n");
					printf("\tcopy s%s dx\n",
					    rnames[regno(lp)]);
					lp->n_rval = RegX;
					expand(p, 0,
					    "	stt AL\n");
					printf("\tcopy sd da\n");
					expand(p, 0,
					    "	sta UL\n");
					printf("\tcopy sd dx\n");
					break;
				}
				printf("\tcopy s%s dx\n",
				    rnames[regno(lp)]);
				lp->n_rval = RegX;
			}
			if (rr == RegAD) {
				expand(p, 0, "	std AL\n");
			} else {
				expand(p, 0, "	stt AL\n");
				expand(p, 0, "	stx UL\n");
			}
		}
		break;

	case 'l': /* small constant load: saa for -128..127, lda otherwise */
		{
			int cv = (int)getlval(getlr(p, 'L'));
			if (cv >= -128 && cv < 128) {
				expand(p, 0, "	saZA ");
				printf("0%o", cv & 0377);
			} else {
				int lab;
				expand(p, 0, "	ldZA ");
				printf("[.word 0%o]",
				    (int)getlval(getlr(p, 'L')) & 0177777);
				printf("\n");
				/* literal fence */
				lab = getlab2();
				printf("\tjmp " LABFMT "\n", lab);
				deflab(lab);
			}
		}
		break;

	case 'L': /* small numeric constant */
		printf("0%o", (int)getlval(getlr(p, 'L')) & 0377);
		break;

	case 'M': /* constant into char * */
		if (p->n_name[0]) {
			/*
			 * Named symbol with offset (e.g. &buf[4]).
			 * The offset is in BYTES (from offcon for char
			 * pointer arithmetic), but the assembler's
			 * sym+N syntax treats N as WORDS.  Convert:
			 *   word_offset = byte_offset / 2
			 *   byte_index  = byte_offset % 2
			 * Then emit ldt with the word offset and set X
			 * to the byte index.
			 */
			CONSZ bytoff = getlval(p);
			CONSZ woff = bytoff >> 1;
			int bidx = (int)(bytoff & 1);
			char lsw = rnames[regno(getlr(p, '1'))][1];
			/*
			 * Byte index first: for the AD pair it goes
			 * through A, which then gets the word address.
			 */
			if (bidx == 0)
				printf("	rclr d%c\n", lsw);
			else if (lsw == 'x')
				printf("	sax 01\n");
			else
				printf("	saa 01\n	copy sa d%c\n", lsw);
			setlval(p, woff);
			expand(p, 0, "	ldZi AL\n");
			setlval(p, bytoff);
		} else {
			/* numeric constant: word addr = value, byte idx = 0 */
			int cv = (int)getlval(p);
			char msw = rnames[regno(getlr(p, '1'))][0];
			char lsw = rnames[regno(getlr(p, '1'))][1];
			if (cv == 0) {
				printf("	rclr d%c\n", msw);
			} else {
				printf("	ld%c [.word 0%o]\n",
				    msw, cv & 0177777);
			}
			printf("	rclr d%c\n", lsw);
		}
		break;

	case 'N': /* compare two long */
		lcmp(p);
		break;

	case 'n': /* struct copy with NAME/ICON (global) support */
		{
			int sz, i;
			NODE *lp, *rp;
			CONSZ lv_save_l, lv_save_r;

			ap = attr_find(p->n_ap, ATTR_P2STRUCT);
			if (ap == NULL)
				comperr("Zn: no P2STRUCT");
			sz = (ap->iarg(0) + 1) / 2; /* struct size in words, rounded up */

			lp = getlr(p, 'L');
			rp = getlr(p, 'R');
			lv_save_l = getlval(lp);
			lv_save_r = getlval(rp);

			for (i = 0; i < sz; i++) {
				/* load from source */
				setlval(rp, lv_save_r + i);
				printf("\tlda i [.word ");
				conput(stdout, rp);
				printf(" ]\n");
				/* store to dest */
				setlval(lp, lv_save_l + i);
				printf("\tsta i [.word ");
				conput(stdout, lp);
				printf(" ]\n");
			}
			setlval(lp, lv_save_l);
			setlval(rp, lv_save_r);
			/* literal fence */
			{
				int f = getlab2();
				printf("\tjmp " LABFMT "\n", f);
				deflab(f);
			}
		}
		break;

	case 'U': /* struct copy: NAME dest, src addr in A */
		{
			int sz, i;
			NODE *lp;
			CONSZ lv_save;

			ap = attr_find(p->n_ap, ATTR_P2STRUCT);
			if (ap == NULL)
				comperr("ZU: no P2STRUCT");
			sz = (ap->iarg(0) + 1) / 2; /* struct size in words, rounded up */

			lp = getlr(p, 'L');
			lv_save = getlval(lp);

			/* A holds source address, copy to X */
			printf("\tcopy sa dx\n");
			{
				int xbase = 0;
				for (i = 0; i < sz; i++) {
					emit_lda_x(i, &xbase);
					setlval(lp, lv_save + i);
					printf("\tsta i [.word ");
					conput(stdout, lp);
					printf(" ]\n");
				}
			}
			setlval(lp, lv_save);
			/* literal fence */
			{
				int f = getlab2();
				printf("\tjmp " LABFMT "\n", f);
				deflab(f);
			}
		}
		break;

	case 'k': /* struct copy: OREG dest, NAME src */
		{
			int sz, i, dst_off;
			int dst_base;
			NODE *rp;
			CONSZ lv_save;

			ap = attr_find(p->n_ap, ATTR_P2STRUCT);
			if (ap == NULL)
				comperr("ZI: no P2STRUCT");
			sz = (ap->iarg(0) + 1) / 2; /* struct size in words, rounded up */

			rp = getlr(p, 'R');
			dst_off = (int)getlval(getlr(p, 'L'));
			dst_base = regno(getlr(p, 'L'));
			lv_save = getlval(rp);

			if (dst_base != RegB) {
				/*
				 * Non-B dest (register pointer deref).
				 * Copy word-by-word: load source via
				 * inline literal (P-relative, no X),
				 * set X from dest ptr, store via X.
				 * No scratch buffer needed.  Bug #033/#037.
				 */
				for (i = 0; i < sz; i++) {
					setlval(rp, lv_save + i);
					printf("\tlda i [.word ");
					conput(stdout, rp);
					printf(" ]\n");
					if (dst_base == RegX)
						;
					else
						printf("\tcopy s%c dx\n",
						    rnames[dst_base][0]);
					printf("\tsta ,x %d\n",
					    dst_off + i);
				}
				setlval(rp, lv_save);
			} else {
				for (i = 0; i < sz; i++) {
					setlval(rp, lv_save + i);
					printf("\tlda i [.word ");
					conput(stdout, rp);
					printf(" ]\n");
					emit_b_op("sta", dst_off + i);
				}
				setlval(rp, lv_save);
			}
			/* literal fence */
			{
				int f = getlab2();
				printf("\tjmp " LABFMT "\n", f);
				deflab(f);
			}
		}
		break;

	case 'V': /* struct copy: both sides are OREGs */
		{
			int sz, i, dst_off, src_off;
			int dst_base, src_base;
			int src_direct, dst_direct;
			NODE *lp, *rp;

			ap = attr_find(p->n_ap, ATTR_P2STRUCT);
			if (ap == NULL)
				comperr("ZV: no P2STRUCT");
			sz = (ap->iarg(0) + 1) / 2; /* struct size in words, rounded up */

			lp = getlr(p, 'L');
			rp = getlr(p, 'R');
			dst_off = (int)getlval(lp);
			src_off = (int)getlval(rp);
			dst_base = regno(lp);
			src_base = regno(rp);

			/*
			 * Determine if each side is a direct
			 * B-relative struct slot or needs pointer
			 * dereference.  Non-B base means oreg2
			 * resolved a pointer (e.g., OREG ,a 8).
			 * B-relative with PTR type means the
			 * slot holds a pointer value that must
			 * be dereferenced.  Bug #102/#103.
			 */
			src_direct = (src_base == RegB &&
			    !ISPTR(rp->n_type));
			dst_direct = (dst_base == RegB &&
			    !ISPTR(lp->n_type));

			if (src_direct && dst_direct) {
				/*
				 * Both B-relative direct structs.
				 * Per-word copy with spill awareness.
				 * (Bug #105 follow-up #2.)
				 */
				for (i = 0; i < sz; i++) {
					emit_b_op("lda", src_off + i);
					emit_b_op("sta", dst_off + i);
				}
			} else {
				/*
				 * One or both sides need pointer
				 * dereference.  Use two-phase copy
				 * through scratch area at stkcallpos
				 * (same approach as ZW).  Bug #102/#103.
				 *
				 * Bug #107: the scratch area at
				 * stkcallpos has at most argsz+1
				 * words before it overlaps near-zone
				 * locals.  For structs that exceed
				 * the safe limit, use a 2-word-only
				 * scratch approach that stores just
				 * the source and dest pointers.
				 */
				int argsz = maxargsz < 8 ? 8 : maxargsz;
				int safe_scratch = argsz + 1;

				if (sz + 1 <= safe_scratch) {
				/*
				 * Small struct: fits in scratch gap.
				 * Use the fast two-phase copy.
				 *
				 * Scratch layout: [0..sz-1] = struct
				 * words, [sz] = saved dest ptr (if
				 * dest is non-B and would be clobbered
				 * by phase 1).
				 */

				/*
				 * Save dest base register to scratch
				 * if it will be clobbered by phase 1.
				 * Non-B base (e.g. RegA) means the
				 * regalloc put the computed dest addr
				 * in that register, but phase 1 loads
				 * will overwrite it.
				 */
				if (!dst_direct && dst_base != RegB) {
					printf("\tcopy s%c da\n",
					    rnames[dst_base][0]);
					emit_b_op("sta",
					    stkcallpos + sz);
				}

				/* Phase 1: read source into scratch */
				if (src_direct) {
					for (i = 0; i < sz; i++) {
						emit_b_op("lda",
						    src_off + i);
						emit_b_op("sta",
						    stkcallpos + i);
					}
				} else if (src_base == RegB) {
					/* B-relative PTR: load ptr */
					emit_b_op("lda", src_off);
					printf("\tcopy sa dx\n");
					for (i = 0; i < sz; i++) {
						printf("\tlda ,x %d\n", i);
						emit_b_op("sta",
						    stkcallpos + i);
					}
				} else {
					/* Non-B base register */
					printf("\tcopy s%c dx\n",
					    rnames[src_base][0]);
					for (i = 0; i < sz; i++) {
						printf("\tlda ,x %d\n",
						    src_off + i);
						emit_b_op("sta",
						    stkcallpos + i);
					}
				}

				/* Phase 2: write scratch to dest */
				if (dst_direct) {
					for (i = 0; i < sz; i++) {
						emit_b_op("lda",
						    stkcallpos + i);
						emit_b_op("sta",
						    dst_off + i);
					}
				} else if (dst_base == RegB) {
					/* B-relative PTR: load ptr */
					emit_b_op("lda", dst_off);
					printf("\tcopy sa dx\n");
					for (i = 0; i < sz; i++) {
						emit_b_op("lda",
						    stkcallpos + i);
						printf("\tsta ,x %d\n", i);
					}
				} else {
					/* Non-B: reload saved ptr */
					emit_b_op("lda",
					    stkcallpos + sz);
					printf("\tcopy sa dx\n");
					for (i = 0; i < sz; i++) {
						emit_b_op("lda",
						    stkcallpos + i);
						printf("\tsta ,x %d\n",
						    dst_off + i);
					}
				}

				} else {
				/*
				 * Bug #107: Large struct that exceeds
				 * safe scratch.  Use 2-word scratch
				 * (source and dest pointers only) and
				 * word-by-word copy alternating X
				 * between source and dest.  Uses D
				 * as value register during transfer.
				 */
				int sp, dp;

				/* Resolve source pointer */
				if (src_direct) {
					/*
					 * Source is direct B-relative:
					 * no pointer deref needed.
					 * Use emit_b_op (preserves X).
					 */
					sp = -1;
				} else {
					if (src_base == RegB) {
						emit_b_op("lda", src_off);
					} else {
						printf("\tcopy s%c da\n",
						    rnames[src_base][0]);
					}
					emit_b_op("sta",
					    stkcallpos);
					sp = 0;
				}

				/* Resolve dest pointer */
				if (dst_direct) {
					dp = -1;
				} else {
					if (dst_base == RegB) {
						emit_b_op("lda", dst_off);
					} else {
						printf("\tcopy s%c da\n",
						    rnames[dst_base][0]);
					}
					emit_b_op("sta",
					    stkcallpos + 1);
					dp = 1;
				}

				for (i = 0; i < sz; i++) {
					/* Load source word */
					if (sp < 0) {
						emit_b_op("lda",
						    src_off + i);
					} else {
						emit_b_op("lda",
						    stkcallpos);
						printf("\tcopy sa dx\n");
						printf("\tlda ,x %d\n", i);
					}
					/* Store to dest */
					if (dp < 0) {
						emit_b_op("sta",
						    dst_off + i);
					} else {
						printf("\tcopy sa dd\n");
						emit_b_op("lda",
						    stkcallpos + 1);
						printf("\tcopy sa dx\n");
						printf("\tcopy sd da\n");
						printf("\tsta ,x %d\n", i);
					}
				}

				}
			}
		}
		break;

	case 'W': /* efcode struct copy: both sides hold pointers to struct */
		{
			int sz, i, src_ptr_off, dst_ptr_off;
			int argsz_w, safe_w;

			ap = attr_find(p->n_ap, ATTR_P2STRUCT);
			if (ap == NULL)
				comperr("ZW: no P2STRUCT");
			sz = (ap->iarg(0) + 1) / 2; /* struct size in words, rounded up */

			/* Left is OREG: B-relative temp holding dest ptr */
			dst_ptr_off = (int)getlval(getlr(p, 'L'));
			/* Right is OREG: B-relative temp holding src ptr */
			src_ptr_off = (int)getlval(getlr(p, 'R'));

			argsz_w = maxargsz < 8 ? 8 : maxargsz;
			safe_w = argsz_w + 1;

			if (sz <= safe_w) {
				/*
				 * Small struct: fits in scratch gap.
				 * Two-phase copy through scratch.
				 */
				emit_b_op("lda", src_ptr_off);
				printf("\tcopy sa dx\n");
				{
					int xbase = 0;
					for (i = 0; i < sz; i++) {
						emit_lda_x(i, &xbase);
						emit_b_op("sta",
						    stkcallpos + i);
					}
				}
				emit_b_op("lda", dst_ptr_off);
				printf("\tcopy sa dx\n");
				{
					int xbase = 0;
					for (i = 0; i < sz; i++) {
						emit_b_op("lda",
						    stkcallpos + i);
						emit_sta_x(i, &xbase);
					}
				}
			} else {
				/*
				 * Bug #107: Large struct exceeds
				 * safe scratch.  Use 2-word scratch
				 * for pointers only.
				 */
				emit_b_op("lda", src_ptr_off);
				emit_b_op("sta", stkcallpos);
				emit_b_op("lda", dst_ptr_off);
				emit_b_op("sta",
				    stkcallpos + 1);
				for (i = 0; i < sz; i++) {
					emit_b_op("lda",
					    stkcallpos);
					printf("\tcopy sa dx\n");
					printf("\tlda ,x %d\n", i);
					printf("\tcopy sa dd\n");
					emit_b_op("lda",
					    stkcallpos + 1);
					printf("\tcopy sa dx\n");
					printf("\tcopy sd da\n");
					printf("\tsta ,x %d\n", i);
				}
			}
		}
		break;

	case 'P': /* struct assign: src addr in A, dest is OREG */
		{
			int sz, i, off;
			int need_fence = 0;
			int dst_base;

			ap = attr_find(p->n_ap, ATTR_P2STRUCT);
			if (ap == NULL)
				comperr("ZP: no P2STRUCT");
			sz = (ap->iarg(0) + 1) / 2; /* struct size in words, rounded up */

			off = (int)getlval(getlr(p, 'L'));
			dst_base = regno(getlr(p, 'L'));

			/*
			 * If dest OREG base is not B (e.g., register
			 * pointer dereference where base=T or A),
			 * use two-phase copy: source -> scratch,
			 * then scratch -> dest via X.  Bug #033.
			 */
			if (dst_base != RegB) {
				/*
				 * Non-B dest: copy word-by-word.
				 * Use D to swap X between source and
				 * dest for each word.  No scratch
				 * buffer needed.  Bug #033/#037.
				 */
				printf("\tcopy sa dx\n"); /* X = src */
				for (i = 0; i < sz; i++) {
					printf("\tlda ,x %d\n", i);
					printf("\tcopy sx dd\n");
					if (dst_base != RegX)
						printf("\tcopy s%c dx\n",
						    rnames[dst_base][0]);
					printf("\tsta ,x %d\n", off + i);
					printf("\tcopy sd dx\n");
				}
				break;
			}

			/* Move source addr to X for indexed access */
			printf("\tcopy sa dx\n");
			printf("\tcopy sa dd\n"); /* save source base in D */

			/* dest is B-relative OREG */
			for (i = 0; i < sz; i++) {
				int doff = off + i;
				int drange = (doff >= -128 && doff <= 127);
				printf("\tlda ,x %d\n", i);
				if (!drange) {
					printf("\tcopy sa dt\n");
					printf("\tcopy sb da\n");
					emit_add_imm(doff);
					printf("\tcopy sa dx\n");
					printf("\tcopy st da\n");
					printf("\tsta ,x 0\n");
					/* restore X to source addr */
					printf("\tcopy sd dx\n");
				} else
					emit_b_op("sta", doff);
			}
			if (need_fence) {
				int f = getlab2();
				printf("\tjmp " LABFMT "\n", f);
				deflab(f);
			}
		}
		break;

	case 'O': /* struct FUNARG: copy to outgoing arg area */
		{
			int sz, i, offset;

			ap = attr_find(p->n_ap, ATTR_P2STRUCT);
			if (ap == NULL)
				comperr("ZO: no P2STRUCT");
			sz = (ap->iarg(0) + 1) / 2; /* struct size in words, rounded up */
			offset = stkcallpos + p->n_rval;

			printf("\tcopy sa dx\n"); /* X = source addr */
			printf("\tcopy sa dd\n"); /* save source base in D */
			for (i = 0; i < sz; i++) {
				int doff = offset + i;
				int drange = (doff >= -128 &&
				    doff <= 127);
				printf("\tlda ,x %d\n", i);
				if (!drange) {
					printf("\tcopy sa dt\n");
					printf("\tcopy sb da\n");
					emit_add_imm(doff);
					printf("\tcopy sa dx\n");
					printf("\tcopy st da\n");
					printf("\tsta ,x 0\n");
					/* restore X to source addr */
					printf("\tcopy sd dx\n");
				} else
					emit_b_op("sta", doff);
			}
		}
		break;

	case 'Q': /* struct assign */
		/* right is in ac2, left is name or oreg */
		l = getlr(p, 'L');
		if (l->n_op == NAME) {
			l->n_op = ICON;
			expand(p, 0, "	lda 0,AL\n");
			l->n_op = NAME;
		} else { /* in OREG */
			printf("	lda 0,[.word %d]\n", (int)getlval(l));
			printf("	add 3,0\n");
		}
		ap = attr_find(p->n_ap, ATTR_P2STRUCT);
		printf("	lda 1,[.word %d]\n", -(ap->iarg(0) >> 1));
		printf("	jsr __stcpy\n");
		break;

	case 'r': /* charptr diff: byte count from two SOREG charptrs */
		/*
		 * Both operands are LONG-typed OREGs containing
		 * charptrs (AL=T word, UL=X byte; AR=T, UR=X).
		 * A = (left.T - right.T)*2 + (left.X - right.X)
		 * Use expand() for spill-safe OREG access.
		 */
		expand(p, 0, "	lda AL\n");    /* A = left.T */
		expand(p, 0, "	sub AR\n");    /* A = left.T - right.T */
		printf("\tradd sa da\n");       /* A = word_diff * 2 */
		emit_b_op("sta", stkcallpos); /* save */
		expand(p, 0, "	lda UL\n");    /* A = left.X */
		expand(p, 0, "	sub UR\n");    /* A = left.X - right.X */
		emit_b_op("add", stkcallpos); /* A = diff */
		break;

	case 'Y': /* BREG to BREG charptr copy (emit move if different) */
		{
			int sr = regno(getlr(p, 'R'));
			int dr = regno(getlr(p, 'L'));
			if (sr != dr) {
				printf("\tcopy s%c d%c\n",
				    rnames[sr][0], rnames[dr][0]);
				printf("\tcopy s%c d%c\n",
				    rnames[sr][1], rnames[dr][1]);
			}
		}
		break;

	case 'b': /* Load byte from packed char NAME (global/static) */
		/*
		 * NAME node has byte offset from offcon().
		 * Chars are packed 2 per word on ND100.
		 * Compute word addr and byte index, use lbyt.
		 */
		{
			NODE *rn = getlr(p, 'R');
			CONSZ byteoff = getlval(rn);
			int wordoff = (int)(byteoff / 2);
			int byteidx = (int)(byteoff % 2);
			char *sym = rn->n_name;

			/* T = word address of the symbol */
			printf("\tlda [.word ");
			if (sym && *sym) {
				printf("%s", sym);
				if (wordoff)
					printf("+0%o", wordoff);
			} else
				printf("0%o", wordoff);
			printf("]\n");
			printf("\tcopy sa dt\n");
			/* X = byte index within word */
			if (byteidx)
				printf("\tsaa 01\n");
			else
				printf("\trclr da\n");
			printf("\tcopy sa dx\n");
			printf("\tlbyt\n");
		}
		break;

	case 'c': /* Store byte to packed char NAME (global/static) */
		/*
		 * Left (dest) is SNAME with byte offset.
		 * Right (src) is SAREG or SZERO.
		 * Compute charptr, sbyt the value.
		 */
		{
			NODE *ln = getlr(p, 'L');
			NODE *rn = getlr(p, 'R');
			CONSZ byteoff = getlval(ln);
			int wordoff = (int)(byteoff / 2);
			int byteidx = (int)(byteoff % 2);
			char *sym = ln->n_name;
			int is_zero = (rn->n_op == ICON &&
			    getlval(rn) == 0 && rn->n_name[0] == 0);

			/*
			 * Save the value in D if not zero store.  It is in
			 * the right operand's register, not always A (x ^= l
			 * with a long l left it in T and the 0377 mask in A,
			 * and the mask was stored).
			 */
			if (!is_zero)
				printf("\tcopy s%s dd\n",
				    rn->n_op == REG ? rnames[regno(rn)] : "a");
			/* T = word address */
			printf("\tlda [.word ");
			if (sym && *sym) {
				printf("%s", sym);
				if (wordoff)
					printf("+0%o", wordoff);
			} else
				printf("0%o", wordoff);
			printf("]\n");
			printf("\tcopy sa dt\n");
			/* X = byte index */
			if (byteidx)
				printf("\tsaa 01\n");
			else
				printf("\trclr da\n");
			printf("\tcopy sa dx\n");
			/* A = value to store */
			if (is_zero)
				printf("\trclr da\n");
			else
				printf("\tcopy sd da\n");
			printf("\tsbyt\n");
		}
		break;

	case 's': /* unsigned 16-bit / or % by a constant, into resc1 */
		/*
		 * D = dividend, A free.  The constant goes into the scratch
		 * register S (never A or D); the quotient (DIV) or remainder
		 * (MOD) ends in S, which is the result.  A divisor of 1 or
		 * with bit 15 set is handled without RDIV, see 'o'.
		 */
		{
			NODE *rn = getlr(p, 'R');
			const char *sr = rnames[regno(getlr(p, '1'))];
			int v = (int)(getlval(rn) & 0177777);
			int isdiv = (p->n_op == DIV);
			int lsub, ldone;

			if (v == 1) {
				if (isdiv)
					printf("\tcopy sd d%s\n", sr);
				else
					printf("\trclr d%s\n", sr);
				break;
			}
			if (v <= 0177)
				printf("\tsa%s 0%o\n", sr, v);
			else
				printf("\tld%s [.word 0%o]\n", sr, v);
			printf("\trclr da\n");
			if (v < 0100000) {
				printf("\trdiv s%s da\n", sr);
			} else {
				lsub = getlab2();
				ldone = getlab2();
				printf("\tskp dd mlst s%s\n", sr);
				printf("\tjmp " LABFMT "\n", lsub);
				printf("\tjmp " LABFMT "\n", ldone);
				printf(LABFMT ":\n", lsub);
				printf("\trsub s%s dd\n", sr);
				printf("\tsaa 01\n");
				printf(LABFMT ":\n", ldone);
			}
			printf("\tcopy s%s d%s\n", isdiv ? "a" : "d", sr);
		}
		break;

	case 'o': /* unsigned 16-bit divide: D = dividend, T = divisor */
		/*
		 * RDIV divides the SIGNED 32-bit A:D by the SIGNED T.
		 * For unsigned int that is wrong when the divisor has
		 * bit 15 set (it acts negative) and when the divisor is 1
		 * with a dividend >= 0100000 (quotient overflows 16 bits).
		 *   divisor bit 15 set: quotient 0 or 1, one subtract.
		 *   divisor 1: quotient = dividend, remainder 0.
		 * Leaves quotient in A, remainder in D, like RDIV.
		 */
		{
			int lbig, lone, lsub, ldone;

			lbig = getlab2();
			lone = getlab2();
			lsub = getlab2();
			ldone = getlab2();

			printf("\trclr da\n");
			printf("\tbskp zro 0170 dt\n");
			printf("\tjmp " LABFMT "\n", lbig);
			printf("\tsaa 01\n");
			printf("\tskp dt ueq sa\n");
			printf("\tjmp " LABFMT "\n", lone);
			printf("\trclr da\n");
			printf("\trdiv st da\n");
			printf("\tjmp " LABFMT "\n", ldone);
			printf(LABFMT ":\n", lone);
			printf("\tcopy sd da\n");
			printf("\trclr dd\n");
			printf("\tjmp " LABFMT "\n", ldone);
			printf(LABFMT ":\n", lbig);
			printf("\tskp dd mlst st\n");
			printf("\tjmp " LABFMT "\n", lsub);
			printf("\tjmp " LABFMT "\n", ldone);
			printf(LABFMT ":\n", lsub);
			printf("\trsub st dd\n");
			printf("\tsaa 01\n");
			printf(LABFMT ":\n", ldone);
		}
		break;

	case 'R': /* LBYT with byte pointer offset adjustment */
		{
			CONSZ off;
			int i;

			/*
			 * B-relative OREGs hold charptrs loaded into TX
			 * by NLEFT(RegTX).  The offset is the stack word
			 * position, NOT a byte offset -- skip adjustment.
			 */
			if (p->n_op == OREG &&
			    p->n_rval != FPREG)
				off = getlval(p);
			else
				off = 0;
			if (off > 0) {
				for (i = 0; i < off; i++)
					printf("\trinc dx\n");
			} else if (off < 0) {
				for (i = 0; i < -off; i++)
					printf("\trdcr dt\n\trinc dx\n");
			}
			printf("\tlbyt");
		}
		break;

	case 'S': /* SBYT with byte pointer offset adjustment */
		{
			NODE *sl = p->n_left;
			CONSZ off;
			int i;

			/*
			 * B-relative OREGs hold charptrs loaded into TX
			 * by NLEFT(RegTX).  The offset is the stack word
			 * position, NOT a byte offset -- skip adjustment.
			 */
			if (sl->n_op == OREG &&
			    sl->n_rval != FPREG)
				off = getlval(sl);
			else
				off = 0;
			if (off > 0) {
				for (i = 0; i < off; i++)
					printf("\trinc dx\n");
			} else if (off < 0) {
				for (i = 0; i < -off; i++)
					printf("\trdcr dt\n\trinc dx\n");
			}
			printf("\tsbyt");
		}
		break;

	case 'v': /* char ptr comparison via word-by-word */
		/*
		 * Compare two char pointers word-by-word.
		 * MSW = word address (A/T), LSW = byte offset (D/X).
		 * Same register layout as long in BREG pairs, so
		 * reuse twolcomp which does MSW-first comparison.
		 *
		 * This replaces the old sha-zin-1 byte-address
		 * conversion which overflows for word addresses
		 * >= 32768 (0x8000): word_addr*2 wraps to 0 in
		 * 16 bits, causing false NULL matches (Bug #91).
		 */
		twolcomp(p);
		break;

	case 'u': /* char ptr comparison, right operand in memory */
		/*
		 * Left char pointer in a register pair, right char pointer
		 * still in memory (SNAME/SOREG).  Only one CLASSB pair is
		 * needed; the right operand's words are read into scratch A.
		 * Avoids the two-NRES(RegTX)-load conflict that arises when
		 * both operands are global/constant char pointers.
		 */
		chpcomp(p);
		break;

	case 'Z': /* compare long against 0 */
		lzero(p);
		break;

	default:
		comperr("zzzcode %c", c);
	}
}

/*ARGSUSED*/
int
rewfld(NODE *p)
{
	return(1);
}

int canaddr(NODE *);
int
canaddr(NODE *p)
{
	int o = p->n_op;

	if (o==NAME || o==REG || o==ICON || o==OREG ||
	    (o==UMUL && shumul(p->n_left, SOREG)))
		return(1);
	return(0);
}

/*
 * Does the bitfield shape match?
 */
int
flshape(NODE *p)
{
	int o = p->n_op;

cerror("flshape");
	if (o == OREG || o == REG || o == NAME)
		return SRDIR; /* Direct match */
	if (o == UMUL && shumul(p->n_left, SOREG))
		return SROREG; /* Convert into oreg */
	return SRREG; /* put it into a register */
}

/* INTEMP shapes must not contain any temporary registers */
/* XXX should this go away now? */
int
shtemp(NODE *p)
{
	return 0;
#if 0
	int r;

	if (p->n_op == STARG )
		p = p->n_left;

	switch (p->n_op) {
	case REG:
		return (!istreg(p->n_rval));

	case OREG:
		r = p->n_rval;
		if (R2TEST(r)) {
			if (istreg(R2UPK1(r)))
				return(0);
			r = R2UPK2(r);
		}
		return (!istreg(r));

	case UMUL:
		p = p->n_left;
		return (p->n_op != UMUL && shtemp(p));
	}

	if (optype(p->n_op) != LTYPE)
		return(0);
	return(1);
#endif
}

void
adrcon(CONSZ val)
{
	printf("[" CONFMT "]", val);
}

/*
 * Conput prints out a constant.
 */
void
conput(FILE *fp, NODE *p)
{
	int val = getlval(p);

	switch (p->n_op) {
	case NAME:
	case ICON:
		if (p->n_name[0] != '\0') {
			fprintf(fp, "%s", p->n_name);
			if (val)
				fprintf(fp, "+0%o", val & 0177777);
		} else
			fprintf(fp, "0%o", val & 0177777);
		return;

	default:
		comperr("illegal conput, p %p op %d", p, p->n_op);
	}
}

/*ARGSUSED*/
void
insput(NODE *p)
{
	comperr("insput");
}

/*
 * Write out the upper address, like the upper register of a 2-register
 * reference, or the next memory location.
 */
void
upput(NODE *p, int size)
{
//printf("upput\n");
//fwalk(p, e2print, 0);
	if (!(p->n_op == OREG && spill_active && regno(p) == RegB &&
	    (int)getlval(p) < -(spill_near_limit)))
		expand_flush();
	switch (p->n_op) {
	case REG:
		printf("%c", rnames[p->n_rval][1]);
		break;

	case NAME:
	case OREG:
		/*
		 * For spill mode: if the ORIGINAL offset is in
		 * the spill zone, the +1 word must also go to
		 * _ovf.  If we just add +1 and call adrput, the
		 * +1 offset might fall exactly at the boundary
		 * and NOT trigger the spill redirect, causing
		 * the MSW and LSW to go to different memory
		 * areas (BSS vs stack).  Handle this explicitly.
		 */
		if (p->n_op == OREG && spill_active &&
		    regno(p) == RegB &&
		    (int)getlval(p) < -(spill_near_limit) &&
		    far_before_mnem((int)getlval(p) + 1)) {
			/* address computed before the held mnemonic */
		} else if (p->n_op == OREG && spill_active &&
		    regno(p) == RegB &&
		    (int)getlval(p) < -(spill_near_limit)) {
			/*
			 * Far upper word: compute addr of base+1
			 * and use indirect B[-3].
			 */
			int boff = (int)getlval(p) + 1;
			char mnem[12];
			char *mp;

			expand_flush();

			mp = expand_mnem;
			while (*mp == '\t' || *mp == ' ')
				mp++;
			{
				int i = 0;
				while (*mp && *mp != ' ' && *mp != '\t'
				    && i < (int)sizeof(mnem)-1)
					mnem[i++] = *mp++;
				mnem[i] = '\0';
			}
			far_after_check(mnem);

			/* Upper word: same as adrput far but offset+1 */
			if (mnem[0] == 's' && mnem[1] == 't') {
				/* store upper word; A kept in B[-5] */
				fprintf(stdout, ",b -3\n");
				if (mnem[2] != 'a')
					printf("\tsta ,b -5\n");
				printf("\tcopy sb da\n");
				emit_add_imm(boff);
				printf("\tsta ,b -4\n");
				if (mnem[2] == 'x')
					printf("\tldx ,b -3\n");
				else if (mnem[2] == 't')
					printf("\tldt ,b -3\n");
				else
					printf("\tlda ,b -3\n");
				if (mnem[2] != 'a')
					printf("\tlda ,b -5\n");
				printf("\t%s i ,b -4", mnem);
			} else {
				/* load upper word */
				if (mnem[2] == 'a' ||
				    (mnem[2] == 'd' || mnem[2] == 'f')) {
					/* lda/ldd/ldf: A overwritten */
					fprintf(stdout, ",b -3\n");
					printf("\tcopy sb da\n");
					emit_add_imm(
					    boff & 0xFFFF);
					printf("\tsta ,b -3\n");
					printf("\t%s i ,b -3", mnem);
				} else {
					/* ldx/ldt: save A */
					fprintf(stdout, ",b -3\n");
					printf("\tsta ,b -4\n");
					printf("\tcopy sb da\n");
					emit_add_imm(
					    boff & 0xFFFF);
					printf("\tsta ,b -3\n");
					printf("\tlda ,b -4\n");
					printf("\t%s i ,b -3", mnem);
				}
			}
		} else {
			setlval(p, getlval(p) + 1);
			adrput(stdout, p);
			setlval(p, getlval(p) - 1);
		}
		break;
	case ICON:
		if (p->n_type == LONG || p->n_type == ULONG)
			printf("[.word 0%o ]",
			    (int)(getlval(p) & 0177777));
		else
			printf("[.word 0 ]");
		break;
	case PCONV:
		printf("%c", rnames[regno(p)][1]);
		break;
	default:
		comperr("upput bad op %d size %d", p->n_op, size);
	}
}

void
adrput(FILE *io, NODE *p)
{
	static int loop;
	/* output an address, with offsets, from p */

	if (loop++) {
		nerrors = 1;
		comperr("circular error");
	}

	if (p->n_op == FLD)
		p = p->n_left;

	if (p->n_op == OREG && spill_active && regno(p) == RegB &&
	    (int)getlval(p) < -(spill_near_limit) &&
	    far_before_mnem((int)getlval(p))) {
		loop = 0;
		return;
	}
	expand_flush();

	switch (p->n_op) {
	case NAME:
		fprintf(io, "i ");
		/* FALLTHROUGH */
	case ICON:
		fputc('[', io);
		fprintf(io, ".word ");
		/*
		 * Bug #108: the >> 16 extraction is for inline long
		 * CONSTANTS (ICON with type LONG), emitting the MSW.
		 * It must NOT apply to NAME nodes, which represent
		 * memory addresses for indirect access.  A NAME with
		 * type LONG means "address of a long variable", not
		 * "a long constant value".  Without the n_op check,
		 * std i [.word addr] emits addr>>16 (=0 for small
		 * addresses) instead of the actual address.
		 */
		if (p->n_op == ICON &&
		    (p->n_type == LONG || p->n_type == ULONG) &&
		    p->n_name[0] == '\0')
			printf(CONFMT, getlval(p) >> 16);
		else
			conput(io, p);
		fputc(']', io);
		break;

	case OREG:
		if (p->n_name[0])
			comperr("name in OREG");
		if (regno(p) != RegX && regno(p) != RegB &&
		    regno(p) != RegTX &&
		    regno(p) != RegA && regno(p) != RegT)
			comperr("bad OREG base reg %d (%s)",
			    regno(p), rnames[regno(p)]);
		/*
		 * Far B-relative: offset beyond 8-bit range.
		 * Use indirect through near-zone scratch slot:
		 * 1. Complete current instruction to B[-3] (harmless)
		 * 2. Compute target address into B[-3] (or B[-4])
		 * 3. Re-emit instruction with indirect B[-3]
		 *
		 * For stores: first op saves value to B[-3],
		 * preamble computes addr to B[-4], restore, store.
		 * For loads: first op is garbage (overwritten).
		 */
		if (spill_active && regno(p) == RegB &&
		    (int)getlval(p) < -(spill_near_limit)) {
			int boff = (int)getlval(p);
			char mnem[12];
			int is_store, is_dbl;
			char *mp;

			/* Extract mnemonic from expand_mnem[] */
			mp = expand_mnem;
			while (*mp == '\t' || *mp == ' ')
				mp++;
			{
				int i = 0;
				while (*mp && *mp != ' ' && *mp != '\t'
				    && i < (int)sizeof(mnem)-1)
					mnem[i++] = *mp++;
				mnem[i] = '\0';
			}

			far_after_check(mnem);
			is_store = (mnem[0] == 's' && mnem[1] == 't');
			is_dbl = (mnem[2] == 'd' || mnem[2] == 'f');

			if (is_store && mnem[2] == 'f') {
				/*
				 * stf writes T,A,D: save to B[-5..-3] (at
				 * ,b -3 it would overwrite B[-1] = NNN).
				 */
				fprintf(io, ",b -5\n");
				printf("\tcopy sb da\n");
				emit_add_imm(boff);
				printf("\tsta ,b -2\n");
				printf("\tldd ,b -4\n");
				printf("\t%s i ,b -2", mnem);
			} else if (is_store && is_dbl) {
				/* std: save A,D to B[-3..-2] */
				fprintf(io, ",b -3\n");
				printf("\tcopy sb da\n");
				emit_add_imm(boff);
				printf("\tsta ,b -5\n");
				printf("\tldd ,b -3\n");
				printf("\t%s i ,b -5", mnem);
			} else if (is_store) {
				/* value saved by first op; A kept in B[-5] */
				fprintf(io, ",b -3\n");
				if (mnem[2] != 'a')
					printf("\tsta ,b -5\n");
				printf("\tcopy sb da\n");
				emit_add_imm(boff);
				printf("\tsta ,b -4\n");
				/* restore value and store through ptr */
				if (mnem[2] == 'a')
					printf("\tlda ,b -3\n");
				else if (mnem[2] == 'x')
					printf("\tldx ,b -3\n");
				else if (mnem[2] == 't')
					printf("\tldt ,b -3\n");
				if (mnem[2] != 'a')
					printf("\tlda ,b -5\n");
				printf("\t%s i ,b -4", mnem);
			} else if (mnem[2] == 'a' || is_dbl) {
				/* lda/ldd/ldf: A being loaded, no save */
				fprintf(io, ",b -3\n");
				printf("\tcopy sb da\n");
				emit_add_imm(boff);
				printf("\tsta ,b -3\n");
				printf("\t%s i ,b -3", mnem);
			} else {
				/* ldx/ldt: A might be live, save it */
				fprintf(io, ",b -3\n");
				printf("\tsta ,b -4\n");
				printf("\tcopy sb da\n");
				emit_add_imm(boff);
				printf("\tsta ,b -3\n");
				printf("\tlda ,b -4\n");
				printf("\t%s i ,b -3", mnem);
			}
		} else {
			int base = regno(p);
			if (base == RegA || base == RegT)
				base = RegX;
			printf(",%s %d", rnames[base],
			    (int)getlval(p));
		}
		break;

	case REG:
		if (p->n_type == LONG || p->n_type == ULONG ||
		    (ISPTR(p->n_type) &&
		    (BTYPE(p->n_type) == CHAR || BTYPE(p->n_type) == CHAR)))
			fprintf(io, "%c", rnames[p->n_rval][0]);
		else
			fprintf(io, "%c", rnames[p->n_rval][0]);
		break;

	case PCONV:
		printf("%c", rnames[regno(p)][0]);
		break;

	case UMUL:
		/*
		 * UMUL reaching adrput means the address couldn't be
		 * formed as an OREG (e.g., absolute memory-mapped
		 * variables like the BSD u-area at 0xE400).
		 * Compute the effective address and emit indirect.
		 */
		/*
		 * UMUL reaching adrput: absolute-address memory
		 * (like BSD u-area at 0xE400).  Emit as indirect
		 * P-relative addressing: i [.word addr].
		 * Use conput for the address (not adrput, which
		 * would add another i [.word] wrapper).
		 */
		{
			NODE *child = p->n_left;

			if (child->n_op == REG) {
				/* Address in register: use ,R 0 */
				printf(",%s 0",
				    rnames[child->n_rval]);
			} else if (child->n_op == ICON ||
			    child->n_op == NAME) {
				printf("i [.word ");
				conput(io, child);
				printf(" ]");
			} else if (child->n_op == PLUS &&
			    child->n_right->n_op == ICON) {
				NODE *l = child->n_left;
				int off = (int)getlval(
				    child->n_right);
				if (l->n_op == REG) {
					int r = l->n_rval;
					if (r == RegA || r == RegT)
						r = RegX;
					if (off >= -128 && off <= 127)
						printf(",%s %d",
						    rnames[r], off);
					else {
						/*
						 * Large offset: add to
						 * register inline.
						 * NOTE: clobbers the reg.
						 */
						printf(",%s 0\n",
						    rnames[r]);
					}
				} else if (l->n_op == NAME ||
				    l->n_op == ICON) {
					CONSZ lv_save = getlval(l);
					setlval(l, lv_save + off);
					printf("i [.word ");
					conput(io, l);
					printf(" ]");
					setlval(l, lv_save);
				} else {
					comperr("UMUL adrput: PLUS "
					    "L.op=%d", l->n_op);
				}
			} else {
				comperr("UMUL adrput: child op=%d",
				    child->n_op);
			}
		}
		break;

	default:
		comperr("illegal address, op %d, node %p", p->n_op, p);
		break;

	}
	loop = 0;
}

/*   printf conditional and unconditional branches */
void
cbgen(int o, int lab)
{
	comperr("cbgen");
}

static void
sumasz(NODE *p, void *v)
{
	struct attr *ap;

	if (p->n_op == CALL) {
		if ((ap = attr_find(p->n_ap, ATTR_STKADJ)) == NULL)
			comperr("sumasz");
		if (maxargsz < ap->iarg(0))
			maxargsz = ap->iarg(0);
		return;
	}
	/*
	 * STASG via the ZW template uses the call-args scratch
	 * zone (stkcallpos..stkcallpos+sz-1) as a two-phase copy
	 * buffer.  Account for the struct size in maxargsz so the
	 * scratch doesn't overlap with locals/TEMPs.  Without this
	 * accounting, scratch writes can clobber TEMPs that hold
	 * the source/dest pointers, breaking the copy.
	 * (Bug #105 follow-up #2.)
	 */
	if (p->n_op == STASG) {
		ap = attr_find(p->n_ap, ATTR_P2STRUCT);
		if (ap != NULL) {
			int sz = (ap->iarg(0) + 1) / 2; /* size in words, rounded up */
			/*
			 * ZV may need sz+1 words: sz for struct data
			 * plus 1 for saved dest pointer.  Bug #103.
			 */
			if (maxargsz < sz + 1)
				maxargsz = sz + 1;
		}
		/* Bug #102: UMUL strip in mycanon(), after OREG formation */
	}
}

/*
 * CLASSB register demotion: when a function has >2 char*
 * TEMPs (register candidates), demote the least-used ones
 * to stack OREGs.  This prevents the register allocator from
 * trying to fit 3+ CLASSB pairs into 2 hardware pairs, which
 * causes an infinite spill loop.
 *
 * Strategy: count frequency of each CLASSB TEMP. Keep the 2
 * most frequently used in registers, demote the rest to stack.
 * This matches the Data General Nova approach (1 pair = 1 max
 * register charptr variable).
 */
#define MAX_CLASSB_TEMPS 32

struct classb_info {
	int tnum;	/* TEMP number */
	int freq;	/* use count */
};

static struct classb_info classb_temps[MAX_CLASSB_TEMPS];
static int nclassb;
static int classb_cooccur;	/* 2+ CLASSB TEMPs in same tree */

static void
count_classb(NODE *p, void *arg)
{
	int i, tnum;

	if (p->n_op != TEMP)
		return;
	if (gclass(p->n_type) != CLASSB || !ISPTR(p->n_type))
		return;
	{
		TWORD bt = BTYPE(p->n_type);
		if (bt != CHAR && bt != UCHAR && bt != VOID)
			return;
	}

	tnum = regno(p);
	for (i = 0; i < nclassb; i++) {
		if (classb_temps[i].tnum == tnum) {
			classb_temps[i].freq++;
			return;
		}
	}
	if (nclassb < MAX_CLASSB_TEMPS) {
		classb_temps[nclassb].tnum = tnum;
		classb_temps[nclassb].freq = 1;
		nclassb++;
	}
}

/*
 * Check if a single expression tree references 2+ distinct
 * CLASSB TEMPs.  If so, they overlap in liveness and with
 * only 2 CLASSB pairs available, any CLASSA node at that
 * point will have 2 CLASSB neighbors -> uncolorable.
 */
static int tree_classb_ids[MAX_CLASSB_TEMPS];
static int tree_nclassb;

static void
tree_count_classb(NODE *p, void *arg)
{
	int i, tnum;

	if (p->n_op != TEMP)
		return;
	if (gclass(p->n_type) != CLASSB || !ISPTR(p->n_type))
		return;

	tnum = regno(p);
	for (i = 0; i < tree_nclassb; i++) {
		if (tree_classb_ids[i] == tnum)
			return;
	}
	if (tree_nclassb < MAX_CLASSB_TEMPS)
		tree_classb_ids[tree_nclassb++] = tnum;
}

/* Map from TEMP number to stack offset for demoted TEMPs */
static int demote_map[MAX_CLASSB_TEMPS][2]; /* [tnum, offset] */
static int ndemote_map;

static void
demote_classb(NODE *p, void *arg)
{
	int i, tnum;

	if (p->n_op != TEMP)
		return;

	tnum = regno(p);
	for (i = 0; i < ndemote_map; i++) {
		if (demote_map[i][0] == tnum) {
			/* Convert TEMP to OREG on stack */
			p->n_op = OREG;
			p->n_rval = FPREG;
			setlval(p, demote_map[i][1]);
			return;
		}
	}
}

static void
classb_demote_excess(struct interpass *ipole)
{
	struct interpass *ip;
	int i, j, worst, worst_idx;
	int ndemoted = 0;

	nclassb = 0;
	classb_cooccur = 0;

	/* Phase 1: count CLASSB TEMP frequencies */
	DLIST_FOREACH(ip, ipole, qelem) {
		if (ip->type != IP_NODE)
			continue;
		walkf(ip->ip_node, count_classb, 0);
	}

	if (nclassb <= 1)
		return;	/* 0 or 1 pair, no demotion needed */

	/*
	 * Phase 1b: check for co-occurrence of 2+ CLASSB TEMPs
	 * in a single expression tree.  If found, even 2 TEMPs
	 * exceed the machine's capacity (2 CLASSB pairs = all
	 * 4 AREG, no room for CLASSA nodes at that point).
	 */
	if (nclassb == 2) {
		DLIST_FOREACH(ip, ipole, qelem) {
			if (ip->type != IP_NODE)
				continue;
			tree_nclassb = 0;
			walkf(ip->ip_node, tree_count_classb, 0);
			if (tree_nclassb >= 2) {
				classb_cooccur = 1;
				break;
			}
		}
		if (!classb_cooccur)
			return;	/* 2 TEMPs never overlap, OK */
	}

	/*
	 * Phase 2: keep the top N highest-frequency TEMPs.
	 * N = 1 if co-occurrence detected (2 pairs too tight),
	 * N = 2 otherwise (3+ TEMPs but no overlap problem).
	 * Demote the rest to stack OREGs.
	 */
	ndemote_map = 0;
	{
		int keep = classb_cooccur ? 1 : 2;
		while (nclassb - ndemoted > keep) {
			worst = 999999;
			worst_idx = -1;
			for (i = 0; i < nclassb; i++) {
				if (classb_temps[i].freq < 0)
					continue;
				if (classb_temps[i].freq < worst) {
					worst = classb_temps[i].freq;
					worst_idx = i;
				}
			}
			if (worst_idx < 0)
				break;

			classb_temps[worst_idx].freq = -1;
			j = freetemp(2);  /* 2 words for char* */
			demote_map[ndemote_map][0] =
			    classb_temps[worst_idx].tnum;
			demote_map[ndemote_map][1] = j;
			ndemote_map++;
			ndemoted++;
		}
	}

	/* Phase 3: walk all trees and convert demoted TEMPs */
	if (ndemote_map > 0) {
		DLIST_FOREACH(ip, ipole, qelem) {
			if (ip->type != IP_NODE)
				continue;
			walkf(ip->ip_node, demote_classb, 0);
		}
	}
}

void
myreader(struct interpass *ipole)
{
	struct interpass *ip;
	int actual_NNN;

	if (x2debug)
		printip(ipole);

	DLIST_FOREACH(ip, ipole, qelem) {
		if (ip->type != IP_NODE)
			continue;
		walkf(ip->ip_node, sumasz, 0);
	}

	/*
	 * CLASSB register pressure reduction: demote excess
	 * char* TEMPs to stack OREGs before register allocation.
	 */
	classb_demote_excess(ipole);

	/*
	 * Early spill detection: compute spill_active before
	 * register allocation so that notoff() and offstar()
	 * can accept far-zone B-relative OREGs.  The actual
	 * .comm emission and label allocation happen later
	 * in prologue().
	 *
	 * Use the INITIAL p2maxautooff (from pass1), not the
	 * current value which may have grown from spill-loop
	 * freetemp calls.  This prevents the spill mechanism
	 * from activating mid-loop, which would change codegen
	 * behavior and prevent convergence.
	 */
	{
		int initial_auto = p2env.epp->ipp_autos;
		int argsz_est = maxargsz < 8 ? 8 : maxargsz;
		actual_NNN = initial_auto + argsz_est;
		/*
		 * Also estimate spill growth from TEMPs.
		 * Each TEMP may need ~2-3 words of stack
		 * during the spill loop.  If the estimated
		 * total exceeds 127, preemptively activate.
		 */
		{
			int numtemps = p2env.epp->ip_tmpnum -
			    p2env.ipp->ip_tmpnum;
			int est_spill = initial_auto + numtemps * 2;
			if (actual_NNN > 127 || est_spill > 127) {
				spill_active = 1;
				{
					int argsz = maxargsz < 8 ? 8 : maxargsz;
					spill_near_limit = 127 - argsz;
				}
			} else {
				spill_active = 0;
			}
		}
	}
}

/*
 * Strip STARG from FUNARG(STARG(addr)) for struct-by-value args.
 * strargs() wraps struct args as STARG(ADDROF(expr)), and fun_call()
 * wraps all args in FUNARG (no AV_STK_PUSH on ND100).  Result is
 * FUNARG(STARG(addr)) which no template can match.  Strip the STARG
 * leaving FUNARG(addr) -- the FUNARG already has ATTR_P2STRUCT.
 */
static void
strip_starg(NODE *p, void *v)
{
	NODE *starg, *addr;

	if (p->n_op == FUNARG && p->n_left->n_op == STARG) {
		starg = p->n_left;
		addr = starg->n_left;
		starg->n_left = NULL;
		nfree(starg);
		p->n_left = addr;
	}
}

/*
 * Strip UMUL from STASG LHS when it dereferences a pointer
 * stored in an OREG.  Without this, ZV (B-to-B stack copy)
 * matches because shumul() lets UMUL pass as SOREG, and
 * getlval on the UMUL node returns 0, generating sta ,b 0
 * which overwrites the frame header.  After stripping, the
 * OREG with PTR type makes ZW (pointer deref both sides)
 * match instead.  Bug #102.
 *
 * Must run in mycanon (after OREG formation), not myreader,
 * because TEMPs have not been converted to OREGs yet in
 * myreader.
 */
static void
strip_stasg_umul(NODE *p, void *v)
{
	NODE *l, *oreg;

	if (p->n_op != STASG)
		return;
	l = p->n_left;
	if (l->n_op != UMUL)
		return;
	oreg = l->n_left;
	if (oreg->n_op != OREG || !ISPTR(oreg->n_type))
		return;
	/*
	 * Only strip when RHS is also a pointer OREG, so ZW
	 * (pointer deref both sides) matches.  If RHS is SNAME
	 * or direct struct OREG, leave the UMUL for ZP/Zk.
	 */
	if (p->n_right->n_op != OREG || !ISPTR(p->n_right->n_type))
		return;
	l->n_left = NULL;
	nfree(l);
	p->n_left = oreg;
}

void
mycanon(NODE *p)
{
	walkf(p, strip_starg, 0);
	walkf(p, strip_stasg_umul, 0);
}

void
myoptim(struct interpass *ip)
{
}

void
rmove(int s, int d, TWORD t)
{
	int sc = GCLASS(s), dc = GCLASS(d);

	if (sc == CLASSB && dc == CLASSB) {
		/* B-class register pair copy: AD<->TX */
		printf("	copy s%c d%c\n", rnames[s][0], rnames[d][0]);
		printf("	copy s%c d%c\n", rnames[s][1], rnames[d][1]);
		return;
	}
	/*
	 * Ignore spurious rmove from frame pointer (B).
	 * gencode() calls rmove(l->n_rval, lr, ...) for OREG nodes,
	 * where n_rval is the base register, not a data register.
	 * B is not allocatable (RSTATUS[5]=0), so this is always
	 * from an OREG's base register -- the template loads the
	 * actual value.
	 */
	if (s == FPREG)
		return;
	if (sc != dc)
		comperr("rmove: class mismatch s=%s(%d) d=%s(%d) t=0x%x",
		    rnames[s], sc, rnames[d], dc, t);
	printf("	copy s%s d%s\n", rnames[s], rnames[d]);
}

/*
 * For class c, find worst-case displacement of the number of
 * registers in the array r[] indexed by class.
 * Return true (1) if we always can find a color.
 */
int
COLORMAP(int c, int *r)
{
	int num = 0;

	switch (c) {
	case CLASSA:
		if (r[CLASSC]) {
			if ((r[CLASSA]|r[CLASSB]) == 0)
				num = 1;
			break;
		}
		if (r[CLASSB]) {
			if (r[CLASSB] == 1 && r[CLASSA] < 2)
				num = 1;
			break;
		}
		if (r[CLASSA] < 4)
			num = 1;
		break;

	case CLASSB:
		if (r[CLASSC])
			break;
		if (r[CLASSB]) {
			/*
			 * 2 CLASSB pairs (AD, TX) = 4 AREG regs.
			 * 1 neighbor: uses 1 pair (2 AREG).  Free
			 *   pair has 2 AREG -> allow <=2 CLASSA.
			 * 2 neighbors: uses both pairs (4 AREG).
			 *   No free AREG -> allow 0 CLASSA.
			 */
			if (r[CLASSB] == 1 && r[CLASSA] <= 2)
				num = 1;
			else if (r[CLASSB] == 2 && r[CLASSA] == 0)
				num = 1;
			break;
		}
		if (r[CLASSA] < 4)
			num = 1;
		break;

	case CLASSC:
		if ((r[CLASSB]|r[CLASSC]|r[CLASSA]) == 0)
			num = 1;
	}
	return num;
}

char *rnames[] = {
	"a", "d", "t", "x", "l", "b", "p", "ad", "adt", "tx",
};

/*
 * Return a class suitable for a specific type.
 */
int
gclass(TWORD t)
{
	return (t == LONG || t == ULONG) ? CLASSB :
		(t == FLOAT || t == DOUBLE || t == LDOUBLE) ? CLASSC :
		(t == (PTR|CHAR) || t == (PTR|UCHAR)) ? CLASSB : CLASSA;
}

/*
 * Calculate argument sizes.
 */
void
lastcall(NODE *p)
{
}

/*
 * Special shapes.
 */
int
special(NODE *p, int shape)
{
	switch (shape) {
	case S8BIT:
		if (p->n_op != ICON || p->n_name[0] != '\0')
			return SRNOPE;
		return getlval(p) >= -128 && getlval(p) < 128;
	case SBOREG:
		if (p->n_op == OREG && regno(p) == RegB)
			return SRDIR;
		return SRNOPE;
	}
	return SRNOPE;
}

/*
 * Target-dependent command-line options.
 */
void
mflags(char *str)
{
}
/*
 * Do something target-dependent for xasm arguments.
 * Supposed to find target-specific constraints and rewrite them.
 */
int
myxasm(struct interpass *ip, NODE *p)
{
	struct interpass *ip2;
	int reg, c, cw;
	NODE *in = 0, *ut = 0;
	char *w;
	TWORD t;

	cw = xasmcode(p->n_name);
	if (cw & (XASMASG|XASMINOUT))
		ut = p->n_left;
	if ((cw & XASMASG) == 0)
		in = p->n_left;

	c = XASMVAL(cw);
	switch (c) {
	case 'a': reg = RegA; break;
	default:
		return 0;
	}
	w = p->n_name = tmpstrdup(p->n_name);
	if (*w == '=')
		w++;
	*w++ = 'r';
	*w = 0;

	t = p->n_left->n_type;
	if (in && ut)
		in = tcopy(in);
	p->n_left = mklnode(REG, 0, reg, t);
	if (ut) {
		ip2 = ipnode(mkbinode(ASSIGN, ut, tcopy(p->n_left), t));
		DLIST_INSERT_AFTER(ip, ip2, qelem);
	}
	if (in) {
		ip2 = ipnode(mkbinode(ASSIGN, tcopy(p->n_left), in, t));
		DLIST_INSERT_BEFORE(ip, ip2, qelem);
	}
	return 1;
}
