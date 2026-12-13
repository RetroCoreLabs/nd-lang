foo(s)
char *s;
{
	if (s == 0)
		return 42;
	return 1;
}

int main()
{
	return foo((char *)0);
}
