/*
 * NEGATIVE TEST (.compile_fail): a char* -> non-char* pointer cast
 * loses the byte-offset word and is now a hard compile error on
 * ND-100 (no -Wno-error=charptr-cast escape hatch).  This test
 * PASSES when compilation FAILS.  The original runtime body is
 * kept below so the rejected pattern is visible.
 */
/* Bug 047 control: explicit (char*) cast at call site works correctly.
 * This is the workaround the kernel team uses. Verifies it still works.
 */

my_copy(s, d, len) char *s, *d; int len; {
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

	my_copy((char *)src, (char *)dst, 4);

	if (dst[0] != 100) return 1;
	if (dst[1] != 200) return 2;
	return 0;
}
