/* Bug #108 regression: long LOAD from absolute address (LDD).
 * The OPLTYPE (ZH) for loading a long from SNAME may use
 * adrput for the address. Verify correct address emission.
 */

struct data {
	int pad[80];
	long offset;
	int count;
};

#define d (*(struct data *)030000)

long g_result;

int
test_long_load()
{
	long x;

	x = d.offset;
	g_result = x;
	return 0;
}

int
test_long_load_arith()
{
	long x;
	int c;

	x = d.offset;
	c = d.count;
	g_result = x + (long)c;
	return 0;
}

main()
{
	return 0;
}
