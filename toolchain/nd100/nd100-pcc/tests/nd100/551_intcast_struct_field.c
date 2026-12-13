struct cblock {
	int	c_next;
	char	c_info[30];
};

int
main()
{
	struct cblock cb;
	int a0, a1, a5, a15;

	cb.c_next = 0;
	cb.c_info[0] = 'A';

	a0 = (int)&cb.c_info[0];
	a1 = (int)&cb.c_info[1];
	a5 = (int)&cb.c_info[5];
	a15 = (int)&cb.c_info[15];

	if (a1 - a0 != 1) return 1;
	if (a5 - a0 != 5) return 2;
	if (a15 - a0 != 15) return 3;
	if (a15 - a5 != 10) return 4;

	return 21;
}
