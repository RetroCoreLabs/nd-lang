/* Bug 027: complex array index on LHS writes to wrong address.
 * data[base/2 + 3 + k] = name[k] writes to wrong location when
 * the index expression involves division + addition + loop var.
 * Temp variable workaround produces correct code.
 */

static int data[100];
static int name[10];

test_direct(base, len)
	int base, len;
{
	int k;
	for (k = 0; k < len; k++) {
		data[base / 2 + 3 + k] = name[k];
	}
}

test_temp(base, len)
	int base, len;
{
	int k, idx;
	for (k = 0; k < len; k++) {
		idx = base / 2 + 3 + k;
		data[idx] = name[k];
	}
}

main()
{
	int i;

	name[0] = 100;
	name[1] = 200;
	name[2] = 300;

	for (i = 0; i < 100; i++) data[i] = 0;

	test_temp(100, 3);
	if (data[53] != 100) return 1;
	if (data[54] != 200) return 2;
	if (data[55] != 300) return 3;

	for (i = 0; i < 100; i++) data[i] = 0;

	test_direct(100, 3);
	if (data[53] != 100) return 4;
	if (data[54] != 200) return 5;
	if (data[55] != 300) return 6;

	return 0;
}
