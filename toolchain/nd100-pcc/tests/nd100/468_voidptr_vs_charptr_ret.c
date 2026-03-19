int save_t, save_x, save_a;

char *ret_charptr()
{
	static int buf[4];
	return (char *)&buf[2];
}

main()
{
	char *p;
	int waddr;

	p = ret_charptr();
	waddr = (int)p;

	if (waddr == 0) return 1;
	if (p == 0) return 2;

	p = (char *)0;
	if (p != 0) return 3;

	return 0;
}
