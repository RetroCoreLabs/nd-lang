/* Test: small frame (few locals, NNN=MIN_NNN=62) */
int
small_frame()
{
	int a, b;
	a = 10;
	b = 20;
	return a + b;
}

int
main()
{
	int r;
	r = small_frame();
	if (r != 30)
		return 1;
	return 0;
}
