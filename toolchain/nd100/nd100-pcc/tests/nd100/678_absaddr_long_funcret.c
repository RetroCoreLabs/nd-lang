/* Bug #108 regression: store function return value (long) to
 * absolute address struct member. The function call returns
 * long in AD, then STD stores to the member address.
 */

struct state {
	int pad[70];
	long position;
	long size;
	int mode;
};

#define st (*(struct state *)035000)

long compute_pos();
long get_size();

long
compute_pos(base, off)
	int base;
	int off;
{
	return (long)base + (long)off;
}

long
get_size()
{
	return 1024;
}

int
test_funcret_store()
{
	st.position = compute_pos(100, 50);
	st.size = get_size();
	st.mode = 3;
	return 0;
}

main()
{
	return 0;
}
