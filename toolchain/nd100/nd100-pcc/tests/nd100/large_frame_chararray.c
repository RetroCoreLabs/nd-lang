char *foo();

int main()
{
	char buf[240];

	if (foo(buf) == 0)
		return 1;
	return 0;
}

char *foo(p)
char *p;
{
	return p;
}
