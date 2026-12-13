/* sizeof audit: pointer types
 * int* = 1 word = 2 bytes.  char* = 2 words = 4 bytes.
 */
int
main()
{
	int *ip;
	char *cp;
	long *lp;
	short *sp;

	if (sizeof(ip) != 2) return 1;   /* int* = 1 word = 2 bytes */
	if (sizeof(cp) != 4) return 2;   /* char* = 2 words = 4 bytes */
	if (sizeof(lp) != 2) return 3;   /* long* = 1 word = 2 bytes */
	if (sizeof(sp) != 2) return 4;   /* short* = 1 word = 2 bytes */

	/* pointer to pointer */
	if (sizeof(int *) != 2) return 5;
	if (sizeof(char *) != 4) return 6;
	if (sizeof(long *) != 2) return 7;

	return 0;
}
