/* Casting between char* (2 words) and int* (1 word).
 * int* to char* is safe (adds X=0). char* to int* is lossy.
 * Tests the safe direction.
 */
int arr[4];

main()
{
	char *cp;
	int *ip;

	ip = arr;
	ip[0] = 100;
	ip[1] = 200;
	ip[2] = 300;

	cp = (char *)ip;
	ip = (int *)cp;

	if (ip[0] != 100) return 1;
	if (ip[1] != 200) return 2;
	if (ip[2] != 300) return 3;
	return 0;
}
