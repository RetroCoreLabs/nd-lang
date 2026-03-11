struct example {
	int x;
	char *cp;
};

char *
get_cp(p)
struct example *p;
{
	return p->cp;
}

int main()
{
	struct example s;

	s.x = 99;
	s.cp = 0;

	if (get_cp(&s) == 0)
		return 42;
	return 1;
}
