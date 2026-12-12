char *cp = 0;
char *names[] = { 0, "hello", 0 };

int main()
{
	int r;

	r = 0;
	if (cp != 0)
		r = 1;
	if (names[0] != 0)
		r = r + 2;
	return r;
}
