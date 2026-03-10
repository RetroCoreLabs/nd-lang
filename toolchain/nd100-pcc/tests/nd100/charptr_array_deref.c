char buf0[4];
char buf1[4];
char *args[3];

bar(pp)
char *pp[];
{
	return pp[1][0];
}

setup()
{
	buf0[0] = 72;
	buf0[1] = 0;
	buf1[0] = 42;
	buf1[1] = 0;

	args[0] = buf0;
	args[1] = buf1;
	args[2] = 0;
}

int main()
{
	setup();
	return bar(args);
}
