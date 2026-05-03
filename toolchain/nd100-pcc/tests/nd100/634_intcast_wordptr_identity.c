/* Regression guard: (int)wordptr MUST return word address. */
/* Changing this breaks hundreds of kernel (int)ptr sites. */
/* If this test fails, the SCONV TPOINT->TINT template was */
/* modified to emit sha zin 01 -- REVERT IMMEDIATELY. */

int g_val;
int g_arr[10];

struct s { int x; int y; };
struct s g_s;

int check_int_ptr()
{
	int *p;
	int a, b;

	p = &g_val;
	a = (int)p;
	b = (int)&g_val;
	if (a != b)
		return 1;
	return 0;
}

int check_array_ptr()
{
	int *p;
	int *q;
	int diff;

	p = &g_arr[0];
	q = &g_arr[5];
	diff = (int)q - (int)p;
	/* word address diff = 5 (NOT 10) */
	if (diff != 5)
		return 2;
	return 0;
}

int check_struct_ptr()
{
	struct s *p;
	int addr;

	p = &g_s;
	addr = (int)p;
	/* (int) of struct ptr = word address (same bits, no multiply) */
	/* verify round-trip: cast back must give same pointer */
	if ((struct s *)addr != p)
		return 3;
	return 0;
}

int check_funcptr()
{
	int (*fp)();
	int a;

	fp = check_int_ptr;
	a = (int)fp;
	/* round-trip: (int)funcptr then back must work */
	if ((int (*)())a != fp)
		return 4;
	return 0;
}

main()
{
	int r;

	r = check_int_ptr();
	if (r) return r;
	r = check_array_ptr();
	if (r) return r;
	r = check_struct_ptr();
	if (r) return r;
	r = check_funcptr();
	if (r) return r;
	return 0;
}
