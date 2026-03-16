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
