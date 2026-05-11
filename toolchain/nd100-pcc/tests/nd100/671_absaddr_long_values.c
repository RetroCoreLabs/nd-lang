/* Bug #108 regression: long values stored at absolute address.
 * Tests zero, small, large, negative, and max long values.
 * The MSW of these values varies: 0, small positive, 0xFFFF.
 * Ensures the address is not confused with the MSW.
 */

struct longbox {
	int pad[50];
	long val;
};

#define box (*(struct longbox *)020000)

int
test_long_values()
{
	box.val = 0;
	box.val = 1;
	box.val = 65535;
	box.val = 65536;
	box.val = 131072;
	box.val = -1;
	box.val = -32768;
	return 0;
}

main()
{
	return 0;
}
