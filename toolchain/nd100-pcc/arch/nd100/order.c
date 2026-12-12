/*	$Id: order.c,v 1.9 2021/11/21 16:31:04 ragge Exp $	*/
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

#include <string.h>

int canaddr(NODE *);

/*
 * Spill state from local2.c prologue().
 * When spill_active, far-zone B-relative OREGs are accepted
 * here and redirected to .bss overflow area by adrput().
 */
extern int spill_active;
extern int spill_near_limit;

/* is it legal to make an OREG or NAME entry which has an
 * offset of off, (from a register of r), if the
 * resulting thing had type t */
int
notoff(TWORD t, int r, CONSZ off, char *cp)
{
	if (x2debug)
		printf("notoff: t %x r %d off %ld\n", t, r, off);

	/*
	 * ND100 only supports B-relative and X-relative addressing.
	 * Also allow TX (char pointer pair, handled by ZR/ZS zzzcodes).
	 * Accept A and T as OREG bases - Zf/Zj/Ze/ZK/ZH zzzcodes will
	 * copy them to X before the actual memory reference.
	 * Accept AD as OREG base for char pointer operations -
	 * NLEFT(RegTX) in the UMUL template will rmove AD->TX
	 * before ZR/ZS access the byte.
	 */
	if (r != RegB && r != RegX && r != RegTX &&
	    r != RegA && r != RegT && r != RegAD)
		return 1;
	if (off < -128 || off > 127) {
		/*
		 * Far-zone offset: accept if spill mode is active
		 * and this is a B-relative access.  adrput() will
		 * redirect to .bss overflow area via indirect
		 * P-relative addressing.
		 *
		 * Also accept if spill is not yet active but the
		 * offset is B-relative -- the spill loop may have
		 * grown p2autooff beyond the initial estimate.
		 * prologue() will detect this and enable spill.
		 */
		if (spill_active && r == RegB)
			return 0;  /* OK, handled by spill */
		return 1;
	}
	return(0);  /* YES */
}

/*
 * Turn a UMUL-referenced node into OREG.
 * Be careful about register classes, this is a place where classes change.
 */
void
offstar(NODE *p, int shape)
{
	NODE *r;
	int c;

	if (x2debug)
		printf("offstar(%p, %s)\n", p, prcook(shape));

	c = INAREG;
	if (p->n_type == (PTR|CHAR) || p->n_type == (PTR|UCHAR))
		c = INBREG;

	r = p->n_right;
	if ((p->n_op == PLUS || p->n_op == MINUS) && r->n_op == ICON) {
		int inrange = (getlval(r) >= -128 && getlval(r) <= 127);
		int spillok = (spill_active && isreg(p->n_left) &&
		    p->n_left->n_rval == RegB && r->n_name[0] == 0);
		if (inrange || spillok) {
			if (!isreg(p->n_left))
				(void)geninsn(p->n_left, c);
			return;
		}
	}
	/*
	 * Large offset or non-standard base: materialize the
	 * full address into a register.  geninsn evaluates the
	 * PLUS(base, offset) into a single register with offset 0.
	 * The OREG then forms as (reg, 0) which is always valid.
	 */
	(void)geninsn(p, c);
}

/*
 * Do the actual conversion of offstar-found OREGs into real OREGs.
 */
void
myormake(NODE *q)
{
	if (x2debug) {
		printf("myormake(%p)\n", q);
fwalk(q, e2print, 0);
}
}

/*
 * Shape matches for UMUL.  Cooperates with offstar().
 */
int
shumul(NODE *p, int shape)
{

	if (x2debug)
		printf("shumul(%p)\n", p);

	/* Turns currently anything into OREG on x86 */
	if (shape & SOREG)
		return SROREG;
	return SRNOPE;
}

/*
 * Rewrite operations on binary operators (like +, -, etc...).
 * Called as a result of table lookup.
 */
int
setbin(NODE *p)
{
	NODE *r, *s;

	if (x2debug)
		printf("setbin(%p) op=%d\n", p, p->n_op);

	switch (p->n_op) {
	case MINUS:
		/*
		 * Convert MINUS to PLUS + UMINUS.
		 * Some templates only exist for PLUS.
		 * Not for a MINUS whose operands differ in type from the
		 * result: the char pointer difference MINUS int(long, long)
		 * built by clocal() only has the Zr template, and a
		 * PLUS int(long, UMINUS long) matches nothing.
		 */
		if (p->n_left->n_type != p->n_type ||
		    p->n_right->n_type != p->n_type)
			return 0;
		r = p->n_right;
		if (r->n_op == ICON && r->n_name[0] == 0) {
			setlval(r, -getlval(r));
		} else {
			s = talloc();
			s->n_type = r->n_type;
			s->n_op = UMINUS;
			s->n_left = r;
			s->n_rval = 0;
			s->n_su = 0;
			p->n_right = s;
		}
		p->n_op = PLUS;
		return 1;
	}
	return 0;
}

/* setup for assignment operator */
int
setasg(NODE *p, int cookie)
{
	if (x2debug)
		printf("setasg(%p)\n", p);

	return(0);
}

/* setup for unary operator */
int
setuni(NODE *p, int cookie)
{
	return 0;
}

/*
 * Set evaluation order of a binary node if it differs from default.
 * Returns: 1 = left first, -1 = right first, 0 = default.
 *
 * The ND100 has only 2 CLASSB register pairs (AD, TX) but 4 CLASSA
 * registers (A, D, T, X).  When one subtree needs a B pair and the
 * other does not, evaluate the B-needing side first so it gets first
 * pick before registers are consumed by the other side.
 */
int
setorder(NODE *p)
{
	int lo = p->n_op;
	int lc, rc;

	if (optype(lo) != BITYPE)
		return 0;

	/* Fix #44: Force constants in comparisons to be pre-loaded into registers.
	 * ND100 SKP instruction only works with registers, not memory.
	 * If right operand is a constant (ICON/FCON), evaluate it first so
	 * it gets loaded into a register before the comparison.
	 */
	if ((lo == EQ || lo == NE || lo == LT || lo == LE || lo == GT || lo == GE ||
	     lo == ULT || lo == ULE || lo == UGT || lo == UGE) &&
	    (p->n_right->n_op == ICON || p->n_right->n_op == FCON))
		return -1;	/* right first (evaluate constant) */

	/* Ensure SCONV operations are evaluated first so the
	 * comparison templates can match register-to-register comparisons.
	 * When left operand is SCONV, evaluate it first to produce a register.
	 */
	if (p->n_left && p->n_left->n_op == SCONV)
		return 1;	/* left first */

	lc = gclass(p->n_left->n_type);
	rc = gclass(p->n_right->n_type);

	if (rc == CLASSB && lc != CLASSB)
		return -1;	/* right first */
	if (lc == CLASSB && rc != CLASSB)
		return 1;	/* left first */

	return 0;
}
/*
 * Set registers "live" at function calls (like arguments in registers).
 * This is for liveness analysis of registers.
 */
int *
livecall(NODE *p)
{
	static int r[1] = { -1 }; /* Terminate with -1 */

	return &r[0];
}

/*
 * Signal whether the instruction is acceptable for this target.
 */
int
acceptable(struct optab *op)
{
	return 1;
}
