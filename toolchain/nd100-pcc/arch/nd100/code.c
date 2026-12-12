/*	$Id: code.c,v 1.16 2023/08/12 08:54:51 ragge Exp $	*/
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


# include "pass1.h"
# include <string.h>

#ifdef LANG_CXX
#define P1ND NODE
#define p1alloc talloc
#define p1nfree nfree
#define p1fwalk fwalk
#define p1tcopy ccopy
#define p1listf listf
#else
#define	sap sss
#define	n_type ptype
#undef	n_ap
#define	n_ap pss
#undef	n_df
#define	n_df pdf
#endif

/*
 * cause the alignment to become a multiple of n
 * never called for text segment.
 */
void
defalign(int n)
{
	/* alignment are always correct */
}

/*
 * Print out assembler segment name.
 */
void
setseg(int seg, char *name)
{
	switch (seg) {
	case PROG: name = ".text"; break;
	case DATA:
	case LDATA: name = ".data"; break;
	case STRNG:
	case RDATA: name = ".data"; break;
	case UDATA: break;
	default:
		cerror((char *)__func__);
	}
	printf("\t%s\n", name);
}

/*
 * Define everything needed to print out some data (or text).
 * This means segment, alignment, visibility, etc.
 */
void
defloc(struct symtab *sp)
{
	char *name;

	name = getexname(sp);

	if (ISFTN(sp->stype))
		return;
	if (sp->sclass == EXTDEF)
		printf("\t.globl %s\n", name);
	if (sp->slevel == 0)
		printf("%s:\n", name);
	else
		printf(LABFMT ":\n", sp->soffset);
}

/* make a common declaration for id, if reasonable */
void
defzero(struct symtab *sp)
{
	int off;
	char *name;

	name = getexname(sp);
	off = tsize(sp->stype, sp->sdf, sp->sap);
	SETOFF(off, SZINT);
	off /= SZINT;

	if (sp->sclass == STATIC) {
		if (sp->slevel == 0) {
			printf("\t.local %s\n", name);
		} else
			printf("\t.local " LABFMT "\n", sp->soffset);
	}
	if (sp->slevel == 0) {
		printf("\t.comm %s,0%o\n", name, off);
	} else
		printf("\t.comm " LABFMT ",0%o\n", sp->soffset, off);
}


static int strtemp;	/* tempnode nr for hidden struct-return pointer */

/*
 * code for the end of a function
 * deals with struct return here
 */
void
efcode(void)
{
	extern P1ND *cftnod;
	P1ND *p, *q, *dst, *src;

	if (cftnsp->stype != STRTY+FTN && cftnsp->stype != UNIONTY+FTN)
		return;

	/* cftnod is NULL if function never executes "return val" */
	if (cftnod == NULL)
		goto retptr;

	/*
	 * Create STASG to copy struct from *cftnod to *strtemp.
	 * Use block(STASG) directly rather than buildtree(ASSIGN)
	 * to avoid the framework's ADDROF on the right child
	 * (we want both sides as raw B-relative OREGs for the
	 * ZW zzzcode to extract offsets).
	 *
	 * Left = strtemp (INT temp holding dest pointer).
	 * Right = cftnod (PTR+STRTY temp holding src pointer).
	 * ZW dereferences both pointers via X register.
	 */
	dst = tempnode(strtemp, INT, 0, 0);
	src = p1tcopy(cftnod);
	p = block(STASG, dst, src, BTYPE(cftnsp->stype),
	    cftnsp->sdf, cftnsp->sss);
	ecomp(p);

retptr:
	/* Return buffer pointer in RegA */
	q = tempnode(strtemp, INT, 0, 0);
	p = block(REG, NULL, NULL, INT, 0, 0);
	p->n_rval = RegA;
	ecomp(buildtree(ASSIGN, p, q));
}

/*
 * code for the beginning of a function; a is an array of
 * indices in symtab for the arguments; n is the number
 */
void
bfcode(struct symtab **a, int n)
{
	P1ND *p, *q;
	struct symtab spp;
	int i;

	for (i = 0; i < n; i++) {
		if (a[i]->stype == CHAR)
			a[i]->stype = INT;
		if (a[i]->stype == UCHAR)
			a[i]->stype = UNSIGNED;
	}

	if (cftnsp->stype != STRTY+FTN && cftnsp->stype != UNIONTY+FTN)
		return;

	/* Save hidden struct-return pointer (at B+2) into INT temp */
	p = tempnode(0, INT, 0, 0);
	strtemp = regno(p);
	memset(&spp, 0, sizeof(spp));
	spp.soffset = ARGINIT;   /* B+2 in bits */
	spp.sclass = PARAM;
	spp.slevel = 2;
	spp.stype = INT;
	spp.sname = "__stret";
	q = nametree(&spp);
	ecomp(buildtree(ASSIGN, p, q));

	/* Shift all real params by 1 word (past hidden arg) */
	for (i = 0; i < n; i++)
		a[i]->soffset += SZPOINT(INT);
}


/* called just before final exit */
/* flag is 1 if errors, 0 if none */
void
ejobcode(int flag)
{
	/*
	 * Bug #131: the scaling constants used by the double->fixed
	 * expansion (Zx/ZX, see dtofix() in local2.c) are emitted once
	 * per file in .data.  Inline in the text stream they would need
	 * a literal fence inside the function, which miscompiles when a
	 * function holds more than one conversion (libc _dp_fnum).
	 */
	if (dtofix_lab != 0) {
		printf("	.data\n");
		printf(LABFMT ":\n", dtofix_lab);
		printf("	.word 0140021\n");	/* -65536.0 */
		printf("	.word 0100000\n");
		printf("	.word 0\n");
		printf(LABFMT ":\n", dtofix_lab2);
		printf("	.word 0140011\n");	/* -256.0 */
		printf("	.word 0100000\n");
		printf("	.word 0\n");
	}
}

void
bjobcode(void)
{
}

/* fix up type of field p */
void
fldty(struct symtab *p)
{
}

/*
 * XXX - fix genswitch.
 */
int
mygenswitch(int num, TWORD type, struct swents **p, int n)
{
	return 0;
}

#if 0
static int xoff;

static void
fnummer(P1ND *p)
{
	if (p->n_op != FUNARG)
		return;
	p->n_rval = xoff;
	xoff -= tsize(p->n_type, p->n_df, p->n_ap)/SZSHORT;
}

/*
 * Called with a function call with arguments as argument.
 * This is done early in buildtree() and only done once.
 */
P1ND *
funcode(P1ND *p)
{
	P1ND *r, *l;

	/* Fix function call arguments. On nord100, just add funarg */
	for (r = p->n_right; r->n_op == CM; r = r->n_left) {
		if (r->n_right->n_op != STARG) {
			r->n_right = block(FUNARG, r->n_right, NULL,
			    r->n_right->n_type, r->n_right->n_df,
			    r->n_right->n_ap);
		}
	}
	if (r->n_op != STARG) {
		l = p1alloc();
		*l = *r;
		r->n_op = FUNARG;
		r->n_left = l;
		r->n_type = l->n_type;
	}

	xoff = 0;
	p1listf(p->n_right, fnummer);
	return p;
}
#endif

#ifndef LANG_CXX
/*
 * Fill in struct defining how a function call should be handled.
 */
void
mycallspec(struct callspec *cs)
{
	int t, i;
	int parmoff;

	/* Deal with return params */
	t = cs->rv.type;
	if (t == STRTY || t == UNIONTY) {
		/*
		 * Struct/union return via hidden first argument.
		 * Caller side: set RV_STRET so fun_call() allocates
		 * a buffer and prepends its address as hidden arg0.
		 * Callee side: do NOT set RV_STRET because the
		 * framework creates temps of type INTPTR (=LONG on
		 * ND100) but struct return pointers are 16-bit word
		 * pointers.  bfcode/efcode handle the callee side.
		 */
		if ((cs->rv.flags & RV_CALLEE) == 0) {
			cs->rv.flags |= (RV_STRET | RV_RETADDR);
			cs->rv.reg[1] = RegA;
			cs->rv.rtp[0] = INT;
			cs->rv.rtp[1] = INT;
		}
	} else {
		cs->rv.flags |= RV_RETREG;
		cs->rv.reg[0] = RegA;
		cs->rv.rtp[0] = t;
		if (t <= UNSIGNED) {
			if (t < INT)
				cs->rv.rtp[0] = INT;
		} else if (t <= ULONG) {
			cs->rv.reg[0] = RegAD;
		} else if (t == FLOAT || t == DOUBLE || t == LDOUBLE) {
			cs->rv.reg[0] = RegADT;
		} else if (t == (PTR|CHAR) || t == (PTR|UCHAR) ||
		    t == (PTR|VOID)) {
			cs->rv.reg[0] = RegTX;
		} else if (ISPTR(t)) {
			/* word pointer - default RegA is correct */
			/* Use INT for rtp so fun_leave() won't create
			 * PTR+STRTY nodes without struct descriptors */
			cs->rv.rtp[0] = INT;
		} else if (t != VOID)
			cerror("mycallspec: %x", t);
	}

	/* arguments */
	parmoff = ARGINIT;
	if (t == STRTY || t == UNIONTY)
		parmoff += SZPOINT(INT);  /* skip hidden arg (1 word) */
	for (i = 0; i < cs->nargs; i++) {
		struct rdef *rd = &cs->av[i];
		int asz;

		rd->flags |= AV_STK;
		rd->reg[0] = parmoff;
		if ((cs->rv.flags & RV_CALLEE) == 0)
			rd->reg[0] -= ARGINIT; /* remove offset for caller */
		asz = (int)tsize(rd->type, rd->df, rd->ss);
		/*
		 * C default argument promotion: char/uchar/short
		 * are promoted to int.  On ND-100, SZCHAR=8 but
		 * all stack slots are word-sized (SZINT=16).
		 * Without this, a char arg gets 0-word width
		 * (8/16 truncates to 0), causing subsequent args
		 * to overlap.  Bug #031.
		 */
		if (asz < SZINT)
			asz = SZINT;
		parmoff += asz;
		rd->rtp[0] = rd->type;
	}
	cs->stkadj = (parmoff-ARGINIT)/SZINT;
}
#endif

/*
 * Return return as given by a.
 */
P1ND *
builtin_return_address(const struct bitable *bt, P1ND *a)
{
	cerror((char *)__func__);
	return 0;
}

/*
 * Return frame as given by a.
 */
P1ND *
builtin_frame_address(const struct bitable *bt, P1ND *a)
{
	cerror((char *)__func__);
	return 0;
}

/*
 * Return "canonical frame address".
 */
P1ND *
builtin_cfa(const struct bitable *bt, P1ND *a)
{
	cerror((char *)__func__);
	return 0;
}

#ifdef LANG_CXX
NODE *
funcode(NODE *p)
{
	return p;
}
#endif

