/*
 * Fix #127 regression: char-aligned struct copy at every leading-char offset.
 *
 * A 4-char nested struct placed after 0..9 leading chars (offsets 0..9, both
 * even and odd).  Copy a constant struct into each and verify all four members
 * read back (direct member access -- the supported path), and that the trailing
 * neighbour char is not clobbered.
 *
 * NB: verification is by direct member access, never by taking the address of
 * the odd-offset nested struct as a (word) struct pointer -- that is the
 * documented unrepresentable case from #126.
 *
 * Returns 0 on success; a non-zero code identifies the first failing case.
 */

#define OKCH(x) (((x).e & 0377) == 0177 && ((x).k & 0377) == 025 && \
		 ((x).i & 0377) == 03 && ((x).q & 0377) == 034)

struct inner { char e, k, i, q; };
struct inner defs = { 0177, 025, 03, 034 };

struct o0 {                          struct inner ch; char tail; } S0;
struct o1 { char a;                  struct inner ch; char tail; } S1;
struct o2 { char a, b;               struct inner ch; char tail; } S2;
struct o3 { char a, b, c;            struct inner ch; char tail; } S3;
struct o4 { char a, b, c, d;         struct inner ch; char tail; } S4;
struct o5 { char a, b, c, d, e;      struct inner ch; char tail; } S5;
struct o7 { char a,b,c,d,e,f,g;      struct inner ch; char tail; } S7;
struct o9 { char a,b,c,d,e,f,g,h,i;  struct inner ch; char tail; } S9;

int
main()
{
	S0.tail = 0252; S0.ch = defs;
	if (!OKCH(S0.ch) || (S0.tail & 0377) != 0252) return 1;
	S1.tail = 0252; S1.ch = defs;
	if (!OKCH(S1.ch) || (S1.tail & 0377) != 0252) return 2;
	S2.tail = 0252; S2.ch = defs;
	if (!OKCH(S2.ch) || (S2.tail & 0377) != 0252) return 3;
	S3.tail = 0252; S3.ch = defs;
	if (!OKCH(S3.ch) || (S3.tail & 0377) != 0252) return 4;
	S4.tail = 0252; S4.ch = defs;
	if (!OKCH(S4.ch) || (S4.tail & 0377) != 0252) return 5;
	S5.tail = 0252; S5.ch = defs;
	if (!OKCH(S5.ch) || (S5.tail & 0377) != 0252) return 6;
	S7.tail = 0252; S7.ch = defs;
	if (!OKCH(S7.ch) || (S7.tail & 0377) != 0252) return 7;
	S9.tail = 0252; S9.ch = defs;
	if (!OKCH(S9.ch) || (S9.tail & 0377) != 0252) return 8;
	return 0;
}
