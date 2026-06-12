/*
 * NEGATIVE TEST (.compile_fail): a char* -> non-char* pointer cast
 * loses the byte-offset word and is now a hard compile error on
 * ND-100 (no -Wno-error=charptr-cast escape hatch).  This test
 * PASSES when compilation FAILS.  The original runtime body is
 * kept below so the rejected pattern is visible.
 */
/* Bug 047: int* passed to char* param pushes 1 word instead of 2.
 * K&R function definitions do NOT create prototypes in PCC, so the
 * caller has no type info and pushes int* as 1 word. char* needs 2.
 * This is a C language limitation (not a compiler bug): without a
 * prototype, default argument promotions apply and pointer sizes
 * are not adjusted.
 * KNOWN FAILURE: .rc=1 documents the limitation. Fix: use explicit
 * (char*) cast at call site, or add a prototype declaration.
 * See test 443 for the correct workaround.
 */

my_bcopy(s, d, len) char *s, *d; unsigned len; {
	int *sp, *dp, n;
	sp = (int *)s;
	dp = (int *)d;
	n = len >> 1;
	while (n-- > 0)
		*dp++ = *sp++;
}

static int src[4];
static int dst[4];

main()
{
	src[0] = 100;
	src[1] = 200;
	dst[0] = 0;
	dst[1] = 0;

	my_bcopy(src, dst, 4);

	if (dst[0] != 100) return 1;
	if (dst[1] != 200) return 2;
	return 0;
}
