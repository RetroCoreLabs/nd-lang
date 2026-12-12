/* Bug #108 regression: long in nested struct at absolute address.
 * The struct offset computation goes through multiple PLUS/ICON
 * nodes. Verify the final folded address is correct.
 */

struct inner {
	int x;
	long offset;
	int y;
};

struct middle {
	int pad[30];
	struct inner sub;
};

struct outer {
	int header[20];
	struct middle mid;
};

#define obj (*(struct outer *)050000)

long g_val;

int
test_nested_store()
{
	obj.mid.sub.offset = 99999;
	obj.mid.sub.x = 42;
	obj.mid.sub.y = 7;
	return 0;
}

int
test_nested_load()
{
	g_val = obj.mid.sub.offset;
	return 0;
}

main()
{
	return 0;
}
