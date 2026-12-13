/* Regression: struct ptr return + member access */
/* After Bug #104 fix, ip->member may read wrong value */
/* if mycallspec rtp change affects struct ptr returns. */

struct thing {
	int padding[10];
	int value;
	int flags;
};

struct thing g_thing;

struct thing *get_thing()
{
	return &g_thing;
}

main()
{
	struct thing *tp;

	g_thing.value = 42;
	g_thing.flags = 99;

	tp = get_thing();
	if (tp->value != 42)
		return 1;
	if (tp->flags != 99)
		return 2;
	return 0;
}
