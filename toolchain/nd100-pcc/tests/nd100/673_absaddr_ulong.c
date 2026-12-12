/* Bug #108 regression: unsigned long at absolute address.
 * TULONG uses the same adrput code path as TLONG.
 * Verify both store and load emit correct addresses.
 */

struct fstab {
	int pad[60];
	unsigned long block_count;
	unsigned long free_count;
	int flags;
};

#define fs (*(struct fstab *)040000)

unsigned long g_blocks;

int
test_ulong_store()
{
	fs.block_count = 100000;
	fs.free_count = 50000;
	fs.flags = 1;
	return 0;
}

int
test_ulong_load()
{
	g_blocks = fs.block_count;
	return 0;
}

int
test_ulong_compare()
{
	if (fs.block_count == 0)
		return 1;
	if (fs.free_count != 0)
		return 2;
	return 0;
}

main()
{
	return 0;
}
