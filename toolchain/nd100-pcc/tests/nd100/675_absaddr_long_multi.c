/* Bug #108 regression: multiple long members in struct at
 * absolute address. Tests that each long gets the correct
 * address, not shifted or shared.
 */

struct multi {
	int flags;
	long offset1;
	long offset2;
	long offset3;
	int count;
	long total;
};

#define m (*(struct multi *)060000)

int
test_multi_store()
{
	m.flags = 1;
	m.offset1 = 10000;
	m.offset2 = 20000;
	m.offset3 = 30000;
	m.count = 5;
	m.total = 60000;
	return 0;
}

int
test_multi_load()
{
	long a, b, c, d;

	a = m.offset1;
	b = m.offset2;
	c = m.offset3;
	d = m.total;
	return 0;
}

main()
{
	return 0;
}
