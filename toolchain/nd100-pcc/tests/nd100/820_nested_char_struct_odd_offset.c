/*
 * Bug #126: storing a char field that precedes a nested char-struct at an
 * odd char offset clobbers the nested struct's first char.
 *
 * When a struct has leading char members followed by a nested struct whose
 * first member is also char, and the nested struct begins at an odd char
 * offset, the address of the nested struct's char members was truncated to
 * the enclosing word: the odd-byte remainder of the member offset was lost
 * when the word part was folded into the symbol address. So S.ch.e resolved
 * to the same byte as the preceding leading char, and a store to that char
 * corrupted ch.e (and every nested member was off by one char).
 *
 * Chars pack 2 per 16-bit word, so the nested struct legitimately starts in
 * the middle of a word -- the byte index must carry the parity bit.
 *
 * Run-level self-check: returns 0 on success, nonzero on the clobber.
 */

struct inner { char e, k, c3, c4; };

struct s1 { char a, b, c, d, e2, f, g; struct inner ch; } S1; /* ch at offset 7 (odd) */
struct s2 { char a, b;                 struct inner ch; } S2; /* ch at offset 2 (even) */
struct s3 { char a;                    struct inner ch; } S3; /* ch at offset 1 (odd) */

int
main()
{
	/* minimal case: one leading char, then nested 4-char struct */
	S3.ch.e = 010;
	S3.a = 2;
	if ((S3.ch.e & 0377) != 010)
		return 1;

	/* even offset must keep working */
	S2.ch.e = 010;
	S2.b = 2;
	if ((S2.ch.e & 0377) != 010)
		return 2;

	/* real-world shape: struct tty (7 leading chars, nested at odd 7) */
	S1.ch.e = 010;
	S1.g = 2;
	if ((S1.ch.e & 0377) != 010)
		return 3;

	/* all four nested members must be independently addressable */
	S1.ch.e = 1;
	S1.ch.k = 2;
	S1.ch.c3 = 3;
	S1.ch.c4 = 4;
	if ((S1.ch.e & 0377) != 1)
		return 4;
	if ((S1.ch.k & 0377) != 2)
		return 5;
	if ((S1.ch.c3 & 0377) != 3)
		return 6;
	if ((S1.ch.c4 & 0377) != 4)
		return 7;

	/* same access through a pointer (p->ch.e) must also work */
	setp(&S3);
	if ((S3.ch.e & 0377) != 010)
		return 8;
	set1(&S1);
	if ((S1.ch.e & 0377) != 010)
		return 9;

	return 0;
}

setp(p)
	struct s3 *p;
{
	p->ch.e = 010;
	p->a = 2;
}

set1(q)
	struct s1 *q;
{
	q->ch.e = 010;
	q->g = 2;
}
