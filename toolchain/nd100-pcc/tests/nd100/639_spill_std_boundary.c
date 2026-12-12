/*
 * Test 639: Verify std at spill _ovf boundary doesn't overflow.
 *
 * Bug: .comm size didn't account for std/ldd double-word stores.
 * std at adj=overflow-1 stored D to _ovf+overflow (out of bounds).
 * Fix: overflow += 1 in prologue.
 *
 * This test has enough locals to trigger spill with a long variable
 * near the boundary. Verifies the long stores and loads correctly.
 */

int printf();

int dummy(x) int x; { return x; }

int
spill_fn(buf, n)
	int *buf;
	int n;
{
	int a[130];
	long result;
	int i;

	i = 0;
	while (i < 130) {
		a[i] = buf[i] + n;
		i = i + 1;
	}

	result = 65536;

	i = dummy(a[0] + a[129]);

	if (result != 65536)
		return 1;
	if (a[0] != buf[0] + n)
		return 2;
	if (a[129] != buf[129] + n)
		return 3;

	return 0;
}

int data[130];

main()
{
	int i;

	i = 0;
	while (i < 130) {
		data[i] = i;
		i = i + 1;
	}

	return spill_fn(data, 1);
}
