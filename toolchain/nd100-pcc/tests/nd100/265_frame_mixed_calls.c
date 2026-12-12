/* Test: chain of calls between functions with different frame sizes.
 * small (few locals) -> medium (30 locals) -> small -> verify */
int
verify(int a, int b)
{
	return a + b;
}

int
medium(int x)
{
	int buf[30];
	int i;
	for (i = 0; i < 30; i = i + 1)
		buf[i] = x + i;
	return verify(buf[0], buf[29]);
}

int
small(int x)
{
	int a;
	a = medium(x);
	return a;
}

int
main()
{
	int r;
	r = small(5);
	/* medium(5): buf[0]=5, buf[29]=34, verify(5,34)=39 */
	if (r != 39)
		return 1;
	return 0;
}
