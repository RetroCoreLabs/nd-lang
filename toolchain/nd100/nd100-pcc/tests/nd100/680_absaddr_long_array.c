/* Bug #108 regression: array of longs at absolute address.
 * Indexed access to long array members uses OREG or computed
 * addresses. Verify each element gets the correct address.
 */

struct table {
	int header;
	long entries[5];
	int trailer;
};

#define tbl (*(struct table *)050000)

int
test_array_const_idx()
{
	tbl.header = 0x42;
	tbl.entries[0] = 100;
	tbl.entries[1] = 200;
	tbl.entries[2] = 300;
	tbl.entries[3] = 400;
	tbl.entries[4] = 500;
	tbl.trailer = 0x99;
	return 0;
}

long g_sum;

int
test_array_load()
{
	g_sum = tbl.entries[0] + tbl.entries[4];
	return 0;
}

main()
{
	return 0;
}
