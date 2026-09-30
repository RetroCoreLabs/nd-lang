/*	$Id: local.c,v 1.23 2023/08/12 13:20:22 ragge Exp $	*/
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
# include "unicode.h"

#ifdef LANG_CXX
#define P1ND NODE
#define	p1alloc talloc
#define	p1nfree nfree
#define	p1fwalk fwalk
#define	p1tcopy ccopy
#else
#define	n_type ptype
#define	n_qual pqual
#undef	n_ap
#define	n_ap pss
#undef	n_df
#define	n_df pdf
#define	sap sss
#endif

static TWORD cleanary(TWORD);
static int has_divmod(P1ND *);
static void extract_divmod(P1ND **);
static void spill_to_temp(P1ND **, TWORD);
static int needs_classb(TWORD);
static P1ND *classb_reduce(P1ND *, int);
static int has_side_effects(P1ND *);
static int is_whole_named_struct(P1ND *, struct ssdesc *);
static int charaddr_needs_bytecopy(P1ND *);
static void extract_to_temp_at(P1ND **, int);
#define extract_to_temp(p) extract_to_temp_at((p), __LINE__)
static int is_nontrivial(P1ND *);

/*
 * Bug #114: flag set during eve() for while/for loop conditions.
 * When set, classb_reduce Level 3 skips extraction of compound
 * assignment charptr patterns to avoid hoisting cptr_add before
 * the loop's contlab.
 */
int in_loop_cond;
static int has_complex_index(P1ND *);
static int subtree_has_mul(P1ND *);
static int subtree_has_temp(P1ND *);
static int has_shift_op(P1ND *);
static int has_funccall(P1ND *);

/*	this file contains code which is dependent on the target machine */

P1ND *
clocal(P1ND *p)
{
	struct symtab *q;
	P1ND *r, *l;
	TWORD t;
	int o;

#ifdef PCC_DEBUG
	if (xdebug) {
		printf("clocal\n");
		p1fwalk(p, eprint, 0);
	}
#endif
	switch( o = p->n_op ){
	case NAME:
		/* handle variables */
		if ((q = p->n_sp) == NULL)
			return p; /* Nothing to care about */
		switch (q->sclass) {
		case PARAM:
		case AUTO:
#ifdef WORD_ADDRESSED
			/*
			 * Large AUTO locals (arrays/structs) stay on
			 * the stack.  Far-zone access uses indirect
			 * B-relative (re-entrant).  No static promotion.
			 */
			if (p->n_type == CHAR || p->n_type == UCHAR ||
			    p->n_type == BOOL) {
				/*
				 * Word-addressed: char locals occupy a
				 * full word.  Use word load/store (lda/sta)
				 * instead of broken LBYT/SBYT byte pointer.
				 */
				OFFSZ woff = q->soffset / SZINT;
				t = p->n_type;
				p1nfree(p);
				r = block(REG, NULL, NULL, PTR+INT, 0, 0);
				slval(r, 0);
				r->n_rval = FPREG;
				l = bcon(woff);
				r = block(PLUS, r, l, PTR+INT, 0, 0);
				p = block(UMUL, r, NULL, t, 0, 0);
				break;
			}
			if (ISARY(p->n_type) &&
			    (DECREF(p->n_type) == CHAR ||
			    DECREF(p->n_type) == UCHAR)) {
				/*
				 * Char arrays: bypass stref to create
				 * byte pointer base directly.  Elements
				 * pack 2 per 16-bit word via LBYT/SBYT.
				 * Base = byte 0 (MSB) of first word,
				 * so boff = 2 * woff (not +1 like single
				 * char locals which live in LSB).
				 * PCONV wrapping prevents the PLUS
				 * handler from re-transforming.
				 *
				 * Bug #105: if the array's word offset
				 * would push the frame past the 127-word
				 * `,b N' displacement range AND into the
				 * outgoing-args zone, the existing OREG
				 * spill mechanism cannot rescue us
				 * because char* arithmetic uses cptr_add
				 * helpers that bypass the spill remap.
				 * Promote the array to a hidden static
				 * .comm so accesses become absolute
				 * NAME-based instead of B-relative.
				 * Threshold of 100 words leaves room for
				 * args; conservative but cheap.
				 */
				OFFSZ woff = q->soffset / SZINT;
				OFFSZ boff;
				t = INCREF(BTYPE(p->n_type));
				/* Large char arrays stay on stack (re-entrant) */
				boff = 2 * woff;
				p1nfree(p);
				r = block(REG, NULL, NULL, INT, 0, 0);
				slval(r, 0);
				r->n_rval = FPREG;
				r = block(PCONV, r, NULL, t, 0, 0);
				if (boff == 0) {
					p = r;
				} else if (boff > 0) {
					l = bcon(boff);
					p = block(PLUS, r, l, t,
					    0, 0);
				} else {
					l = bcon(-boff);
					p = block(MINUS, r, l, t,
					    0, 0);
				}
				break;
			}
#endif
			/* fake up a structure reference */
			r = block(REG, NULL, NULL, PTR+STRTY, 0, 0);
			slval(r, 0);
			r->n_rval = FPREG;
			p = stref(block(STREF, r, p, 0, 0, 0));
			break;
		default:
			break;
		}
		break;

	case ASSIGN:
		/*
		 * Bug #106: ASSIGN to a UMUL char* lvalue where the
		 * UMUL inner is a TEMP (typically from `*(char **)
		 * <int_array>' patterns where array decay extracted
		 * the address into a TEMP).  ZK's special branch for
		 * OREG base in A/T computes the destination but
		 * doesn't preserve it across source eval.  Force the
		 * source into a TEMP so its memory representation is
		 * stable; the destination address can then be
		 * loaded right before the store without conflict.
		 */
		if (p->n_left->n_op == UMUL && p->n_left->n_left &&
		    needs_classb(p->n_left->n_type) &&
		    p->n_left->n_left->n_op == TEMP &&
		    p->n_right->n_op != TEMP &&
		    p->n_right->n_op != REG &&
		    p->n_right->n_op != NAME &&
		    p->n_right->n_op != ICON) {
			extract_to_temp(&p->n_right);
		}
		/*
		 * Bug #112: ASSIGN char/uchar via charptr UMUL
		 * where RHS has a function call.  The call sets
		 * DORIGHT, which pre-computes the charptr to an
		 * OREG, but gencode cannot handle UMUL(OREG
		 * charptr) on the ASSIGN LHS.
		 * Extract RHS to TEMP to avoid DORIGHT.
		 */
		l = p->n_left;
		if (l->n_op == UMUL &&
		    (l->n_type == CHAR || l->n_type == UCHAR) &&
		    l->n_left &&
		    needs_classb(l->n_left->n_type) &&
		    has_funccall(p->n_right)) {
			extract_to_temp(&p->n_right);
		}
		/*
		 * Bug #128: post-inc/dec or compound assign of a
		 * char*[] element -- ASSIGN(UMUL(computed charptr
		 * address), charptr arithmetic).  The RHS char*
		 * PLUS/MINUS lowers in pass2 to a cptr_add/cptr_sub
		 * HELPER CALL that clobbers A/D.  Combined with the
		 * computed element address on the LHS, gencode drops
		 * the store-back entirely (the cptr result lands in a
		 * dead scratch slot and the element is never updated;
		 * a following read then sees the stale value).  This
		 * is the char*-valued sibling of Bug #112, but the
		 * helper call does not exist yet at pass1 (the RHS is
		 * still a MINUS/PLUS), so has_funccall() cannot see it.
		 * Extract the RHS to a TEMP so the pointer arithmetic
		 * runs first into a stable temp; the element address is
		 * then computed and the value stored cleanly.
		 */
		l = p->n_left;
		if (l->n_op == UMUL &&
		    (l->n_type == INCREF(CHAR) || l->n_type == INCREF(UCHAR)) &&
		    l->n_left && l->n_left->n_op == PLUS &&
		    (is_nontrivial(l->n_left->n_left) ||
		    is_nontrivial(l->n_left->n_right)) &&
		    (p->n_right->n_op == PLUS || p->n_right->n_op == MINUS) &&
		    (p->n_right->n_type == INCREF(CHAR) ||
		    p->n_right->n_type == INCREF(UCHAR))) {
			extract_to_temp(&p->n_right);
		}
		/*
		 * Bug #117: *++p = c and *--p = c on char pointers.
		 * Pre-inc/dec rewrites PLUSEQ to COMOP(0,
		 * ASSIGN(p, PLUS(p,1))), then UMUL wraps it:
		 * UMUL(COMOP(0, ASSIGN(p, PLUS(p,1)))).
		 * Code generator evaluates the outer sbyt before
		 * the inner cptr_add, storing c at the old
		 * position.
		 * Fix: extract the COMOP subtree to a TEMP so
		 * the pointer update runs first.  Only match
		 * when COMOP's right child is ASSIGN (pre-inc);
		 * post-inc has TEMP as right child (safe).
		 */
		l = p->n_left;
		if (l->n_op == UMUL &&
		    (l->n_type == CHAR || l->n_type == UCHAR) &&
		    l->n_left &&
		    needs_classb(l->n_left->n_type) &&
		    l->n_left->n_op == COMOP &&
		    l->n_left->n_right &&
		    l->n_left->n_right->n_op == ASSIGN) {
			extract_to_temp(&l->n_left);
		}
		/*
		 * Store through word pointer with RHS containing
		 * a shift: *ptr = expr_with_shift.
		 * Shift templates use NEVER(RegX) which poisons
		 * RegX for all live temps.  The ASSIGN template
		 * forces the pointer into X via NOLEFT(A/D/T).
		 * When both are live simultaneously, X is both
		 * required and forbidden, making the graph
		 * uncolorable.  The spill code then incorrectly
		 * reads *ptr instead of storing through it.
		 * Fix: extract the RHS to a TEMP so the shift
		 * runs in a separate statement where its
		 * NEVER(RegX) cannot interfere with the pointer.
		 */
		if (p->n_left->n_op == UMUL &&
		    !needs_classb(p->n_left->n_type) &&
		    has_shift_op(p->n_right)) {
			extract_to_temp(&p->n_right);
		}
		/*
		 * Split chain assignment to char pointer targets.
		 * Chain: outer = inner = val creates
		 *   ASSIGN(outer, ASSIGN(inner, val)).
		 * Char pointers use CLASSB (TX) for the value, but
		 * storing to struct members via indexed addressing
		 * also needs X as the base register.  This clobbers
		 * the low word of the char pointer value.
		 * Fix: emit the inner ASSIGN as a separate statement,
		 * then assign a copy of the value to the outer target.
		 */
		/*
		 * ASSIGN to absolute-address char member
		 * (like u.u_error in the BSD u-area at 0xE400).
		 * LHS is UMUL(PLUS(PCONV(ICON_absaddr), ICON_off)).
		 * The PCONV(ICON) is the absolute base address.
		 * Extract the whole PLUS to TEMP so pass2 forms
		 * a proper OREG from it.
		 * Only trigger for absolute addresses (ICON with
		 * no symbol name), not regular struct members.
		 */
		l = p->n_left;
		if (l->n_op == UMUL &&
		    l->n_left->n_op == PLUS &&
		    l->n_left->n_left->n_op == PCONV &&
		    l->n_left->n_left->n_left->n_op == ICON &&
		    l->n_left->n_left->n_left->n_sp == NULL &&
		    l->n_left->n_right->n_op == ICON) {
			extract_to_temp(&l->n_left);
		}
		/*
		 * LHS array index with DIV/MOD: extract the index
		 * expression containing DIV/MOD to a TEMP.
		 * RDIV clobbers A+D, destroying the RHS value
		 * that was already loaded into A.
		 * Pattern: ASSIGN(UMUL(PLUS(base, index)), rhs)
		 * where index subtree contains DIV or MOD.
		 */
		if (l->n_op == UMUL &&
		    l->n_left->n_op == PLUS &&
		    !needs_classb(l->n_type)) {
			P1ND *addr = l->n_left;
			if (addr->n_right->n_type <= BTMASK &&
			    has_divmod(addr->n_right)) {
				extract_to_temp(&addr->n_right);
			} else if (addr->n_left->n_type <= BTMASK &&
			    has_divmod(addr->n_left)) {
				extract_to_temp(&addr->n_left);
			}
		}
		if (p->n_right->n_op == ASSIGN) {
			P1ND *inner, *tmp1, *tmp2;

			t = p->n_right->n_type;
			if (ISPTR(t) &&
			    (BTYPE(DECREF(t)) == CHAR ||
			    BTYPE(DECREF(t)) == UCHAR ||
			    BTYPE(DECREF(t)) == VOID ||
			    BTYPE(DECREF(t)) == BOOL)) {
				/*
				 * Save val to TEMP, assign TEMP
				 * to both inner and outer targets.
				 * Avoids re-evaluating CALL nodes.
				 */
				inner = p->n_right;
				tmp1 = tempnode(0, t,
				    inner->n_df, inner->n_ap);
				tmp2 = tempnode(regno(tmp1), t,
				    inner->n_df, inner->n_ap);
				ecomp(buildtree(ASSIGN,
				    p1tcopy(tmp1), inner->n_right));
				inner->n_right = tmp2;
				ecomp(inner);
				p->n_right = p1tcopy(tmp1);
				p1nfree(tmp1);
			}
		}
		break;

	case STASG:
		/*
		 * Bug #127: copy of a char-aligned aggregate.  With char
		 * packing (2 chars/word) a struct whose members are all char
		 * is char-aligned and can begin at an odd char offset.  The
		 * default word-by-word struct copy uses a word pointer, which
		 * cannot encode a mid-word base, so it writes to the wrong
		 * place (or nowhere) -- e.g. 2.11BSD ttychars()'s
		 * tp->t_chars = ttydefaults; left every control char 0.
		 * Decompose into per-byte char copies, which use the
		 * (word base, byte index) addressing fixed in #126.
		 *
		 * p->n_left  = destination struct lvalue.
		 * p->n_right = address of the source struct (ADDROF, built by
		 *              trees.c before the STASG).
		 */
		if (p->pss != NULL && talign(STRTY, p->pss) == SZCHAR) {
			struct tdef ctd[1];
			P1ND *da;
			OFFSZ bsize;
			P1ND *sat;

			ctd->type = INCREF(UCHAR);
			ctd->qual = 0;
			ctd->df = NULL;
			ctd->ss = NULL;

			/*
			 * Build the destination as a char pointer (from a copy
			 * so the STASG stays intact if we bail out).  The word
			 * copy is correct only when the destination starts at a
			 * zero byte offset (top-level objects and struct-return
			 * buffers); decompose only when the offset is non-zero
			 * -- the actual odd/mid-word case the word copy breaks.
			 */
			da = makety(buildtree(ADDROF,
			    p1tcopy(p->n_left), NULL), ctd);
			/*
			 * A destination in the frame arrives as
			 * MINUS(PCONV(B), boff) (see the PCONV handler); B is
			 * word aligned, so the word copy is right exactly when
			 * boff is even.
			 */
			bsize = tsize(STRTY, p->n_df, p->pss) / SZCHAR;
			/*
			 * An odd byte size also needs the byte loop: the word
			 * copy moves whole words (rounded up), which for a
			 * nested struct at offset 0 overwrites the byte of the
			 * next member (test 863).  Exception: a destination
			 * that is a whole named object (NAME whose symbol has
			 * this struct type, e.g. g3 = x, or the struct-return
			 * temp cftnod, whose address cannot be made a char
			 * pointer here): its last word's low byte is padding,
			 * so the rounded-up word copy is right.  An offset-0
			 * member (gh.x) is a NAME whose symbol is the outer
			 * struct, and takes the byte loop.
			 */
			/*
			 * The source must start on a word boundary for the
			 * word copy too: gI = L.ch with L.ch at an odd byte
			 * (test 862).  Same test on a char-pointer copy of &src.
			 */
			sat = makety(p1tcopy(p->n_right), ctd);
			if (((bsize & 1) && !is_whole_named_struct(p->n_left,
			    p->pss)) ||
			    charaddr_needs_bytecopy(da) ||
			    charaddr_needs_bytecopy(sat)) {
				p1tfree(sat);
				P1ND *dl, *sr, *sa, *dt, *st, *ct, *rn;
				int ltop, lend, save_ilc;

				dl = p->n_left;
				sr = p->n_right;
				p->n_left = p->n_right = NULL;
				p1nfree(p);

				/* &src as char pointer */
				sa = makety(sr, ctd);

				/*
				 * Emit a compact byte-copy loop rather than a
				 * fully unrolled per-byte copy (which bloats the
				 * code at every call site):
				 *   dt = &dst; st = &src; ct = n;
				 *   while (ct > 0) { *dt = *st; dt++; st++; ct--; }
				 * Built as one COMOP tree with explicit
				 * labels/branches (cf. builtins.c); no function
				 * call, so it is self-contained and mode-agnostic.
				 */
				dt = tempnode(0, INCREF(UCHAR), 0, 0);
				st = tempnode(0, INCREF(UCHAR), 0, 0);
				ct = tempnode(0, INT, 0, 0);
				ltop = getlab();
				lend = getlab();

				/*
				 * Suppress CLASSB hoisting of the in-loop char
				 * dereferences (they must run every iteration).
				 */
				save_ilc = in_loop_cond;
				in_loop_cond = 1;

				rn = buildtree(ASSIGN, dt, da);
				rn = buildtree(COMOP, rn,
				    buildtree(ASSIGN, st, sa));
				rn = buildtree(COMOP, rn,
				    buildtree(ASSIGN, ct, bcon((int)bsize)));
				rn = buildtree(COMOP, rn, nlabel(ltop));
				rn = buildtree(COMOP, rn,
				    buildtree(CBRANCH,
				    buildtree(LE, p1tcopy(ct), bcon(0)),
				    bcon(lend)));
				rn = buildtree(COMOP, rn,
				    buildtree(ASSIGN,
				    buildtree(UMUL, p1tcopy(dt), NULL),
				    buildtree(UMUL, p1tcopy(st), NULL)));
				rn = buildtree(COMOP, rn,
				    buildtree(ASSIGN, p1tcopy(dt),
				    buildtree(PLUS, p1tcopy(dt), bcon(1))));
				rn = buildtree(COMOP, rn,
				    buildtree(ASSIGN, p1tcopy(st),
				    buildtree(PLUS, p1tcopy(st), bcon(1))));
				rn = buildtree(COMOP, rn,
				    buildtree(ASSIGN, p1tcopy(ct),
				    buildtree(MINUS, p1tcopy(ct), bcon(1))));
				rn = buildtree(COMOP, rn,
				    block(GOTO, bcon(ltop), NULL, INT, 0, 0));
				rn = buildtree(COMOP, rn, nlabel(lend));
				in_loop_cond = save_ilc;
				ecomp(rn);
				/*
				 * Struct-assignment value (rarely used): the
				 * destination address.  trees.c wraps it in
				 * UMUL, discarded for-effect.
				 */
				return buildtree(ADDROF, dl, NULL);
			}
			p1tfree(sat);
			p1tfree(da);
		}
		/*
		 * *to = *from struct copy via pointer dereference.
		 * trees.c builds the LHS as UMUL(addr_of_dest_ptr)
		 * because the LHS is the struct lvalue.  Pass2's
		 * shumul folds the inner UMUL into an OREG that
		 * unfortunately uses the pointer storage's stack
		 * offset as the OREG offset, which the existing ZV
		 * stack-to-stack template then treats as the struct
		 * location.  The result is silent miscompilation:
		 * the destination is dropped, the source is read
		 * from the pointer slot, and the data lands in the
		 * prologue/locals area.  (Bug #101.)
		 *
		 * Fix: strip the LHS UMUL (so the LHS is just the
		 * pointer-storage OREG) and force both sides through
		 * TEMPs so they become (TEMP, 0) OREGs that don't
		 * collide with stack-local offsets.  The ZW template
		 * (extended to accept TPOINT below in table.c) then
		 * matches and emits a proper two-phase pointer-deref
		 * struct copy.
		 */
		/*
		 * Only strip+extract when BOTH sides are pointer
		 * dereferences (the *p = *q case from Bug #101).
		 * If the RHS is a NAME (e.g. *p = global_struct)
		 * the original ZP/ZN path handles it correctly via
		 * a different template; stripping here would route
		 * through ZW which can't handle a NAME source.
		 */
		if (p->n_left->n_op == UMUL && p->n_left->n_left &&
		    p->n_left->n_left->n_op == UMUL &&
		    p->n_right && p->n_right->n_op == UMUL) {
			P1ND *kept;

			/* Strip the outer UMUL: keep the address. */
			kept = p->n_left->n_left;
			p->n_left->n_left = NULL;
			p1nfree(p->n_left);
			p->n_left = kept;
			extract_to_temp(&p->n_left);
			if (p->n_right && p->n_right->n_op != TEMP &&
			    p->n_right->n_op != REG)
				extract_to_temp(&p->n_right);
		}
		/*
		 * Chain struct assignment: z = y = x becomes
		 *   STASG(z, STASG(y, &x)).
		 * Pass2 has no template for STASG-of-STASG.  Split
		 * by emitting the inner STASG as its own statement,
		 * then make the outer STASG copy from the inner's
		 * destination.  (Bug #100.)
		 */
		if (p->n_right->n_op == STASG) {
			P1ND *inner = p->n_right;
			P1ND *inner_dest;

			/* Take a fresh copy of inner's destination LHS to
			 * use as the outer's new source.  buildtree(ADDROF)
			 * gives us the address (the form STASG expects on
			 * its right). */
			inner_dest = p1tcopy(inner->n_left);
			ecomp(inner);
			p->n_right = buildtree(ADDROF, inner_dest, NULL);
		}
		break;

	case PMCONV:
	case PVCONV:
		if( p->n_right->n_op != ICON ) cerror( "bad conversion", 0);
		/*
		 * Charptr subtraction: PVCONV(MINUS(cp1,cp2),1)
		 * Extract charptrs to INT-typed TEMPs so pass2
		 * treats them as word OREGs (no BREG allocation).
		 * Zd zzzcode reads T and X from the OREG offsets.
		 */
		if (o == PVCONV && getlval(p->n_right) == 1 &&
		    p->n_left->n_op == MINUS) {
			P1ND *mn = p->n_left;
			P1ND *ml = mn->n_left;
			P1ND *mr = mn->n_right;
			TWORD tl, tr;
			P1ND *cp_l, *cp_r;

			tl = (ml->n_op == PCONV) ?
			    ml->n_left->n_type : ml->n_type;
			tr = (mr->n_op == PCONV) ?
			    mr->n_left->n_type : mr->n_type;

			if (ISPTR(tl) && (BTYPE(tl)==CHAR ||
			    BTYPE(tl)==UCHAR) && ISPTR(tr) &&
			    (BTYPE(tr)==CHAR || BTYPE(tr)==UCHAR)) {
				P1ND *lt, *lt2, *rt, *rt2;

				cp_l = (ml->n_op == PCONV) ?
				    ml->n_left : ml;
				cp_r = (mr->n_op == PCONV) ?
				    mr->n_left : mr;

				/* Save charptrs to LONG-typed TEMPs
				 * (2 words on stack, no BREG needed).
				 * Explicit SCONV: an implicit one from
				 * buildtree(ASSIGN) warns "illegal
				 * combination of pointer and integer". */
				lt = tempnode(0, LONG, 0, 0);
				lt2 = tempnode(regno(lt), LONG, 0, 0);
				ecomp(buildtree(ASSIGN, p1tcopy(lt),
				    clocal(block(SCONV, cp_l, NULL,
				    LONG, 0, 0))));

				rt = tempnode(0, LONG, 0, 0);
				rt2 = tempnode(regno(rt), LONG, 0, 0);
				ecomp(buildtree(ASSIGN, p1tcopy(rt),
				    clocal(block(SCONV, cp_r, NULL,
				    LONG, 0, 0))));

				/* Strip PCONV wrappers */
				if (ml->n_op == PCONV)
					p1nfree(ml);
				if (mr->n_op == PCONV)
					p1nfree(mr);

				/* Build MINUS(INT TEMP, INT TEMP)
				 * with result INT. Zd template
				 * reads T at offset, X at offset+1 */
				lt2->n_type = LONG;
				rt2->n_type = LONG;
				mn->n_left = lt2;
				mn->n_right = rt2;
				mn->n_type = INT;

				p1nfree(p->n_right);
				p1nfree(p);
				p1nfree(lt);
				p1nfree(rt);
				p = mn;
				break;
			}
		}
		r = (buildtree(o==PMCONV?MUL:DIV, p->n_left, p->n_right));
		p1nfree(p);
		p = r;
		break;

	case PCONV:
		t = cleanary(p->n_type);
		if (t == INCREF(CHAR) || t == INCREF(UCHAR) ||
		    t == INCREF(BOOL) || t == INCREF(VOID)) {
			/*
			 * PCONV(ICON 0) to char pointer: null char pointer
			 * is (0, 0).  Fold to bare ICON 0 so comparisons
			 * match SZERO and avoid needing a second BREG pair.
			 */
			l = p->n_left;
			if (l->n_op == ICON && getlval(l) == 0 &&
			    l->n_sp == NULL)
				goto delp;
			/*
			 * PCONV(long_expr) to char pointer:
			 * no table entry for long -> charptr.
			 * Insert SCONV to truncate to INT first,
			 * then the existing PCONV INT -> charptr
			 * template handles the rest.
			 */
			if (l->n_type == LONG || l->n_type == ULONG) {
				p->n_left = block(SCONV, l, NULL,
				    INT, 0, 0);
			}
			/*
			 * Bug #126: PCONV(ICON char_aligned_struct_sym + boff)
			 * -> char ptr.  offcon() stored boff as a BYTE offset
			 * (a char-aligned aggregate can start at an odd char
			 * offset).  If left as the symbol's lval it would be
			 * read as a WORD offset, flooring away the odd char.
			 * Move the byte offset out into a separate addend so the
			 * char access forms a (word base, byte index) pointer,
			 * exactly like a direct char member.
			 */
			if (l->n_op == ICON && l->n_sp != NULL &&
			    ISPTR(l->n_type) &&
			    (BTYPE(l->n_type) == STRTY ||
			     BTYPE(l->n_type) == UNIONTY) &&
			    talign(DECREF(l->n_type), l->pss) == SZCHAR &&
			    getlval(l) != 0) {
				CONSZ boff = getlval(l);
				slval(l, 0);
				r = block(ICON, NULL, NULL, INT, 0, 0);
				slval(r, boff);
				p = block(PLUS, p, r, p->n_type,
				    p->n_df, p->n_ap);
				break;
			}
			/*
			 * Bug #126: PCONV(PLUS(char_aligned_struct_ptr, boff))
			 * -> char ptr (the p->member access through a pointer).
			 * boff is the BYTE offset from offcon().  Distribute the
			 * PCONV so the base becomes a char pointer and boff is
			 * added as a byte index (via cptr_add), not a word add:
			 *   PCONV(PLUS(base, boff)) => PLUS(PCONV(base), boff)
			 * A local (auto) char-aligned struct is MINUS(REG B,
			 * boff): B is a word address and boff is bytes, so it
			 * must go the same way (cptr_sub), or the struct lands
			 * at B - boff WORDS, twice as far down as allocated,
			 * on top of the spill slots (test 861).
			 */
			if ((l->n_op == PLUS || l->n_op == MINUS) &&
			    l->n_right->n_op == ICON &&
			    l->n_right->n_sp == NULL &&
			    ISPTR(l->n_type) &&
			    (BTYPE(l->n_type) == STRTY ||
			     BTYPE(l->n_type) == UNIONTY) &&
			    talign(DECREF(l->n_type), l->pss) == SZCHAR) {
				P1ND *base = l->n_left;
				P1ND *boff = l->n_right;
				TWORD ct = p->n_type;
				union dimfun *cdf = p->n_df;
				struct attr *cap = p->n_ap;
				int bo = l->n_op;
				p1nfree(l);     /* free the PLUS/MINUS shell */
				p1nfree(p);     /* free the PCONV shell */
				base = block(PCONV, base, NULL, ct, cdf, cap);
				base = clocal(base);
				p = block(bo, base, boff, base->n_type,
				    base->n_df, base->n_ap);
				p = clocal(p);
			}
			break;
		}
		l = p->n_left;
		t = cleanary(l->n_type);
		if (t == INCREF(CHAR) || t == INCREF(UCHAR) ||
		    t == INCREF(BOOL) || t == INCREF(VOID)) {
			/*
			 * Source is charptr (2 words).  If target
			 * is a non-charptr pointer (1 word), the
			 * byte offset is lost.  Warn.
			 */
			TWORD dt = cleanary(p->n_type);
			if (ISPTR(dt) && dt != INCREF(CHAR) &&
			    dt != INCREF(UCHAR) && dt != INCREF(VOID) &&
			    !(p->n_qual & 0x80)) {
				warner(Wcharptr_cast);
				p->n_qual |= 0x80; /* once */
			}
			break;
		}
		if (p->n_type <= UCHAR || l->n_type <= UCHAR)
			break; /* must do runtime ptr conv */
		/* if conversion to another pointer type, just remove */
		if (p->n_type > BTMASK && l->n_type > BTMASK)
			goto delp;
		if (l->n_op == ICON && l->n_sp == NULL)
			goto delp;
		break;

	delp:	l->n_type = p->n_type;
		l->n_qual = p->n_qual;
		l->n_df = p->n_df;
		l->n_ap = p->n_ap;
		p = p1nfree(p);
		break;

	case EQ:
	case NE:
	case LT:
	case LE:
	case GT:
	case GE:
	case ULT:
	case ULE:
	case UGT:
	case UGE:
	case AND:
	case OR:
	case ER:
	case LS:
	case RS:
	case DIV:
	case MUL:
		/*
		 * (int)cp OP <anything> -- SCONV(charptr) result
		 * lives in register A and gets clobbered if the
		 * other operand also computes via A.  Extract any
		 * SCONV(charptr) operand to a TEMP int so the
		 * parent sees an OREG int (Bug #098).
		 */
		{
			P1ND *lc = p->n_left;
			P1ND *rc = p->n_right;
			if (lc && lc->n_op == SCONV &&
			    (lc->n_type == INT ||
			     lc->n_type == UNSIGNED) &&
			    lc->n_left &&
			    ISPTR(lc->n_left->n_type) &&
			    (BTYPE(lc->n_left->n_type) == CHAR ||
			     BTYPE(lc->n_left->n_type) == UCHAR)) {
				extract_to_temp(&p->n_left);
			}
			if (rc && rc->n_op == SCONV &&
			    (rc->n_type == INT ||
			     rc->n_type == UNSIGNED) &&
			    rc->n_left &&
			    ISPTR(rc->n_left->n_type) &&
			    (BTYPE(rc->n_left->n_type) == CHAR ||
			     BTYPE(rc->n_left->n_type) == UCHAR)) {
				extract_to_temp(&p->n_right);
			}
			/*
			 * SCONV(double->long) lives in AD which overlaps
			 * the TAD triple a sibling double operand needs.
			 * Extract such SCONV to a TEMP long so the
			 * comparison sees an OREG long instead.
			 * (XFAIL 434 / 435 -- long vs double COLORMAP.)
			 */
			if (lc && lc->n_op == SCONV &&
			    (lc->n_type == LONG || lc->n_type == ULONG) &&
			    lc->n_left &&
			    (lc->n_left->n_type == FLOAT ||
			     lc->n_left->n_type == DOUBLE ||
			     lc->n_left->n_type == LDOUBLE)) {
				extract_to_temp(&p->n_left);
			}
			if (rc && rc->n_op == SCONV &&
			    (rc->n_type == LONG || rc->n_type == ULONG) &&
			    rc->n_left &&
			    (rc->n_left->n_type == FLOAT ||
			     rc->n_left->n_type == DOUBLE ||
			     rc->n_left->n_type == LDOUBLE)) {
				extract_to_temp(&p->n_right);
			}
			/*
			 * Bug #116: compound charptr-diff comparison.
			 * (lo = cp1-cp2) <= (hi = cp3-cp4)
			 * Both ASSIGN RHS produce results in A via the
			 * Zr charptr-diff template (NRES(RegA)).  The
			 * second clobbers the first.  Extract the left
			 * ASSIGN to a TEMP so its value is on the stack
			 * before the right side is computed.
			 */
			/*
			 * Bug #116: compound charptr-diff comparison.
			 * (lo = cp1-cp2) <= (hi = cp3-cp4)
			 * Both ASSIGN RHS produce results in A via the
			 * Zr charptr-diff template (NRES(RegA)).  The
			 * second clobbers the first.  Extract the left
			 * ASSIGN to a TEMP so its value is on the stack
			 * before the right side is computed.
			 * The RHS may be wrapped in SCONV (e.g. int->uint).
			 */
			lc = p->n_left;
			rc = p->n_right;
			if (lc && lc->n_op == ASSIGN &&
			    rc && rc->n_op == ASSIGN) {
				P1ND *lr, *rr;
				lr = lc->n_right;
				rr = rc->n_right;
				/* look through SCONV */
				if (lr && lr->n_op == SCONV)
					lr = lr->n_left;
				if (rr && rr->n_op == SCONV)
					rr = rr->n_left;
				if (lr && lr->n_op == MINUS &&
				    lr->n_left &&
				    (lr->n_left->n_type == LONG ||
				     lr->n_left->n_type == ULONG) &&
				    rr && rr->n_op == MINUS &&
				    rr->n_left &&
				    (rr->n_left->n_type == LONG ||
				     rr->n_left->n_type == ULONG)) {
					extract_to_temp(&p->n_left);
				}
			}
		}
		break;

#ifdef WORD_ADDRESSED
	case PLUS:
	case MINUS:
		/*
		 * Handle &char_local: ADDROF simplification produces
		 * PLUS/MINUS(REG(B), ICON(word_offset)) typed PTR+CHAR.
		 * Convert to byte-pointer arithmetic through PCONV so
		 * the result is a valid TX byte pointer.
		 *
		 * Char stored as full word; value in low byte (byte 1
		 * on big-endian).  Byte offset = 2*word_offset + 1.
		 */
		t = p->n_type;
		if ((t == INCREF(CHAR) || t == INCREF(UCHAR) ||
		    t == INCREF(BOOL) || t == INCREF(VOID))) {
			CONSZ woff, boff;

			l = p->n_left;
			r = p->n_right;
			if (l->n_op == REG && l->n_rval == FPREG &&
			    r->n_op == ICON && r->n_sp == NULL) {
				woff = getlval(r);
				if (o == MINUS)
					woff = -woff;
				boff = 2 * woff + 1;
				l = block(PCONV, l, NULL, t,
				    p->n_df, p->n_ap);
				p->n_left = l;
				if (boff >= 0) {
					p->n_op = PLUS;
					slval(r, boff);
				} else {
					p->n_op = MINUS;
					slval(r, -boff);
				}
				break;
			}
		}
		/*
		 * (int)cp +/- <anything> -- extract SCONV(charptr)
		 * operands (Bug #098, see EQ/NE comment).
		 */
		{
			P1ND *lc = p->n_left;
			P1ND *rc = p->n_right;
			if (lc && lc->n_op == SCONV &&
			    (lc->n_type == INT ||
			     lc->n_type == UNSIGNED) &&
			    lc->n_left &&
			    ISPTR(lc->n_left->n_type) &&
			    (BTYPE(lc->n_left->n_type) == CHAR ||
			     BTYPE(lc->n_left->n_type) == UCHAR)) {
				extract_to_temp(&p->n_left);
			}
			if (rc && rc->n_op == SCONV &&
			    (rc->n_type == INT ||
			     rc->n_type == UNSIGNED) &&
			    rc->n_left &&
			    ISPTR(rc->n_left->n_type) &&
			    (BTYPE(rc->n_left->n_type) == CHAR ||
			     BTYPE(rc->n_left->n_type) == UCHAR)) {
				extract_to_temp(&p->n_right);
			}
			/*
			 * char* +/- <int_expr containing (int)cp>
			 * Pattern: cp - ((int)cp & N) where the SCONV
			 * is nested inside an int sub-expression.  The
			 * LHS char* holds CLASSB (TX) and the nested
			 * SCONV needs CLASSB briefly to load its source
			 * char* -- two CLASSB live ranges, only one
			 * physical pair available.  Extract the int
			 * sub-expression to a TEMP so the SCONV runs
			 * before the LHS char* is loaded.
			 */
			/*
			 * char* +/- <int_expr containing (int)cp>
			 * The (int)cp gets extracted to a TEMP earlier
			 * (above in this case), but the surrounding
			 * int math (e.g. ((int)cp) & N) still has to
			 * coexist with the LHS char* load through TX,
			 * which can defeat COLORMAP.  Detect a TEMP int
			 * leaf inside a non-trivial int subtree and
			 * extract the whole subtree to its own TEMP so
			 * the int math runs as a separate statement
			 * before the char* load. (PCC bug filed by
			 * userland team for the cp - ((int)cp & N)
			 * pattern in tty_subr.c clist code.)
			 */
			if (needs_classb(p->n_type)) {
				P1ND *rr = p->n_right;
				P1ND *ll = p->n_left;
				if (rr && !needs_classb(rr->n_type) &&
				    rr->n_op != ICON && rr->n_op != NAME &&
				    rr->n_op != OREG && rr->n_op != TEMP &&
				    rr->n_op != REG &&
				    subtree_has_temp(rr)) {
					extract_to_temp(&p->n_right);
				} else if (ll && !needs_classb(ll->n_type) &&
				    ll->n_op != ICON && ll->n_op != NAME &&
				    ll->n_op != OREG && ll->n_op != TEMP &&
				    ll->n_op != REG &&
				    subtree_has_temp(ll)) {
					extract_to_temp(&p->n_left);
				}
			}
		}
		break;
#endif

	case SCONV:
		/*
		 * Charptr -> int/unsigned (Bug #098).
		 *
		 * Special case: SCONV(PLUS(PCONV(base), ICON off))
		 * where base is a non-charptr (word pointer or global
		 * NAME).  This pattern arises from &struct->char_member.
		 * The byte offset within the word (ALCHAR=8: 0 or 1), so the word
		 * address base + off/2 is the correct result.  Using
		 * the general T*2+X linearization here would double the
		 * base address, breaking (int)&s.c - (int)&s.
		 * (Bug #033 char-struct-offset-address)
		 */
		l = p->n_left;
		if ((p->n_type == INT || p->n_type == UNSIGNED) &&
		    ISPTR(l->n_type) &&
		    (BTYPE(l->n_type) == CHAR ||
		     BTYPE(l->n_type) == UCHAR) &&
		    l->n_op == PLUS &&
		    l->n_right->n_op == ICON &&
		    l->n_right->n_sp == NULL &&
		    l->n_left->n_op == PCONV &&
		    l->n_left->n_left != NULL &&
		    !needs_classb(l->n_left->n_left->n_type)) {
			/*
			 * base is a word pointer.  off is in bytes.
			 * Result = (int)base + off/2  (word offset).
			 */
			P1ND *base = l->n_left->n_left;
			CONSZ byteoff = getlval(l->n_right);
			CONSZ wordoff = byteoff / 2;

			/* Rewrite: SCONV(PLUS(PCONV(base),off))
			 *       => PLUS(SCONV(base,INT), wordoff)
			 */
			l->n_left->n_left = NULL;
			p1nfree(l->n_right);
			p1nfree(l->n_left); /* PCONV */
			p1nfree(l);         /* PLUS */
			base = block(SCONV, base, NULL,
			    p->n_type, p->n_df, p->n_ap);
			r = block(ICON, NULL, NULL, INT, 0, 0);
			setlval(r, wordoff);
			r->n_sp = NULL;
			p->n_op = PLUS;
			p->n_left = base;
			p->n_right = r;
			break;
		}
		/*
		 * General charptr -> int/unsigned (Bug #098).
		 * Extract any non-leaf charptr child so the SCONV
		 * templates see a clean OREG/TEMP and the byte
		 * address (T*2 + X) computation works.
		 */
		l = p->n_left;
		if ((p->n_type == INT || p->n_type == UNSIGNED) &&
		    ISPTR(l->n_type) &&
		    (BTYPE(l->n_type) == CHAR ||
		     BTYPE(l->n_type) == UCHAR)) {
			if (l->n_op != TEMP && l->n_op != NAME &&
			    l->n_op != OREG && l->n_op != ICON) {
				extract_to_temp(&p->n_left);
			}
		}
		/*
		 * Long -> char/uchar: split into long -> int, int -> char.
		 * Direct long-to-char has no table entry; both sub-steps
		 * have well-tested entries already.
		 */
		if ((p->n_left->n_type == LONG ||
		    p->n_left->n_type == ULONG) &&
		    (p->n_type == CHAR || p->n_type == UCHAR)) {
			p->n_left = block(SCONV, p->n_left, NULL,
			    INT, 0, 0);
		}
		/*
		 * Int -> double: extract int operand to TEMP so
		 * the SCONV template sees SOREG (memory), not
		 * SAREG.  This avoids CLASSA/CLASSC COLORMAP
		 * conflict (NLZ uses A as both input and output
		 * but the allocator can't express this overlap).
		 */
		l = p->n_left;
		if ((p->n_type == FLOAT || p->n_type == DOUBLE ||
		    p->n_type == LDOUBLE) &&
		    (l->n_type <= UNSIGNED) &&
		    l->n_op != OREG && l->n_op != NAME &&
		    l->n_op != TEMP) {
			extract_to_temp(&p->n_left);
		}
		/*
		 * Long -> double: extract long operand to TEMP.
		 */
		l = p->n_left;
		if ((p->n_type == FLOAT || p->n_type == DOUBLE ||
		    p->n_type == LDOUBLE) &&
		    (l->n_type == LONG || l->n_type == ULONG) &&
		    l->n_op != OREG && l->n_op != NAME &&
		    l->n_op != TEMP) {
			extract_to_temp(&p->n_left);
		}
		/*
		 * Charptr -> int/unsigned cast: (int)cp where cp
		 * is char*.  The char pointer is CLASSB (2 words).
		 * The SCONV extracts the word address (CLASSA).
		 * If the child is SCONV or has a CLASSB type,
		 * extract it to TEMP to complete the CLASSB->CLASSA
		 * conversion as a separate statement, shortening
		 * the CLASSB live range.  Fixes expressions like
		 * (cnt | (int)cp | (int)iov->base) & 1.
		 */
		l = p->n_left;
		if ((p->n_type == INT || p->n_type == UNSIGNED) &&
		    l->n_op == SCONV &&
		    needs_classb(l->n_left->n_type)) {
			extract_to_temp(&p->n_left);
		}
		/*
		 * Double -> int/long: extract double operand to TEMP
		 * so it's loaded from a B-relative OREG via LDF.
		 * For long target this also avoids the X-relative
		 * OREG codegen pitfall in the SCONV double->long
		 * SOREG template (XFAIL 434/435).
		 */
		l = p->n_left;
		if ((l->n_type == FLOAT || l->n_type == DOUBLE ||
		    l->n_type == LDOUBLE) &&
		    (p->n_type <= ULONG) &&
		    l->n_op != NAME && l->n_op != TEMP) {
			extract_to_temp(&p->n_left);
		}
		break;

	case UMUL:
		/*
		 * Bug #122: long/int load through a double index
		 * STRUCT_ARRAY[var].MEMBER_ARRAY[expr] where the inner
		 * index contains DIV/MOD.  The base address of the outer
		 * element (base + outer*sizeof(struct)) is computed into
		 * A, then RDIV for the inner index clobbers A, losing the
		 * base -- the load reads a garbage address.  Extract the
		 * DIV/MOD index to a TEMP before the address is formed so
		 * the division runs first and the base survives.
		 * (The CHAR/UCHAR case is handled separately below.)
		 */
		t = p->n_type;
		if (t != CHAR && t != UCHAR &&
		    p->n_left->n_op == PLUS) {
			l = p->n_left;
			if (l->n_right != NULL &&
			    l->n_right->n_type <= BTMASK &&
			    has_divmod(l->n_right)) {
				extract_divmod(&l->n_right);
			} else if (l->n_left != NULL &&
			    l->n_left->n_type <= BTMASK &&
			    has_divmod(l->n_left)) {
				extract_divmod(&l->n_left);
			}
		}

		/*
		 * Reduce register pressure for char pointer dereferences
		 * involving MOD or DIV.  The char pointer needs CLASSB (TX)
		 * and MOD/DIV needs T for the divisor, causing an
		 * uncolorable conflict.
		 *
		 * Two-step fix:
		 * 1. Extract MOD/DIV into a temp (avoids register
		 *    allocation bug where SCONV nodes cause the allocator
		 *    to coalesce the PLUS left operand with MOD's result
		 *    register, clobbering it during MOD evaluation).
		 * 2. Extract the entire integer sub-expression into a temp
		 *    (reduces peak register pressure below COLORMAP limit).
		 *
		 * Transform: UMUL(PLUS(char_ptr, f(off, n%b)))
		 *     into:  tmp1 = n % b;
		 *            tmp2 = f(off, tmp1);
		 *            UMUL(PLUS(char_ptr, tmp2))
		 */
		t = p->n_type;
		if ((t == CHAR || t == UCHAR) &&
		    p->n_left->n_op == PLUS) {
			P1ND *idx;
			int which;

			l = p->n_left;
			idx = NULL;
			which = 0;

			/* find the integer child with MOD/DIV */
			if (l->n_right->n_type <= BTMASK &&
			    has_divmod(l->n_right)) {
				idx = l->n_right;
				which = 1;
			} else if (l->n_left->n_type <= BTMASK &&
			    has_divmod(l->n_left)) {
				idx = l->n_left;
				which = 2;
			}

			if (idx != NULL) {
				/* step 1: extract MOD/DIV nodes */
				if (which == 1)
					extract_divmod(&l->n_right);
				else
					extract_divmod(&l->n_left);
				/* re-read after possible replacement */
				idx = (which == 1) ?
				    l->n_right : l->n_left;

				/* step 2: extract entire integer expr
				 * (loop-safe: COMOP inline under in_loop_cond,
				 * Bug #120) */
				if (which == 1)
					extract_to_temp(&l->n_right);
				else
					extract_to_temp(&l->n_left);
			}

			/*
			 * Extract int index containing bitwise ops
			 * (AND/OR/ER) to TEMP.  Pattern: code[c & 0377]
			 * where the AND competes with CLASSB pair.
			 * The index may be wrapped in MUL from PMCONV
			 * scaling, so use has_complex_index() to search the
			 * subtree recursively.
			 */
			/*
			 * Only extract when both sides of the
			 * PLUS are non-trivial -- that's when
			 * real register pressure exists.
			 * Simple array[expr] where array base
			 * is a leaf (NAME/ICON) doesn't need it.
			 */
			l = p->n_left;
			if (l->n_right != NULL &&
			    l->n_right->n_type <= BTMASK &&
			    is_nontrivial(l->n_right) &&
			    has_complex_index(l->n_right)) {
				extract_to_temp(&l->n_right);
			} else if (l->n_left != NULL &&
			    l->n_left->n_type <= BTMASK &&
			    is_nontrivial(l->n_left) &&
			    has_complex_index(l->n_left)) {
				extract_to_temp(&l->n_left);
			}
		}
		/*
		 * Char struct member at constant address:
		 * UMUL(PLUS(PCONV(ICON base), ICON byte_off)) type CHAR/UCHAR
		 *
		 * When ALCHAR >= ALINT, each char has its own word
		 * (byte_off always even).  Fold to UMUL(ICON word_addr)
		 * typed UNSIGNED so codegen uses direct sta/lda.
		 *
		 * When ALCHAR < ALINT (packed chars), chars share words.
		 * Must NOT fold -- leave as charptr for sbyt/lbyt access.
		 */
#if ALCHAR >= ALINT
		t = p->n_type;
		if ((t == CHAR || t == UCHAR) &&
		    p->n_left->n_op == PLUS) {
			/* UMUL(PLUS(PCONV(ICON base), ICON byte_off)) */
			P1ND *pl = p->n_left;
			P1ND *pll = pl->n_left;
			P1ND *plr = pl->n_right;
			if (pll->n_op == PCONV &&
			    pll->n_left->n_op == ICON &&
			    pll->n_left->n_sp == NULL &&
			    plr->n_op == ICON &&
			    plr->n_sp == NULL &&
			    (getlval(plr) & 1) == 0) {
				CONSZ waddr = getlval(pll->n_left) +
				    getlval(plr) / 2;
				p1nfree(pll->n_left);
				p1nfree(pll);
				p1nfree(plr);
				pl->n_op = ICON;
				pl->n_left = NULL;
				pl->n_right = NULL;
				slval(pl, waddr);
				pl->n_sp = NULL;
				pl->n_type = INCREF(UNSIGNED);
				p->n_type = UNSIGNED;
			}
		} else if ((t == CHAR || t == UCHAR) &&
		    p->n_left->n_op == PCONV) {
			/* UMUL(PCONV(ICON base)) -- char at offset 0 */
			P1ND *pv = p->n_left;
			P1ND *ic = pv->n_left;
			if (ic->n_op == ICON && ic->n_sp == NULL) {
				ic->n_type = INCREF(UNSIGNED);
				p->n_left = ic;
				p->n_type = UNSIGNED;
				p1nfree(pv);
			}
		}
#endif
		break;

	case FORCE:
		/* put return value in return reg */
		p->n_op = ASSIGN;
		p->n_right = p->n_left;
		p->n_left = block(REG, NULL, NULL, p->n_type, 0, 0);
		p->n_left->n_rval = RETREG(p->n_type);
		break;

	}

	/*
	 * CLASSC register pressure reduction.
	 *
	 * The ND100 has only 1 CLASSC register (RegADT = TAD).
	 * FP arithmetic templates are accumulator-based: left
	 * in SCREG, right from memory (SOREG/SNAME).  When the
	 * right operand is a sub-expression (like b*a in a+b*a),
	 * it can't go directly to memory.  Extract it to TEMP
	 * so the allocator spills it to stack (OREG).
	 *
	 * Also handles mixed int/FP: x/n where n is int or long
	 * gets SCONV(int->double) which produces a SCREG value.
	 * SCONV must be explicitly checked since is_nontrivial()
	 * treats SCONV-wrapping-a-leaf as trivial.
	 */
	if ((p->n_op == PLUS || p->n_op == MINUS ||
	     p->n_op == MUL || p->n_op == DIV ||
	     p->n_op == EQ || p->n_op == NE ||
	     p->n_op == LT || p->n_op == LE ||
	     p->n_op == GT || p->n_op == GE) &&
	    coptype(p->n_op) == BITYPE) {
		l = p->n_left;
		r = p->n_right;
		/* Extract nontrivial FP right operand to TEMP */
		if (r != NULL &&
		    (r->n_type == FLOAT || r->n_type == DOUBLE ||
		     r->n_type == LDOUBLE) &&
		    (r->n_op == SCONV || is_nontrivial(r))) {
			extract_to_temp(&p->n_right);
		}
		/* Extract nontrivial FP left operand to TEMP */
		l = p->n_left;
		if (l != NULL &&
		    (l->n_type == FLOAT || l->n_type == DOUBLE ||
		     l->n_type == LDOUBLE) &&
		    (l->n_op == SCONV || is_nontrivial(l))) {
			extract_to_temp(&p->n_left);
		}
	}

	/*
	 * Long expression in comparison pressure reduction.
	 *
	 * Comparisons like (int > long_expr) where long_expr
	 * is a multiply or shift: the SCONV(int->long) + the
	 * long operation + the comparison all compete for the
	 * 2 BREG pairs.  Extract the long sub-expression to
	 * TEMP so it's evaluated separately.
	 */
	if (clogop(p->n_op) && coptype(p->n_op) == BITYPE) {
		r = p->n_right;
		if ((r->n_type == LONG || r->n_type == ULONG) &&
		    is_nontrivial(r) &&
		    (p->n_left->n_op == SCONV ||
		     p->n_left->n_type != r->n_type)) {
			extract_to_temp(&p->n_right);
		}
		l = p->n_left;
		if ((l->n_type == LONG || l->n_type == ULONG) &&
		    is_nontrivial(l) &&
		    (p->n_right->n_op == SCONV ||
		     p->n_right->n_type != l->n_type)) {
			extract_to_temp(&p->n_left);
		}
	}

	/*
	 * Char pointer cast pressure reduction.
	 *
	 * Expressions like (int)cp | (int)iov->iov_base cast
	 * two char pointers to int.  Each cast temporarily needs
	 * CLASSB to load the 2-word char pointer.  With both
	 * in the same OR/AND expression, 2 CLASSB pairs are
	 * needed simultaneously.  Extract one to TEMP.
	 */
	/*
	 * CLASSB register pressure reduction.
	 *
	 * The ND100 has only 2 CLASSB register pairs (AD, TX),
	 * which overlap with all 4 CLASSA single registers.
	 * When 2 CLASSB pairs are consumed by operands, there
	 * are ZERO CLASSA registers left for intermediate work
	 * (struct member access through pointers, etc.).
	 *
	 * Strategy: reduce CLASSB pressure at two levels:
	 *
	 * Level 1 (charptr arithmetic): when PLUS/MINUS produces
	 * a charptr and the int operand needs indirect addressing
	 * (contains UMUL), extract the int to a TEMP.  This
	 * prevents the struct member load from conflicting with
	 * the charptr register pair.
	 *
	 * Level 2 (charptr comparisons): when both operands of
	 * a comparison produce charptrss and either involves
	 * non-trivial computation, extract one to a TEMP.
	 * The comparison then loads one operand from stack,
	 * avoiding 2 simultaneous CLASSB pairs.
	 */
	if (coptype(p->n_op) == BITYPE) {
		p = classb_reduce(p, 2);
	}

#ifdef PCC_DEBUG
	if (xdebug) {
		printf("clocal end\n");
		p1fwalk(p, eprint, 0);
	}
#endif
	return(p);
}

/*
 * remove any ARY from t
 */
static TWORD
cleanary(TWORD t)
{
	TWORD t1 = 0;

	while (t > BTMASK) {
		t1 <<= TSHIFT;
		t1 += (t & TMASK);
		t = DECREF(t);
	}
	while (t1 > BTMASK) {
		if (ISPTR(t1))
			t = INCREF(t);
		t1 = DECREF(t1);
	}
	return t;
}

/*
 * Check if a tree contains operations that need extra registers
 * when used as a char array index (AND, OR, ER, RS, LS, MUL).
 * Used to detect index computations like `c & 0377` or `c >> 3`
 * in char array accesses that create CLASSB register pressure.
 */
static int
has_complex_index(P1ND *p)
{
	if (p == NULL)
		return 0;
	if (p->n_op == AND || p->n_op == OR || p->n_op == ER ||
	    p->n_op == RS || p->n_op == LS)
		return 1;
	switch (coptype(p->n_op)) {
	case BITYPE:
		return has_complex_index(p->n_left) ||
		    has_complex_index(p->n_right);
	case UTYPE:
		return has_complex_index(p->n_left);
	}
	return 0;
}

/*
 * Check if a tree contains a TEMP leaf.  A TEMP usually marks a
 * value that was extracted earlier in clocal because the original
 * was complex (e.g. SCONV(charptr->int)).  When such a TEMP shows
 * up inside an int subtree feeding char* arithmetic, the
 * surrounding char* live ranges plus the int math can still
 * defeat COLORMAP, so we extract again.
 */
static int
subtree_has_temp(P1ND *p)
{
	if (p == NULL)
		return 0;
	if (p->n_op == TEMP)
		return 1;
	switch (coptype(p->n_op)) {
	case BITYPE:
		return subtree_has_temp(p->n_left) ||
		    subtree_has_temp(p->n_right);
	case UTYPE:
		return subtree_has_temp(p->n_left);
	}
	return 0;
}

/*
 * Check if a tree contains a MUL node (not PMCONV MUL-by-1).
 */
static int
subtree_has_mul(P1ND *p)
{
	if (p == NULL)
		return 0;
	if (p->n_op == MUL) {
		if (p->n_right && p->n_right->n_op == ICON &&
		    getlval(p->n_right) == 1) {
			/* MUL-by-1 (ptr scaling); skip but
			 * check left subtree for real MUL */
			return subtree_has_mul(p->n_left);
		}
		return 1;
	}
	switch (coptype(p->n_op)) {
	case BITYPE:
		return subtree_has_mul(p->n_left) ||
		    subtree_has_mul(p->n_right);
	case UTYPE:
		return subtree_has_mul(p->n_left);
	}
	return 0;
}

/*
 * Check if a tree contains a MOD or DIV node.
 */
static int
has_divmod(P1ND *p)
{
	if (p == NULL)
		return 0;
	if (p->n_op == MOD || p->n_op == DIV)
		return 1;
	switch (coptype(p->n_op)) {
	case BITYPE:
		return has_divmod(p->n_left) || has_divmod(p->n_right);
	case UTYPE:
		return has_divmod(p->n_left);
	}
	return 0;
}

/*
 * Check if a tree contains a LS or RS (shift) node.
 * Shift templates use NEVER(RegX) which poisons RegX
 * for all live temps during the shift instruction.
 */
static int
has_shift_op(P1ND *p)
{
	if (p == NULL)
		return 0;
	if (p->n_op == LS || p->n_op == RS)
		return 1;
	switch (coptype(p->n_op)) {
	case BITYPE:
		return has_shift_op(p->n_left) || has_shift_op(p->n_right);
	case UTYPE:
		return has_shift_op(p->n_left);
	}
	return 0;
}

/*
 * Walk a tree and replace MOD/DIV nodes with TEMPs,
 * emitting the MOD/DIV as a separate assignment via ecomp().
 * This reduces register pressure by evaluating the division
 * before the surrounding expression.
 */
static void
extract_divmod(P1ND **pp)
{
	P1ND *p = *pp;

	if (p == NULL)
		return;

	if (p->n_op == MOD || p->n_op == DIV) {
		/* Bug #120: loop-safe (COMOP inline when in_loop_cond) */
		spill_to_temp(pp, p->n_type);
		return;
	}

	switch (coptype(p->n_op)) {
	case BITYPE:
		extract_divmod(&p->n_right);
		/* FALLTHROUGH */
	case UTYPE:
		extract_divmod(&p->n_left);
		break;
	}
}

/*
 * Return 1 if type t requires a CLASSB register pair.
 * CLASSB types: long/ulong (AD or TX) and char pointers (TX).
 */
static int
needs_classb(TWORD t)
{
	if (t == LONG || t == ULONG)
		return 1;
	/*
	 * Only first-level char pointers (PTR CHAR/UCHAR/VOID)
	 * need CLASSB (TX pair).  PTR PTR CHAR (pointer to
	 * charptr) is a 1-word word pointer, NOT CLASSB.
	 */
	if (t == INCREF(CHAR) || t == INCREF(UCHAR) ||
	    t == INCREF(VOID) || t == INCREF(BOOL))
		return 1;
	return 0;
}


/*
 * Check if a tree has indirect memory access through a pointer
 * that's not the frame pointer (B).  Returns 1 if found.
 *
 * Struct member access through a pointer (sp->_cnt) produces
 * a nested UMUL: UMUL(UMUL(OREG(B,N))) or UMUL(PLUS(UMUL(...), ICON)).
 * This requires loading the pointer into a register (AREG) first,
 * then using it for X-relative addressing.  That AREG use conflicts
 * with CLASSB pairs when the charptr is in TX or AD.
 *
 * Simple stack variable access (UMUL(OREG(B,N)) or bare OREG(B,N))
 * only uses B-relative addressing and causes no register conflict.
 */
/*
 * Search subtree for any UMUL node.
 */
static int
subtree_has_umul(P1ND *p)
{
	if (p == NULL)
		return 0;
	if (p->n_op == UMUL)
		return 1;
	switch (coptype(p->n_op)) {
	case BITYPE:
		return subtree_has_umul(p->n_left) ||
		    subtree_has_umul(p->n_right);
	case UTYPE:
		return subtree_has_umul(p->n_left);
	}
	return 0;
}

static int
has_indirect_access(P1ND *p)
{
	if (p == NULL)
		return 0;
	/*
	 * A UMUL whose child subtree contains another UMUL
	 * means we load a pointer from memory, then use it
	 * for indirect addressing.  The child subtree may
	 * be arbitrarily deep (e.g. UMUL -> PLUS -> PCONV
	 * -> UMUL for struct member access with offset).
	 */
	if (p->n_op == UMUL) {
		if (subtree_has_umul(p->n_left))
			return 1;
	}
	/* Recurse into non-UMUL nodes */
	switch (coptype(p->n_op)) {
	case BITYPE:
		return has_indirect_access(p->n_left) ||
		    has_indirect_access(p->n_right);
	case UTYPE:
		return has_indirect_access(p->n_left);
	}
	return 0;
}

/*
 * Search subtree for a NAME of pointer type, i.e. the value of a
 * global or static pointer variable.
 */
static int
subtree_has_ptr_name(P1ND *p)
{
	if (p == NULL)
		return 0;
	if (p->n_op == NAME && ISPTR(p->n_type))
		return 1;
	switch (coptype(p->n_op)) {
	case BITYPE:
		return subtree_has_ptr_name(p->n_left) ||
		    subtree_has_ptr_name(p->n_right);
	case UTYPE:
		return subtree_has_ptr_name(p->n_left);
	}
	return 0;
}

/*
 * Check if a tree dereferences a pointer held in a global or static
 * variable: a UMUL whose address subtree contains a NAME of pointer
 * type, e.g. *ip is UMUL(NAME ip) and gp->m is UMUL(PLUS(NAME gp,
 * ICON)).  There is no nested UMUL, so has_indirect_access() misses
 * it, but pass2 still loads the pointer value into X to address the
 * operand (ldx i [.word _ip] / lda ,x 0).  X is half of the TX pair,
 * so this conflicts with a char pointer live in TX.  BSD port
 * bug #106.
 */
static int
has_global_ptr_deref(P1ND *p)
{
	if (p == NULL)
		return 0;
	if (p->n_op == UMUL && subtree_has_ptr_name(p->n_left))
		return 1;
	switch (coptype(p->n_op)) {
	case BITYPE:
		return has_global_ptr_deref(p->n_left) ||
		    has_global_ptr_deref(p->n_right);
	case UTYPE:
		return has_global_ptr_deref(p->n_left);
	}
	return 0;
}

/*
 * Count variable leaves (OREG, NAME, TEMP, REG) in a subtree.
 * ICON (constants) don't count. Used to detect compound
 * index expressions like n+m-1 (2 leaves) vs simple i (1 leaf).
 */
static int
count_var_leaves(P1ND *p)
{
	if (p == NULL)
		return 0;
	switch (p->n_op) {
	case OREG:
	case NAME:
	case TEMP:
	case REG:
		return 1;
	case ICON:
		return 0;
	case SCONV:
		return count_var_leaves(p->n_left);
	default:
		break;
	}
	switch (coptype(p->n_op)) {
	case BITYPE:
		return count_var_leaves(p->n_left) +
		    count_var_leaves(p->n_right);
	case UTYPE:
		return count_var_leaves(p->n_left);
	}
	return 0;
}

/*
 * Check if a subtree is "non-trivial" for CLASSB pressure:
 * it's more than a simple leaf (TEMP, REG, OREG, ICON, NAME).
 */
static int
is_nontrivial(P1ND *p)
{
	if (p == NULL)
		return 0;
	switch (p->n_op) {
	case TEMP:
	case REG:
	case ICON:
	case NAME:
	case OREG:
		return 0;
	case SCONV:
		/* SCONV wrapping a leaf is trivial */
		return is_nontrivial(p->n_left);
	default:
		return 1;
	}
}

/*
 * Check if a subtree contains a function call (CALL or UCALL).
 * Used to detect when DORIGHT will be forced on an ASSIGN.
 */
static int
has_funccall(P1ND *p)
{
	if (p == NULL)
		return 0;
	if (p->n_op == CALL || p->n_op == UCALL ||
	    p->n_op == STCALL || p->n_op == USTCALL)
		return 1;
	switch (coptype(p->n_op)) {
	case BITYPE:
		return has_funccall(p->n_left) ||
		    has_funccall(p->n_right);
	case UTYPE:
		return has_funccall(p->n_left);
	}
	return 0;
}

/*
 * Specifically a stack-local variable read (UMUL of B-relative
 * PLUS/MINUS-with-ICON or UMUL of NAME/REG/TEMP).  These fold to
 * a single OREG in pass2 canon and add no register pressure on
 * their own -- treat as if they were a leaf for classb_reduce
 * decisions.  Bug #107.
 */
static int
umul_is_local_read(P1ND *p)
{
	if (p == NULL || p->n_op != UMUL || p->n_left == NULL)
		return 0;
	if (p->n_left->n_op == NAME ||
	    p->n_left->n_op == REG ||
	    p->n_left->n_op == TEMP)
		return 1;
	if ((p->n_left->n_op == PLUS ||
	     p->n_left->n_op == MINUS) &&
	    p->n_left->n_right &&
	    p->n_left->n_right->n_op == ICON &&
	    p->n_left->n_left &&
	    (p->n_left->n_left->n_op == NAME ||
	     p->n_left->n_left->n_op == REG ||
	     p->n_left->n_left->n_op == TEMP))
		return 1;
	return 0;
}

/*
 * Find the innermost register in a UMUL chain.
 * Handles: UMUL(REG), UMUL(PLUS(REG, ICON)),
 *          UMUL(PLUS(UMUL(...(REG)...), ICON))
 * Returns the register number, or -1 if no register found.
 */
static int
umul_base_reg(P1ND *p)
{
	P1ND *addr;

	while (p != NULL && p->n_op == UMUL && p->n_left != NULL) {
		addr = p->n_left;
		if (addr->n_op == REG)
			return addr->n_rval;
		if ((addr->n_op == PLUS || addr->n_op == MINUS) &&
		    addr->n_left != NULL) {
			if (addr->n_left->n_op == REG)
				return addr->n_left->n_rval;
			/* Recurse into nested UMUL */
			p = addr->n_left;
			continue;
		}
		break;
	}
	return -1;
}

/*
 * Check if subtree p contains a UMUL with the given base register.
 */
static int
subtree_has_umul_reg(P1ND *p, int reg)
{
	if (p == NULL)
		return 0;
	if (umul_base_reg(p) == reg)
		return 1;
	switch (coptype(p->n_op)) {
	case BITYPE:
		if (subtree_has_umul_reg(p->n_right, reg))
			return 1;
		/* FALLTHROUGH */
	case UTYPE:
		return subtree_has_umul_reg(p->n_left, reg);
	}
	return 0;
}

/*
 * Check if the RHS of an ASSIGN reads from the same indirect base
 * as the LHS.  This detects compound assignment patterns like
 * ptr->member = ptr->member + 1 (from PLUSEQ rewriting), where
 * extraction to TEMP would break data dependencies across
 * loop iterations.  Bug #114.
 */
static int
rhs_reads_lhs_base(P1ND *lhs, P1ND *rhs)
{
	int reg;

	reg = umul_base_reg(lhs);
	if (reg < 0)
		return 0;
	return subtree_has_umul_reg(rhs, reg);
}

/*
 * Extract a subtree into a TEMP variable.
 * Emits an ASSIGN(TEMP, *pp) statement via ecomp(),
 * then replaces *pp with a reference to that TEMP.
 */
/*
 * Replace *pp with a TEMP holding its value.
 *
 * Normally the value is computed by a separate statement emitted via
 * ecomp() and *pp becomes a plain TEMP leaf.
 *
 * Bug #120: inside a loop controlling expression (in_loop_cond) the
 * extracted computation MUST stay in the tree, not be emitted via
 * ecomp().  ecomp() inserts a statement at the current output position,
 * which for a while/for condition is BEFORE the loop-test label that
 * the back-edge targets.  An extracted value that reads a variable
 * modified in the loop -- e.g. the masked array index in
 *   while (c = nextv(), arr[(c)&0377] & M)
 * or the MOD index in  while (c = nextv(), tbl[c % 8]) -- would then be
 * computed once in the preheader and frozen, so the loop spins on a
 * stale element.  Rewrite *pp into COMOP(ASSIGN(TEMP, expr), TEMP)
 * instead: the value is still computed into a TEMP first (preserving
 * the CLASSB register-pressure reduction) but stays inline in the
 * condition tree, so it is re-evaluated at the correct place every
 * iteration.  Same deferral technique as the Bug #114 Level-3 case.
 *
 * The same holds outside loops: the expression may be the right operand
 * of && || or ?: (if (c && q[i++ + j]), if (gp && q[gp->x])), and an
 * ecomp() statement would run its side effects, or read through the
 * guarded pointer, even when that operand is skipped.  So the COMOP
 * form is also used when the expression has side effects or reads
 * through a pointer that is not the frame pointer.  comops() (called
 * by ecomp() for the whole statement) emits the COMOP left side ahead
 * of a straight-line statement, and andorbr()/rmcops() keep it inside
 * its branch for && || ?:.  Plain variable arithmetic is harmless to
 * compute early and keeps the direct ecomp(), whose statement order
 * the existing code generation was tuned against.
 *
 * t is the TEMP type (callers may promote char->int, see below).
 */
static void
spill_to_temp(P1ND **pp, TWORD t)
{
	P1ND *p = *pp;
	P1ND *tmp1, *tmp2;

	tmp1 = tempnode(0, t, p->n_df, p->n_ap);
	tmp2 = tempnode(regno(tmp1), t, p->n_df, p->n_ap);

	if (in_loop_cond || has_side_effects(p) ||
	    has_indirect_access(p) || has_global_ptr_deref(p)) {
		*pp = block(COMOP, buildtree(ASSIGN, tmp1, p), tmp2,
		    tmp2->n_type, tmp2->n_df, tmp2->n_ap);
	} else {
		ecomp(buildtree(ASSIGN, tmp1, p));
		*pp = tmp2;
	}
}

static void
extract_to_temp_at(P1ND **pp, int site)
{
	P1ND *p = *pp;
	TWORD t = p->n_type;

	/*
	 * Already extracted by an earlier level: COMOP(ASSIGN(T, e), T)
	 * is a TEMP value.  Extracting it again only nests COMOPs and adds
	 * a redundant TEMP copy (seen in rogue init.c:
	 * if (!*str) *str = md_malloc(n);).
	 */
	if (p->n_op == COMOP && p->n_right != NULL &&
	    p->n_right->n_op == TEMP)
		return;

#ifdef WORD_ADDRESSED
	/*
	 * Promote char/uchar TEMPs to int/unsigned.  On word-addressed
	 * machines, if a char TEMP is spilled to stack, PCC creates
	 * UMUL(OREG PTR|UCHAR) that matches charptr byte-deref
	 * templates (lbyt/sbyt), treating the 1-word stack slot as a
	 * 2-word char pointer and corrupting memory.  Using int type
	 * makes spilled TEMPs match word-level templates instead.
	 */
	if (t == CHAR)
		t = INT;
	else if (t == UCHAR)
		t = UNSIGNED;
#endif

	spill_to_temp(pp, t);
}

/*
 * Check if a tree contains an op that has visible side effects
 * (assignments, increments, function calls).  Such trees cannot
 * be safely hoisted out of a loop test by extract_to_temp,
 * because ecomp() inserts the extracted statement at the current
 * statement position which may be ABOVE the loop body in source
 * order (e.g. before the for-loop init).  Bug #107 follow-up.
 */
static int
has_side_effects(P1ND *p)
{
	if (p == NULL)
		return 0;
	switch (p->n_op) {
	case ASSIGN:
	case PLUSEQ: case MINUSEQ: case MULEQ: case DIVEQ:
	case MODEQ: case ANDEQ: case OREQ: case EREQ:
	case LSEQ: case RSEQ:
	case CALL: case UCALL: case STCALL: case USTCALL:
	case INCR: case DECR:
		return 1;
	}
	switch (coptype(p->n_op)) {
	case BITYPE:
		return has_side_effects(p->n_left) ||
		    has_side_effects(p->n_right);
	case UTYPE:
		return has_side_effects(p->n_left);
	}
	return 0;
}

/*
 * Return 1 if p is the address of a global or static object:
 * an ICON address constant or U&(NAME).
 */
static int
is_global_addr(P1ND *p)
{
	if (p->n_op == ICON)
		return 1;
	if (p->n_op == ADDROF && p->n_left != NULL &&
	    p->n_left->n_op == NAME)
		return 1;
	return 0;
}

/*
 * Char-aligned struct copy (clocal STASG): return 1 if the char
 * pointer a (&dst or &src) is not word aligned, so the word copy
 * cannot be used.  A symbol or pointer plus a non-zero byte offset
 * (PLUS ... ICON) is treated as unaligned (the Fix #127 rule); a frame
 * address MINUS(PCONV(B), boff) is word aligned exactly when boff is
 * even.
 */
static int
charaddr_needs_bytecopy(P1ND *a)
{
	if (a->n_op != PLUS && a->n_op != MINUS)
		return 0;
	if (a->n_right == NULL || a->n_right->n_op != ICON ||
	    a->n_right->n_sp != NULL)
		return 0;
	if (a->n_op == PLUS)
		return (getlval(a->n_right) != 0);
	return ((getlval(a->n_right) & 1) != 0);
}

/*
 * Return 1 if p is a NAME for a whole object of struct type ss
 * (not a member at offset 0 of an enclosing struct, which is also a
 * NAME, of the outer symbol, with the member's type).
 */
static int
is_whole_named_struct(P1ND *p, struct ssdesc *ss)
{
	struct symtab *sp;

	if (p->n_op != NAME || (sp = p->n_sp) == NULL)
		return 0;
	return ((BTYPE(sp->stype) == STRTY || BTYPE(sp->stype) == UNIONTY) &&
	    !ISPTR(sp->stype) && !ISARY(sp->stype) && sp->sss == ss);
}

/*
 * Level 7 helper: return 1 if the int index idx of a char store
 * through base + idx must be moved to a TEMP.
 *
 * Not needed for a plain variable read (it folds to one OREG in
 * pass2), and not for a global array base with a word variable plus
 * a constant (E[j+24]): that compiles, and the constant folds into
 * the address.  The MUL by the element size is looked through.
 */
static int
char_index_needs_temp(P1ND *base, P1ND *idx)
{
	P1ND *ix;

	ix = idx;
	if (ix->n_op == MUL && ix->n_right->n_op == ICON)
		ix = ix->n_left;
	/* already extracted by an earlier level: COMOP(ASSIGN(T, e), T) */
	if (ix->n_op == COMOP && ix->n_right->n_op == TEMP)
		return 0;
	/* a char variable read (gb[cc]) is a byte load that needs TX */
	if (ix->n_op == SCONV &&
	    (ix->n_left->n_type == CHAR || ix->n_left->n_type == UCHAR))
		return 1;
	if (!is_nontrivial(ix) || umul_is_local_read(ix))
		return 0;
	if (is_global_addr(base) &&
	    (ix->n_op == PLUS || ix->n_op == MINUS) &&
	    ix->n_right->n_op == ICON &&
	    (ix->n_left->n_op == NAME || umul_is_local_read(ix->n_left)))
		return 0;
	return 1;
}

/*
 * Reduce CLASSB register pressure in a binary expression tree.
 *
 * Two-level strategy:
 *
 * Level 1 - Charptr arithmetic (PLUS/MINUS producing char*):
 *   When the int operand involves indirect addressing (UMUL),
 *   extract it to a TEMP.  This prevents the struct member
 *   load from conflicting with the charptr register pair.
 *   Example: PLUS(q, sp->_cnt) becomes
 *            tmp = sp->_cnt; PLUS(q, tmp)
 *
 * Level 2 - Charptr comparisons (both operands are char*):
 *   When both operands produce charptrss and either is non-trivial,
 *   extract one to a TEMP.  The comparison then loads one operand
 *   from the stack, needing only 1 CLASSB pair at a time.
 *   Example: GE(sp->_ptr, q+n) becomes
 *            tmp = q+n; GE(sp->_ptr, tmp)
 *
 * The Sethi-Ullman demand count (classb_demand) guides when
 * reduction is needed.  With only 2 CLASSB pairs that overlap
 * all 4 CLASSA registers, demand >= 2 means zero CLASSA
 * registers remain for intermediate work like indirect loads.
 */
static P1ND *
classb_reduce(P1ND *p, int max)
{
	int o;
	P1ND *l, *r;

	if (p == NULL || coptype(p->n_op) != BITYPE)
		return p;

	o = p->n_op;
	l = p->n_left;
	r = p->n_right;

	/*
	 * Skip sequential ops where children don't need
	 * registers simultaneously.  ASSIGN is handled
	 * specially in Level 3 below.
	 */
	if (o == COMOP || o == CM ||
	    o == FUNARG || o == CALL || o == UCALL ||
	    o == PLUSEQ || o == MINUSEQ ||
	    o == MULEQ || o == DIVEQ || o == MODEQ ||
	    o == LSEQ || o == RSEQ ||
	    o == QUEST || o == COLON || o == FORCE)
		return p;

	/* Skip ASSIGN for L1/L2 - handled in L3 */
	if (o == ASSIGN)
		goto level3;

	/*
	 * Level 1: Charptr arithmetic with indirect int operand.
	 *
	 * PLUS/MINUS producing char* where the int child has
	 * UMUL (struct member via pointer).  Extract the int
	 * child to a TEMP so it becomes a simple B-relative
	 * load, avoiding register conflict with the charptr.
	 */
	if ((o == PLUS || o == MINUS) && needs_classb(p->n_type)) {
		/*
		 * Find the non-charptr (int) child that needs
		 * non-trivial evaluation and conflicts with CLASSB.
		 * The child must have an integer type: the address of
		 * a char array member is PCONV(PTR ARY char), which
		 * needs_classb() does not count, but it is an address,
		 * not an index; moving it to a word TEMP loses its
		 * byte offset (test 861).
		 *
		 * Three conflict patterns:
		 * 1. Indirect access (nested UMUL, or UMUL through
		 *    a global pointer, bug #106): charptr in TX
		 *    blocks X for struct member access.
		 * 2. DIV/MOD (RDIV): needs A, D, T which overlaps
		 *    both CLASSB pairs (AD and TX).
		 * 3. MUL (RMPY): compound index like 6*i+j or
		 *    2*blksize needs extra AREG, conflicts with
		 *    CLASSB charptr pairs.
		 * 4. Function call (q[f()]): the call clobbers all
		 *    registers, so the charptr cannot stay in TX
		 *    across it.
		 *
		 * Extract non-trivial int children with any of
		 * these patterns to a TEMP so they're evaluated
		 * before the charptr is loaded.
		 */
		if (!needs_classb(r->n_type) && ISINTEGER(r->n_type) &&
		    is_nontrivial(r) &&
		    (has_indirect_access(r) || has_global_ptr_deref(r) ||
		    has_funccall(r) ||
		    has_divmod(r) || subtree_has_mul(r) ||
		    count_var_leaves(r) > 1)) {
			/*
			 * Two-step for DIV/MOD: extract DIV/MOD
			 * nodes first to avoid RDIV clobbering
			 * sibling values, then extract the whole
			 * int expression.  For indirect access,
			 * single extraction suffices.
			 */
			if (has_divmod(r))
				extract_divmod(&p->n_right);
#ifdef PCC_DEBUG
			if (xdebug)
				printf("classb_reduce L1: "
				    "extracting right int "
				    "child to TEMP\n");
#endif
			extract_to_temp(&p->n_right);
			return p;
		}
		if (!needs_classb(l->n_type) && ISINTEGER(l->n_type) &&
		    is_nontrivial(l) &&
		    (has_indirect_access(l) || has_global_ptr_deref(l) ||
		    has_funccall(l) ||
		    has_divmod(l) || subtree_has_mul(l) ||
		    count_var_leaves(l) > 1)) {
			if (has_divmod(l))
				extract_divmod(&p->n_left);
#ifdef PCC_DEBUG
			if (xdebug)
				printf("classb_reduce L1: "
				    "extracting left int "
				    "child to TEMP\n");
#endif
			extract_to_temp(&p->n_left);
			return p;
		}
	}

	/*
	 * Level 2: Both children are char pointers and at least
	 * one is non-trivial.  Extract one child to a TEMP.
	 *
	 * This covers charptr comparisons where both operands
	 * need CLASSB pairs simultaneously.  Long comparisons
	 * are NOT included - they have dedicated templates that
	 * handle 2 CLASSB pairs correctly (twolcomp).
	 *
	 * Only triggered for char pointer types (not long/ulong)
	 * because char pointers use the Zv comparison code which
	 * converts both to scalar byte addresses using A, D, T, X
	 * - requiring all 4 AREG registers and thus both CLASSB
	 * pairs.
	 */
	{
		int l_is_charptr, r_is_charptr;

		l_is_charptr = ISPTR(l->n_type) &&
		    (BTYPE(l->n_type) == CHAR ||
		     BTYPE(l->n_type) == UCHAR ||
		     BTYPE(l->n_type) == VOID ||
		     BTYPE(l->n_type) == BOOL);
		r_is_charptr = ISPTR(r->n_type) &&
		    (BTYPE(r->n_type) == CHAR ||
		     BTYPE(r->n_type) == UCHAR ||
		     BTYPE(r->n_type) == VOID ||
		     BTYPE(r->n_type) == BOOL);

		if (l_is_charptr && r_is_charptr &&
		    (is_nontrivial(r) || is_nontrivial(l)) &&
		    !(umul_is_local_read(l) && umul_is_local_read(r)) &&
		    !has_side_effects(l) && !has_side_effects(r)) {
#ifdef PCC_DEBUG
			if (xdebug)
				printf("classb_reduce L2: extracting "
				    "right charptr child (op %d) to "
				    "TEMP\n", r->n_op);
#endif
			/*
			 * Only extract a side that is itself non-trivial.
			 * Extracting a trivial local-read side (e.g. a
			 * for-loop iteration variable) creates a stale
			 * TEMP snapshot that the loop body's update of
			 * the variable never propagates to.  Bug #107
			 * second follow-up (qsort.c bsort variant).
			 */
			if (is_nontrivial(r) && !umul_is_local_read(r))
				extract_to_temp(&p->n_right);
			else if (is_nontrivial(l) && !umul_is_local_read(l))
				extract_to_temp(&p->n_left);
			return p;
		}
	}

level3:
	/*
	 * Level 3: ASSIGN to charptr struct member with
	 * complex RHS.  When assigning a charptr to a struct
	 * member accessed through a pointer (has_indirect_access
	 * on LHS), the store needs X for struct addressing
	 * while the charptr value occupies TX.  If the RHS is
	 * non-trivial (e.g. ternary or arithmetic), extract it
	 * to a TEMP first.  This shortens the charptr live
	 * range, reducing function-level register pressure.
	 *
	 * EXCEPTION (Bug #114): compound assignment rewriting
	 * (PLUSEQ/MINUSEQ) creates ASSIGN(ptr, PLUS(copy(ptr), N))
	 * where the RHS reads the same struct member the LHS
	 * writes.  If this ASSIGN is part of a while(&&) condition,
	 * extract_to_temp emits the RHS computation BEFORE the
	 * loop's contlab (during eve() in whprefix).  The TEMP
	 * value is computed once and reused on each iteration,
	 * so the pointer never advances past the second byte.
	 * Skip extraction when the RHS reads from the same
	 * indirect base as the LHS (compound assignment pattern).
	 */
	if (o == ASSIGN && needs_classb(p->n_type) &&
	    has_indirect_access(l) && is_nontrivial(r)) {
		/*
		 * Bug #114: compound assignment (PLUSEQ rewrite)
		 * to a charptr struct member inside a while(&&)
		 * condition.  extract_to_temp calls ecomp() which
		 * emits the computation BEFORE contlab during
		 * eve() in whprefix.  The TEMP is computed once
		 * before the loop, so _ptr never advances past
		 * the second byte.
		 *
		 * Fix: when in a loop condition AND the RHS reads
		 * the same indirect base as the LHS (compound
		 * assignment from PLUSEQ/MINUSEQ), embed the TEMP
		 * as a COMOP inside the tree instead of emitting
		 * via ecomp().  The COMOP stays in the tree and
		 * gets evaluated at the right place (inside the
		 * loop condition) when rmcops/ecode processes it.
		 */
		if (in_loop_cond && rhs_reads_lhs_base(l, r)) {
			P1ND *tmp1, *tmp2;
#ifdef PCC_DEBUG
			if (xdebug)
				printf("classb_reduce L3: inline "
				    "COMOP for compound assign "
				    "in loop cond (Bug #114)\n");
#endif
			tmp1 = tempnode(0, r->n_type,
			    r->n_df, r->n_ap);
			tmp2 = tempnode(regno(tmp1), r->n_type,
			    r->n_df, r->n_ap);
			/*
			 * Rewrite: ASSIGN(lhs, rhs)
			 *      --> COMOP(ASSIGN(TEMP, rhs),
			 *               ASSIGN(lhs, TEMP))
			 * The COMOP left-side computes the value;
			 * the COMOP right-side stores it.  Both
			 * stay in the tree for deferred emission.
			 */
			p->n_right = tmp2;
			p = block(COMOP,
			    buildtree(ASSIGN, tmp1, r),
			    p, p->n_type, p->n_df, p->n_ap);
			return p;
		}
#ifdef PCC_DEBUG
		if (xdebug)
			printf("classb_reduce L3: extracting "
			    "charptr RHS (op %d) from ASSIGN to "
			    "struct member to TEMP\n", r->n_op);
#endif
		extract_to_temp(&p->n_right);
		return p;
	}

	/*
	 * Level 4: ASSIGN of char value where both sides dereference
	 * byte pointers.  Both UMUL children need CLASSB TX for the
	 * byte pointer arithmetic; extract RHS to TEMP to serialize.
	 *
	 * Pattern: b[0][j+1] = a[j]  (2D char array indexing)
	 */
	{
		P1ND *rr = r;
		/* Unwrap SCONV to find the UMUL */
		if (rr->n_op == SCONV && rr->n_left)
			rr = rr->n_left;
		if (o == ASSIGN &&
		    (p->n_type == CHAR || p->n_type == UCHAR) &&
		    l->n_op == UMUL && rr->n_op == UMUL &&
		    is_nontrivial(r)) {
			/*
			 * Skip if extracting would hoist a
			 * side-effecting dereference out of
			 * a loop.  Two patterns:
			 *
			 * 1. *localptr (UMUL of UMUL(REG+/-ICON))
			 * 2. *charptr++ (UMUL of COMOP/PLUS on
			 *    charptr, e.g. while (*s1++ = *s2++))
			 *
			 * Case 2 (Bug #034): the RHS charptr has
			 * post-increment.  extract_to_temp emits
			 * the read via ecomp() BEFORE the while
			 * loop's continue label, so the read runs
			 * once and the loop writes stale data.
			 */
			int skip = 0;
			P1ND *rc = rr->n_left;
			if (rc && rc->n_op == UMUL && rc->n_left) {
				int co = rc->n_left->n_op;
				if ((co == MINUS || co == PLUS) &&
				    rc->n_left->n_left->n_op == REG &&
				    rc->n_left->n_right->n_op == ICON)
					skip = 1;
				if (co == REG || co == TEMP)
					skip = 1;
			}
			/*
			 * Skip if RHS charptr child is COMOP
			 * with a nested COMOP as its right child
			 * (post-increment/decrement, Bug #034).
			 *
			 * Pre-increment/decrement has COMOP with
			 * ASSIGN as right child -- extracting is
			 * safe because the side effect and value
			 * are in a single ASSIGN node.
			 *
			 * Exception: if LHS ALSO has a charptr
			 * COMOP with pre-inc/dec (ASSIGN right
			 * child), both sides need TX and we MUST
			 * extract RHS to serialize.  This handles
			 * *--d = *s++ (Bug #095).
			 */
			if (rc && rc->n_op == COMOP &&
			    needs_classb(rc->n_type) &&
			    rc->n_right &&
			    rc->n_right->n_op == COMOP) {
				P1ND *lc = l->n_left;
				if (lc && lc->n_op == COMOP &&
				    needs_classb(lc->n_type) &&
				    lc->n_right &&
				    lc->n_right->n_op == ASSIGN)
					skip = 0;
				else
					skip = 1;
			}
			/*
			 * Inside a loop body we build ourselves (Fix #127
			 * char-aligned struct copy), extracting the RHS
			 * deref would hoist the source read out of the loop.
			 * Keep it inline.
			 */
			if (in_loop_cond)
				skip = 1;
			if (skip)
				goto level5;
			TWORD lt = l->n_left->n_type;
			TWORD rt = rr->n_left->n_type;
			if (needs_classb(lt) && needs_classb(rt)) {
#ifdef PCC_DEBUG
			if (xdebug)
				printf("classb_reduce L4: extracting "
				    "RHS UMUL (both sides deref "
				    "byte ptrs) to TEMP\n");
#endif
			extract_to_temp(&p->n_right);
			return p;
		}
		}
	}

level5:
	/*
	 * Level 5: ASSIGN to char UMUL where the RHS contains
	 * a charptr dereference inside an OR/AND/ER expression.
	 *
	 * Pattern: ep[c>>3] |= bittab[c&07]
	 * Tree: ASSIGN(UMUL(ep+idx), OR(UMUL(ep+idx), UMUL(bittab+idx)))
	 * The |= expands to read-modify-write with 3 charptr accesses.
	 * Extract the RHS to TEMP, and also extract the LHS UMUL
	 * address if complex (has sub-expressions needing CLASSA).
	 */
	{
		P1ND *inner_r = r;
		/* Unwrap SCONV to find OR/AND/ER */
		while (inner_r && inner_r->n_op == SCONV)
			inner_r = inner_r->n_left;
		if (o == ASSIGN &&
		    (p->n_type == CHAR || p->n_type == UCHAR) &&
		    l->n_op == UMUL && is_nontrivial(r) &&
		    needs_classb(l->n_left->n_type) &&
		    inner_r != NULL &&
		    (inner_r->n_op == OR || inner_r->n_op == AND ||
		     inner_r->n_op == ER) &&
		    subtree_has_umul(inner_r)) {
#ifdef PCC_DEBUG
			if (xdebug)
				printf("classb_reduce L5: extracting "
				    "RHS with nested charptr deref\n");
#endif
			extract_to_temp(&p->n_right);
			/*
			 * Also extract the LHS UMUL address if it
			 * has non-trivial sub-expressions (e.g.
			 * shift, arithmetic).  Without this, the
			 * CLASSB node for the char pointer address
			 * can have 2+ CLASSA neighbors (the index
			 * computation + the extracted RHS TEMP),
			 * causing COLORMAP to reject it.
			 */
			l = p->n_left; /* refresh after extraction */
			if (l->n_op == UMUL &&
			    is_nontrivial(l->n_left)) {
				extract_to_temp(&l->n_left);
			}
			return p;
		}
	}

	/*
	 * Level 6: AND/OR/ER where BOTH children are
	 * SCONV(int, UMUL(char, charptr_expr)).  Each UMUL(char)
	 * needs a CLASSB pair.  Two simultaneous = 2 pairs +
	 * AREG for the AND/OR result = uncolorable.
	 * Extract RHS to TEMP to serialize.
	 *
	 * Pattern: if (ep[c>>3] & bittab[c&07])
	 * Only triggers for the EXACT SCONV(UMUL(char)) pattern
	 * to avoid false positives.
	 */
	if ((o == AND || o == OR || o == ER) &&
	    l->n_op == SCONV && r->n_op == SCONV &&
	    l->n_left != NULL && r->n_left != NULL &&
	    l->n_left->n_op == UMUL && r->n_left->n_op == UMUL &&
	    (l->n_left->n_type == CHAR || l->n_left->n_type == UCHAR) &&
	    (r->n_left->n_type == CHAR || r->n_left->n_type == UCHAR) &&
	    is_nontrivial(l->n_left) && is_nontrivial(r->n_left)) {
#ifdef PCC_DEBUG
		if (xdebug)
			printf("classb_reduce L6: extracting "
			    "RHS charptr deref from "
			    "AND/OR expr\n");
#endif
		extract_to_temp(&p->n_right);
		return p;
	}

	/*
	 * Level 7: ASSIGN of a value wider than char through a
	 * computed char pointer, BSD port bug #107.
	 *
	 * Pattern: desc[n+1] = v;  (v int/short/long, n a variable)
	 * Tree: ASSIGN(UMUL(PLUS(desc, MUL(PLUS(n, 1), 1))), SCONV(v))
	 * (the MUL by the element size is not folded yet here).
	 * Also gb[cc] = v with a char index cc (the index read is a
	 * byte load that needs TX itself), and gb[cc] += 2, which
	 * arrives here as ASSIGN(UMUL(addr), SCONV(PLUS(.., 2))).
	 *
	 * The address sits in TX while the RHS is converted to char,
	 * which needs the remaining CLASSA registers, and the spill
	 * loop in pass2 does not converge.  Level 1 already moves a
	 * compound index with 2+ variable leaves (desc[n+m]) to a
	 * TEMP; other non-trivial indexes are left inline.  Extract
	 * the int index to a TEMP here (see char_index_needs_temp()),
	 * which gives the same tree as the desc[n+m] case.
	 */
	if (o == ASSIGN &&
	    (p->n_type == CHAR || p->n_type == UCHAR) &&
	    l->n_op == UMUL && l->n_left != NULL &&
	    (l->n_left->n_op == PLUS || l->n_left->n_op == MINUS) &&
	    needs_classb(l->n_left->n_type) &&
	    r->n_op != ICON &&
	    (r->n_op == SCONV || is_nontrivial(r))) {
		P1ND *a = l->n_left;

		/*
		 * Walk down the char * PLUS/MINUS chain: *(q + X + 1)
		 * is UMUL(PLUS(PLUS(q, X), 1)) and X is in the inner
		 * node.  The char * operand of each node is the next.
		 */
		while (a != NULL &&
		    (a->n_op == PLUS || a->n_op == MINUS) &&
		    needs_classb(a->n_type)) {
			if (!needs_classb(a->n_right->n_type) &&
			    ISINTEGER(a->n_right->n_type) &&
			    char_index_needs_temp(a->n_left, a->n_right)) {
#ifdef PCC_DEBUG
				if (xdebug)
					printf("classb_reduce L7: extracting "
					    "right int index of char store "
					    "to TEMP\n");
#endif
				extract_to_temp(&a->n_right);
				return p;
			}
			if (!needs_classb(a->n_left->n_type) &&
			    ISINTEGER(a->n_left->n_type) &&
			    char_index_needs_temp(a->n_right, a->n_left)) {
#ifdef PCC_DEBUG
				if (xdebug)
					printf("classb_reduce L7: extracting "
					    "left int index of char store "
					    "to TEMP\n");
#endif
				extract_to_temp(&a->n_left);
				return p;
			}
			if (needs_classb(a->n_left->n_type))
				a = a->n_left;
			else
				a = a->n_right;
		}
	}

	return p;
}

void
myp2tree(P1ND *p)
{
	struct symtab *sp;
	int o = p->n_op;

	switch (o) {
	case FCON:
		sp = tmpalloc(sizeof(struct symtab));
		memset(sp, 0, sizeof(struct symtab));
		sp->sclass = STATIC;
		sp->slevel = 1; /* fake numeric label */
		sp->soffset = getlab();
		sp->stype = p->n_type;
		sp->squal = (CON >> TSHIFT);

		defloc(sp);
		ninval(0, tsize(sp->stype, sp->sdf, sp->sap), p);

		p->n_op = NAME;
		slval(p, 0);
		p->n_sp = sp;
		break;

	case PLUS:
	case MINUS:
		/*
		 * B +/- off typed as a (1-word) pointer to a char-aligned
		 * struct/union: offcon() made off a BYTE offset (Bug #126),
		 * and clocal()'s PCONV handler turns every char access into
		 * char-pointer arithmetic on it.  What is left here is the
		 * pointer value itself (&local_charstruct, word struct
		 * copy), which is a word address: B +/- off/2.  oalloc()
		 * word-aligns AUTOs on WORD_ADDRESSED targets and params
		 * are word slots, so off is even for a whole struct.
		 * Without this the value was B +/- off WORDS, twice as far
		 * as the frame slot.  An odd off is a nested char struct
		 * at an odd byte (&L.ch), which a word pointer cannot
		 * express (the known #126 limitation); point at the word
		 * that holds its first byte.  The byte-copy STASG path
		 * returns such a value, normally discarded.
		 */
		if (p->n_left->n_op == REG && p->n_left->n_rval == FPREG &&
		    p->n_right->n_op == ICON && p->n_right->n_sp == NULL &&
		    ISPTR(p->n_type) &&
		    (BTYPE(p->n_type) == STRTY || BTYPE(p->n_type) == UNIONTY) &&
		    talign(DECREF(p->n_type), p->pss) == SZCHAR) {
			if (o == MINUS)
				slval(p->n_right, (getlval(p->n_right) + 1) / 2);
			else
				slval(p->n_right, getlval(p->n_right) / 2);
		}
		break;
	}
}

/*ARGSUSED*/
int
andable(P1ND *p)
{
	return(1);  /* all names can have & taken on them */
}

/*
 * Return 1 if a variable of type type is OK to put in register.
 *
 * Plain char/uchar must NOT be register-allocated on word-addressed
 * machines.  When a char TEMP is spilled to stack, PCC creates
 * UMUL(OREG) nodes that match the charptr byte-deref templates
 * (lbyt/sbyt).  Those templates treat the 1-word stack slot as a
 * 2-word charptr, reading garbage into TX and corrupting memory.
 * Char pointers (PTR|CHAR) are fine -- they are SBREG class with
 * proper 2-word spill handling.
 */
int
cisreg(TWORD t)
{
	if (t == CHAR || t == UCHAR)
		return 0;
	return 1;
}

/*
 * return a node, for structure references, which is suitable for
 * being added to a pointer of type t, in order to be off bits offset
 * into a structure
 * t, d, and s are the type, dimension offset, and sizeoffset
 * For nova, return the type-specific index number which calculation
 * is based on its size. For example, char a[3] would return 3.
 * Be careful about only handling first-level pointers, the following
 * indirections must be fullword.
 */
P1ND *
offcon(OFFSZ off, struct tdef *td)
{
	register P1ND *p;
	TWORD t = td->type;

	if (xdebug)
		printf("offcon: OFFSZ %ld type %x dim %p siz %ld\n",
		    off, t, td->df, tsize(t, td->df, td->ss));

	p = bcon(off/SZINT);
	if (t == INCREF(CHAR) || t == INCREF(UCHAR) ||
	    t == INCREF(VOID) ||
	    t == INCREF(ARY|CHAR) || t == INCREF(ARY|UCHAR))
		slval(p, off/SZCHAR); /* byte offset for char* */
	else if (ISPTR(t) && talign(DECREF(t), td->ss) == SZCHAR)
		/*
		 * Bug #126: pointer to a char-aligned aggregate (a struct
		 * whose members are all packed chars, so it can begin at an
		 * odd char offset).  A word offset would floor away the odd
		 * char.  Return the byte offset; clocal()'s PCONV handler
		 * splits it back into a word symbol offset plus a byte index
		 * when the (necessarily char) members are accessed.
		 */
		slval(p, off/SZCHAR);
	return(p);
}

/*
 * Allocate off bits on the stack.  p is a tree that when evaluated
 * is the multiply count for off, t is a NAME node where to write
 * the allocated address.
 */
void
spalloc(P1ND *t, P1ND *p, OFFSZ off)
{
	P1ND *sp;

cerror("spalloc");
	if ((off % SZINT) == 0)
		p =  buildtree(MUL, p, bcon(off/SZINT));
	else if ((off % SZSHORT) == 0) {
		p = buildtree(MUL, p, bcon(off/SZSHORT));
		p = buildtree(PLUS, p, bcon(1));
		p = buildtree(RS, p, bcon(1));
	} else if ((off % SZCHAR) == 0) {
		p = buildtree(MUL, p, bcon(off/SZCHAR));
		p = buildtree(PLUS, p, bcon(3));
		p = buildtree(RS, p, bcon(2));
	} else
		cerror("roundsp");

	/* save the address of sp */
	sp = block(REG, NULL, NULL, PTR+INT, t->n_df, t->n_ap);
	slval(sp, 0);
//	sp->n_rval = STKREG;
	t->n_type = sp->n_type;
	ecomp(buildtree(ASSIGN, t, sp)); /* Emit! */

	/* add the size to sp */
	sp = block(REG, NULL, NULL, p->n_type, 0, 0);
	slval(sp, 0);
//	sp->n_rval = STKREG;
	ecomp(buildtree(PLUSEQ, sp, p));
}

#ifdef os_none
/*
 * Print out a string of characters.
 * Assume that the assembler understands C-style escape
 * sequences.
 */
void
instring(struct symtab *sp)
{
	unsigned short sh[2];
	char *s;
	TWORD t;
	P1ND *p;

	locctr(STRNG, sp);
	defloc(sp);

	t = BTYPE(sp->stype);
	s = sp->sname;
	if (t == ctype(USHORT)) {
		/* convert to UTF-16 */
		p = xbcon(0, NULL, t);
		while (*s) {
			cp2u16(u82cp(&s), sh);
			if ((glval(p) = sh[0]))
				inval(0, SZSHORT, p);
			if ((glval(p) = sh[1]))
				inval(0, SZSHORT, p);
		}
		slval(p, 0);
		inval(0, SZSHORT, p);
		p1nfree(p);
	} else if (t == ctype(SZINT < 32 ? ULONG : UNSIGNED) ||
	    t == ctype(SZINT < 32 ? LONG : INT)) {
		/* convert to UTF-32 */
		p = xbcon(0, NULL, t);
		while (*s) {
			slval(p, u82cp(&s));
			inval(0, SZINT < 32 ? SZLONG : SZINT, p);
		}
		slval(p, 0);
		inval(0, SZINT < 32 ? SZLONG : SZINT, p);
		p1nfree(p);
	} else if (t == CHAR || t == UCHAR) {
		int chno = 0;
		printf(PRTPREF "\t.TXT \"");
		for (; *s; s++) {
			if (*s == '\\') {
				printf("<%o>", esccon(&s));
			} else
				printf("%c", *s);

			if (chno++ >= 60) {
				printf("\r\n" PRTPREF);
				chno = 0;
			}
		}

		printf("\"\n");
	} else
		cerror("instring %ld", t);
}
#endif

/*
 * print out a constant node
 * mat be associated with a label
 *
 * Return 1 if we emitted the value ourselves, 0 to let the generic
 * inval() in init.c emit it via astypnames[] (".word", ".byte", etc.).
 *
 * INT, SHORT, CHAR and pointers are handled by the generic path.
 * LONG/LONGLONG must be split into multiple 16-bit .word directives
 * because the nd100 assembler has no 32- or 64-bit directive.
 *
 * Char pointer (PTR CHAR/UCHAR) initializers are 2 words: word address
 * + byte offset.  These arrive as PCONV(ICON) for null/int constants
 * or as bare ICON with PTR CHAR/UCHAR type for string literals.
 * The generic path would only emit 1 word, so we handle them here.
 */
static void
ninval_charptr(P1ND *ic)
{
	struct symtab *sp;
	long lv;

	sp = ic->n_sp;
	lv = (long)glval(ic);
	/*
	 * word 1: word address, word 2: byte offset.
	 *
	 * For a symbol + addend (`char *p = arr + N`, `&arr[N]`) the addend
	 * lv is in BYTES, but the symbol is a WORD address, so the addend
	 * must be split: word addend = lv/2, byte offset = lv%2.  Emitting
	 * lv directly as a word addend overshoots by 2x (the pointer lands
	 * N words -- 2N bytes -- past the base) and drops any odd byte.
	 * This mirrors the PLUS(PCONV(ICON),ICON) &struct.member case in
	 * ninval() below.
	 *
	 * The split must FLOOR, not truncate toward zero as C's / and %
	 * do: for lv = -1 truncation yields woff = 0, boff = -1, and a
	 * negative byte offset is not representable.  Flooring yields
	 * woff = -1, boff = 1, which is the same address.
	 */
	if (sp != NULL) {
		long woff, boff;

		woff = lv >= 0 ? lv / 2 : -((-lv + 1) / 2);
		boff = lv - woff * 2;
		printf("\t.word ");
		if ((sp->sclass == STATIC && sp->slevel > 0)) {
			int o = sp->soffset;
			printf(LABFMT, o < 0 ? -o : o);
		} else
			printf("%s", getexname(sp));
		if (woff)
			printf("+%ld", woff);
		printf("\n");
		printf("\t.word 0%lo\n", boff);
	} else {
		/*
		 * Pure integer constant (NULL, (char *)const): no symbol to
		 * split against, so the value is emitted as-is with a zero
		 * byte offset.
		 */
		printf("\t.word " CONFMT "\n", lv & 0xffff);
		printf("\t.word 00\n");
	}
}

int
ninval(CONSZ off, int fsz, P1ND *p)
{
	TWORD t = p->n_type;
	long long v;
	long lv;

	/*
	 * Char pointer initializers need 2 words (word addr + byte offset).
	 * Handle PCONV(ICON) (null or cast constant) and bare ICON with
	 * PTR CHAR/UCHAR type (string literal address).
	 */
	if (ISPTR(t) && (BTYPE(t) == CHAR || BTYPE(t) == UCHAR)) {
		if (p->n_op == ICON) {
			ninval_charptr(p);
			return 1;
		}
		if (p->n_op == PCONV && p->n_left->n_op == ICON) {
			ninval_charptr(p->n_left);
			return 1;
		}
		/*
		 * &struct.char_member: arrives as
		 *   PLUS(PCONV(ICON sym), ICON byteoff)
		 * after the frontend folds ADDROF+struct offset.
		 * The ICON sym has the struct base address.
		 * The byte offset / 2 gives the word offset
		 * within the struct; byte offset % 2 gives the
		 * byte-within-word (0=high, 1=low on big-endian).
		 */
		if (p->n_op == PLUS &&
		    p->n_left->n_op == PCONV &&
		    p->n_left->n_left->n_op == ICON &&
		    p->n_right->n_op == ICON) {
			P1ND *base = p->n_left->n_left;
			struct symtab *sp = base->n_sp;
			long byteoff = (long)glval(p->n_right);
			long woff = byteoff / 2;
			long boff = byteoff % 2;

			if (sp != NULL) {
				printf("\t.word ");
				if (sp->sclass == STATIC &&
				    sp->slevel > 0)
					printf(LABFMT,
					    sp->soffset < 0
					    ? -sp->soffset
					    : sp->soffset);
				else
					printf("%s",
					    getexname(sp));
				if (woff)
					printf("+%ld", woff);
				printf("\n");
				printf("\t.word 0%lo\n", boff);
				return 1;
			}
		}
	}

	/*
	 * PCONV(ICON) for pointer type narrowing in initializers.
	 * Handles (char*)0 used to initialize a non-char pointer field.
	 * The Bourne shell uses #define NIL ((char*)0) as a generic
	 * null pointer, but NAMPTR fields are struct pointers (1 word).
	 * Fold PCONV(ICON 0) to a 1-word zero for non-charptr targets.
	 * (Bug #046)
	 */
	if (p->n_op == PCONV && p->n_left->n_op == ICON &&
	    glval(p->n_left) == 0 && p->n_left->n_sp == NULL &&
	    ISPTR(t) && !needs_classb(t)) {
		printf("\t.word 00\n");
		return 1;
	}

	switch (t) {
	case LONGLONG:
	case ULONGLONG:
		v = (long long)glval(p);
		printf("\t.word %ld\n", (long)((v >> 48) & 0xffff));
		printf("\t.word %ld\n", (long)((v >> 32) & 0xffff));
		printf("\t.word %ld\n", (long)((v >> 16) & 0xffff));
		printf("\t.word %ld\n", (long)(v & 0xffff));
		return 1;
	case LONG:
	case ULONG:
		lv = (long)glval(p);
		printf("\t.word %ld\n", (lv >> 16) & 0xffff);
		printf("\t.word %ld\n", lv & 0xffff);
		return 1;
	case FLOAT:
	case DOUBLE:
	case LDOUBLE:
		{
			/*
			 * ND-100 48-bit FP: 3 words in memory.
			 * softfloat fp[0] = (T_word << 16) | A_word
			 * softfloat fp[1] = (D_word << 16)
			 */
			int nbits;
			uint32_t *ufp;
			uint16_t t_w, a_w, d_w;

			ufp = soft_toush(p->n_scon, t, &nbits);
			t_w = (ufp[0] >> 16) & 0xFFFF;
			a_w = ufp[0] & 0xFFFF;
			d_w = (ufp[1] >> 16) & 0xFFFF;
			printf("\t.word 0%o\n", t_w);
			printf("\t.word 0%o\n", a_w);
			printf("\t.word 0%o\n", d_w);
		}
		return 1;
	case CHAR:
	case UCHAR:
		/* Packed: 2 chars per word on ND100.
		 * Emit .byte so assembler packs them. */
		printf("\t.byte %ld\n", (long)(glval(p) & 0xff));
		return 1;
	default:
		/* INT, UINT, SHORT, USHORT, pointers:
		 * generic inval() emits the correct .word directive. */
		return 0;
	}
}

/* make a name look like an external name in the local machine */
char *
exname(char *p)
{
#define NCHNAM	256
	static char text[NCHNAM+1];
	int i;

	if (p == NULL)
		return "";

	text[0] = '_';
	for (i=1; *p && i<NCHNAM; ++i)
		text[i] = *p++;

	text[i] = '\0';
	text[NCHNAM] = '\0';  /* truncate */

	return (text);
}

/*
 * map types which are not defined on the local machine
 */
TWORD
ctype(TWORD type)
{
	switch (BTYPE(type)) {
	case LONGLONG:
		MODTYPE(type,LONG);
		break;

	case ULONGLONG:
		MODTYPE(type,ULONG);
		break;
	case SHORT:
		MODTYPE(type,INT);
		break;
	case USHORT:
		MODTYPE(type,UNSIGNED);
		break;
	}
	return (type);
}

void
calldec(P1ND *p, P1ND *q) 
{
}

void
extdec(struct symtab *q)
{
}

#if 0
/* make a common declaration for id, if reasonable */
void
commdec(struct symtab *q)
{
	int off;

	off = tsize(q->stype, q->sdf, q->ssue);
	off = (off+(SZCHAR-1))/SZCHAR;
	printf("	.comm %s,0%o\n", exname(q->soname), off);
}

/* make a local common declaration for id, if reasonable */
void
lcommdec(struct symtab *q)
{
	int off;

	off = tsize(q->stype, q->sdf, q->ssue);
	off = (off+(SZCHAR-1))/SZCHAR;
	if (q->slevel == 0)
		printf("	.lcomm %s,0%o\n", exname(q->soname), off);
	else
		printf("	.lcomm " LABFMT ",0%o\n", q->soffset, off);
}

/*
 * print a (non-prog) label.
 */
void
deflab1(int label)
{
	printf(LABFMT ":\n", label);
}
#endif

/*
 * Give target the opportunity of handling pragmas.
 */
int
mypragma(char *str)
{
	return 0;
}

/*
 * Called when a identifier has been declared, to give target last word.
 */
void
fixdef(struct symtab *sp)
{
}

void
pass1_lastchance(struct interpass *ip)
{
}
