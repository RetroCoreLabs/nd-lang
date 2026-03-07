struct rec {
	char name[6];
	int code;
};

static int
get_code(r)
	struct rec r;
{
	return r.code;
}

int
main()
{
	struct rec r;
	r.name[0] = 65;
	r.name[1] = 66;
	r.name[2] = 0;
	r.code = 42;
	if (get_code(r) != 42)
		return 1;
	if (r.name[0] != 65)
		return 2;
	if (r.name[1] != 66)
		return 3;
	return 0;
}
