/* Bug #108 regression: long-to-long assignment between absolute
 * address struct members. Both source and destination addresses
 * must be correct. Tests member-to-member, member-to-global,
 * global-to-member patterns.
 */

struct pair {
	int pad[30];
	long src_off;
	long dst_off;
};

#define p1 (*(struct pair *)020000)
#define p2 (*(struct pair *)022000)

long g_long;

int
test_member_to_member()
{
	p1.dst_off = p1.src_off;
	return 0;
}

int
test_cross_struct()
{
	p2.dst_off = p1.src_off;
	return 0;
}

int
test_member_to_global()
{
	g_long = p1.src_off;
	return 0;
}

int
test_global_to_member()
{
	p1.dst_off = g_long;
	return 0;
}

main()
{
	return 0;
}
