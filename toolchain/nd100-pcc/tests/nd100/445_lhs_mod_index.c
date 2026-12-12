/* Bug 027 variant: MOD in LHS array index.
 * data[k % 10] = val should work correctly.
 */
static int data[20];

fill(n) int n; {
	int k;
	for (k = 0; k < n; k++)
		data[k % 10] = k + 1;
}

main()
{
	int i;
	for (i = 0; i < 20; i++) data[i] = 0;

	fill(15);

	if (data[0] != 11) return 1;
	if (data[4] != 15) return 2;
	if (data[5] != 6) return 3;
	if (data[9] != 10) return 4;
	return 0;
}
