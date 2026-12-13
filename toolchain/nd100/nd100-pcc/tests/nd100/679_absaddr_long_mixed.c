/* Bug #108 regression: mixed int/long/char members at absolute
 * address. Verifies that long stores don't corrupt adjacent
 * int/char member addresses, and vice versa.
 */

struct mixed {
	int a;
	long b;
	int c;
	long d;
	int e;
	int f;
	long g;
};

#define mx (*(struct mixed *)044000)

int
test_mixed_store()
{
	mx.a = 1;
	mx.b = 2;
	mx.c = 3;
	mx.d = 4;
	mx.e = 5;
	mx.f = 6;
	mx.g = 7;
	return 0;
}

int
test_mixed_load()
{
	int x;
	long y;

	x = mx.a;
	y = mx.b;
	x = mx.c;
	y = mx.d;
	x = mx.e;
	x = mx.f;
	y = mx.g;
	return 0;
}

main()
{
	return 0;
}
