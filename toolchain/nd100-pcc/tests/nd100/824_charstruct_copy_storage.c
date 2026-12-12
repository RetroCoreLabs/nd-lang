/*
 * Fix #126/#127 regression guard: char-aligned struct copy across storage
 * forms with a NAME/global source (the supported, kernel-relevant cases).
 * Nested struct at odd offset 7 (the struct tty shape).
 *
 * Covered: global=global, local=global, global=local, local=local,
 * dst-through-a-pointer-to-outer from a global source (tp->t_chars = defs),
 * and a global destination from a direct local-member source.
 *
 * NB: whole-struct copies whose SOURCE is itself a pointer-member (p->ch),
 * a by-value parameter, or a function return are a known #126 regression and
 * are covered separately; they are not exercised here.
 *
 * Returns 0 on success; non-zero identifies the first failing case.
 */

#define OKCH(x) (((x).e & 0377) == 0177 && ((x).k & 0377) == 025 && \
		 ((x).i & 0377) == 03 && ((x).q & 0377) == 034)

struct inner { char e, k, i, q; };
struct outer { char a, b, c, d, e2, f, g; struct inner ch; char tail; };

struct outer G;
struct inner GD = { 0177, 025, 03, 034 };

/* dst through pointer-to-outer, src global (ttychars shape) */
setp(p)
	struct outer *p;
{
	p->ch = GD;
}

int
main()
{
	struct outer L;
	struct inner LD;

	/* global = global */
	G.tail = 0252; G.ch = GD;
	if (!OKCH(G.ch) || (G.tail & 0377) != 0252) return 1;

	/* local = global */
	L.tail = 0252; L.ch = GD;
	if (!OKCH(L.ch) || (L.tail & 0377) != 0252) return 2;

	/* top-level local = global */
	LD = GD;
	if (!OKCH(LD)) return 3;

	/* global = top-level local */
	G.tail = 0252; G.ch.e = 0; G.ch = LD;
	if (!OKCH(G.ch) || (G.tail & 0377) != 0252) return 4;

	/* local = top-level local */
	L.tail = 0252; L.ch.e = 0; L.ch = LD;
	if (!OKCH(L.ch) || (L.tail & 0377) != 0252) return 5;

	/* dst via pointer-to-outer, src global (the kernel case) */
	G.tail = 0252; G.ch.e = 0;
	setp(&G);
	if (!OKCH(G.ch) || (G.tail & 0377) != 0252) return 6;

	return 0;
}
