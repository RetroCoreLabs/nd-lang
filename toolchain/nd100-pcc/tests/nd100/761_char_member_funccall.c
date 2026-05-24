/*
 * Test 761: assign function return (int) to char struct member.
 * Bug #112: DORIGHT + charptr UMUL on ASSIGN LHS crashes gencode
 * with "lop != (O)REG".
 *
 * The pattern struct.char_member = func() triggers DORIGHT because
 * the function call has side effects.  DORIGHT pre-computes the
 * charptr address to an OREG temp, creating UMUL(OREG charptr)
 * on the ASSIGN LHS which gencode cannot handle.
 */

struct sgttyb {
	char sg_ispeed;
	char sg_ospeed;
	char sg_erase;
	char sg_kill;
	int sg_flags;
};

struct sgttyb tmode;

int get_speed(n)
int n;
{
	return n + 3;
}

/* global struct, first char member */
test_global_first()
{
	tmode.sg_ispeed = get_speed(10);
}

/* global struct, second char member (non-zero byte offset) */
test_global_second()
{
	tmode.sg_ospeed = get_speed(20);
}

/* through struct pointer */
test_ptr(tp)
struct sgttyb *tp;
{
	tp->sg_ispeed = get_speed(30);
}

/* multiple assignments in same function */
test_multi()
{
	tmode.sg_ispeed = get_speed(1);
	tmode.sg_ospeed = get_speed(2);
	tmode.sg_erase = get_speed(3);
	tmode.sg_kill = get_speed(4);
}

main()
{
	struct sgttyb local;

	test_global_first();
	if (tmode.sg_ispeed != 13)
		return 1;

	test_global_second();
	if (tmode.sg_ospeed != 23)
		return 2;

	test_ptr(&tmode);
	if (tmode.sg_ispeed != 33)
		return 3;

	test_multi();
	if (tmode.sg_ispeed != 4)
		return 4;
	if (tmode.sg_ospeed != 5)
		return 5;
	if (tmode.sg_erase != 6)
		return 6;
	if (tmode.sg_kill != 7)
		return 7;

	/* through pointer to local struct */
	test_ptr(&local);
	if (local.sg_ispeed != 33)
		return 8;

	return 21;
}
