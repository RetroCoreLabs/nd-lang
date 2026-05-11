/* Bug #108 regression: store then load long at absolute address.
 * Ensures both STD (store) and LDD (load) use the same address.
 * If the store goes to address 0 and the load goes to the correct
 * address, the read-back returns stale data.
 */

struct slot {
	int pad[40];
	long value;
	int tag;
};

#define s (*(struct slot *)025000)

long g_copy;

int
test_store_load()
{
	s.value = 77777;
	s.tag = 99;
	g_copy = s.value;
	return 0;
}

int
test_modify()
{
	long tmp;

	tmp = s.value;
	tmp = tmp + 1;
	s.value = tmp;
	return 0;
}

main()
{
	return 0;
}
