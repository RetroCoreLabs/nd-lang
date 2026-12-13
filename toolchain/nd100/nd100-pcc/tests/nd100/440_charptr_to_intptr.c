/*
 * NEGATIVE TEST (.compile_fail): a char* -> non-char* pointer cast
 * loses the byte-offset word and is now a hard compile error on
 * ND-100 (no -Wno-error=charptr-cast escape hatch).  This test
 * PASSES when compilation FAILS.  The original runtime body is
 * kept below so the rejected pattern is visible.
 */
/* Cast char* to int*: extracts word address (T register).
 * The byte offset (X register) is dropped. The word address
 * points to the word containing the byte -- always correct
 * for word-aligned struct/int access.
 */
struct thing { int value; int flags; };
struct thing g_thing;

int test_cast_charptr_to_structptr()
{
	char *cp;
	struct thing *sp;

	g_thing.value = 42;
	g_thing.flags = 99;

	cp = (char *)&g_thing;
	sp = (struct thing *)cp;

	if (sp->value != 42) return 1;
	if (sp->flags != 99) return 2;
	return 0;
}

int test_cast_charptr_to_intptr()
{
	char *cp;
	int *ip;
	int arr[3];

	arr[0] = 10;
	arr[1] = 20;
	arr[2] = 30;

	cp = (char *)arr;
	ip = (int *)cp;

	if (ip[0] != 10) return 3;
	if (ip[1] != 20) return 4;
	if (ip[2] != 30) return 5;
	return 0;
}

int test_cblock_pattern()
{
	struct cblock { int c_next; char *c_cf; };
	struct cblock cb;
	int *wp;

	cb.c_next = 0;
	cb.c_cf = (char *)&g_thing;

	wp = (int *)cb.c_cf;
	if (*wp != 42) return 6;
	return 0;
}

main()
{
	int r;
	r = test_cast_charptr_to_structptr();
	if (r) return r;
	r = test_cast_charptr_to_intptr();
	if (r) return r;
	r = test_cblock_pattern();
	if (r) return r;
	return 0;
}
