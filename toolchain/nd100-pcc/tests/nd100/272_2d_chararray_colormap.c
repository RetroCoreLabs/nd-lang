/* Test: 2D char array with computed index - COLORMAP (Fix #77) */
/* From crypt.c setkey() - b[0][j+1] = a[j] causes register exhaustion */
/* Uses local arrays to avoid global char word-vs-byte inconsistency */

int
main()
{
	char a[4];
	char b[2][4];
	int j;

	a[0] = 'X';
	a[1] = 'Y';
	for (j = 0; j < 2; j++)
		b[0][j + 1] = a[j];
	if (b[0][1] != 'X')
		return 1;
	if (b[0][2] != 'Y')
		return 2;
	return 0;
}
