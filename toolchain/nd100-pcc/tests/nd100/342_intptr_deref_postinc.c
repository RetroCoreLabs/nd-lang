/*
 * Bug report: unsigned int *adx; cnputc(*adx++) fails
 * but cnputc(*adx); adx++; works.
 *
 * Post-increment dereference on unsigned int pointer.
 * Tests both failing pattern and working workaround.
 */

int output[8];
int outpos;

void cnputc(c)
int c;
{
	output[outpos] = c;
	outpos = outpos + 1;
}

void test_postinc(adx, n)
unsigned int *adx;
int n;
{
	int i;
	for (i = 0; i < n; i++)
		cnputc(*adx++);
}

void test_separate(adx, n)
unsigned int *adx;
int n;
{
	int i;
	for (i = 0; i < n; i++) {
		cnputc(*adx);
		adx++;
	}
}

int main()
{
	unsigned int data[5];
	data[0] = 10;
	data[1] = 20;
	data[2] = 30;
	data[3] = 40;
	data[4] = 50;

	/* test post-increment pattern */
	outpos = 0;
	test_postinc(data, 5);
	if (outpos != 5) return 1;
	if (output[0] != 10) return 2;
	if (output[1] != 20) return 3;
	if (output[2] != 30) return 4;
	if (output[3] != 40) return 5;
	if (output[4] != 50) return 6;

	/* test separate deref+inc (should always work) */
	outpos = 0;
	test_separate(data, 5);
	if (outpos != 5) return 7;
	if (output[0] != 10) return 8;
	if (output[1] != 20) return 9;

	return 0;
}
