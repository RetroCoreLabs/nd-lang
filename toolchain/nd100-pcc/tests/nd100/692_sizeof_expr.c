/* sizeof audit: sizeof on expressions and variables */
int gi;
long gl;
char gc;

int
main()
{
	int li;
	long ll;
	char lc;
	int arr[5];
	char carr[8];

	/* sizeof variable == sizeof type */
	if (sizeof(gi) != sizeof(int)) return 1;
	if (sizeof(gl) != sizeof(long)) return 2;
	if (sizeof(gc) != sizeof(char)) return 3;
	if (sizeof(li) != sizeof(int)) return 4;
	if (sizeof(ll) != sizeof(long)) return 5;
	if (sizeof(lc) != sizeof(char)) return 6;

	/* sizeof array variable */
	if (sizeof(arr) != 10) return 7;    /* 5 * 2 = 10 */
	if (sizeof(carr) != 8) return 8;    /* 8 * 1 = 8 */

	/* sizeof arithmetic expression - type of result */
	if (sizeof(li + 1) != 2) return 9;  /* int expr -> 2 bytes */
	if (sizeof(ll + 1) != 4) return 10; /* long expr -> 4 bytes */

	return 0;
}
