/*
 * NEGATIVE TEST (.compile_fail): a char* -> non-char* pointer cast
 * loses the byte-offset word and is now a hard compile error on
 * ND-100 (no -Wno-error=charptr-cast escape hatch).  This test
 * PASSES when compilation FAILS.  The original runtime body is
 * kept below so the rejected pattern is visible.
 */
/* char* to int* cast warning test.
 * On ND100, char* is 2 words (T,X) and int* is 1 word.
 * Casting drops the byte offset (X register).
 * Compiler should warn. This test just verifies compilation.
 */
char *cp;
int *ip;
test()
{
	ip = (int *)cp;
}
main()
{
	return 0;
}
