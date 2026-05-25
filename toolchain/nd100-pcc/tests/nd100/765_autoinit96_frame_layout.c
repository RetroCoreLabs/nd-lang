/* Test 765: AUTOINIT=96 frame layout validation.
 * Verifies that the 6-word reserved area below B works
 * correctly for functions with various local counts.
 *
 * Tests:
 *  - Function with no locals (MIN_NNN dominates)
 *  - Function with int locals (first at B-7)
 *  - Function with long locals (2-word, no overlap with reserved)
 *  - Function with charptr locals (2-word, no overlap)
 *  - Function calls with 6-word args (char* + int* + int + char*)
 *  - Nested calls preserving frame chain
 */

int g_result;

no_locals()
{
	return 42;
}

int_locals()
{
	int a, b, c;
	a = 100;
	b = 200;
	c = 300;
	return a + b + c;
}

long_local()
{
	long x;
	x = 12345;
	return (int)x;
}

charptr_local(buf)
char *buf;
{
	char *p;
	p = buf;
	return *p;
}

mixed_args(path, wbuf, nbytes, name)
char *path;
int *wbuf;
int nbytes;
char *name;
{
	g_result = wbuf[0] + nbytes;
}

int pa[2];

nested_call()
{
	int x;
	x = int_locals();
	return x;
}

main()
{
	int data[4];
	int stk[2];
	char *cp;

	if (no_locals() != 42) return 1;
	if (int_locals() != 600) return 2;
	if (long_local() != 12345) return 3;

	data[0] = 0x4142;
	cp = (char *)data;
	if (charptr_local(cp) != 0x41) return 4;

	pa[0] = 500;
	mixed_args("test", pa, 7, "name");
	if (g_result != 507) return 5;

	stk[0] = 800;
	mixed_args("t2", stk, 3, "n2");
	if (g_result != 803) return 6;

	if (nested_call() != 600) return 7;

	return 21;
}
