int
mixed(int a, char *s, int b)
{
	return a + *s + b;
}

int
main()
{
	return mixed(10, "A", 20);
}
