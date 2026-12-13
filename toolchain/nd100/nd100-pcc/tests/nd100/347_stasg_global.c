/* Test: STASG struct assignment (global = local) */
/* Reproducer: dump/restor struct copy patterns */

struct big {
	int a;
	int b[5];
	int c;
};

struct big global;

int test()
{
	struct big local;
	local.a = 42;
	local.b[0] = 100;
	local.b[4] = 200;
	local.c = 99;
	global = local;
	return global.a + global.b[0] + global.b[4] + global.c;
}

int main()
{
	int r;
	r = test();
	/* 42 + 100 + 200 + 99 = 441 */
	if (r != 441) return 1;
	return 0;
}
