/* Test 766: ALCHAR=8 + Bug #112 combined test.
 * Assigns function returns to packed char struct members.
 * Validates that Bug #112 fix works with packed structs.
 */

struct sgttyb { char a; char b; char c; char d; int flags; };

struct sgttyb g;

int get_val(n) int n; { return n + 5; }

/* Function return to global struct char member */
test_global()
{
	g.a = get_val(1);
	g.b = get_val(2);
	g.c = get_val(3);
	g.d = get_val(4);
	g.flags = get_val(100);
}

/* Function return to struct pointer char member */
test_ptr(tp) struct sgttyb *tp;
{
	tp->a = get_val(10);
	tp->b = get_val(20);
	tp->c = get_val(30);
	tp->d = get_val(40);
	tp->flags = get_val(200);
}

main()
{
	struct sgttyb local;

	test_global();
	if (g.a != 6) return 1;
	if (g.b != 7) return 2;
	if (g.c != 8) return 3;
	if (g.d != 9) return 4;
	if (g.flags != 105) return 5;

	test_ptr(&local);
	if (local.a != 15) return 6;
	if (local.b != 25) return 7;
	if (local.c != 35) return 8;
	if (local.d != 45) return 9;
	if (local.flags != 205) return 10;

	test_ptr(&g);
	if (g.a != 15) return 11;
	if (g.b != 25) return 12;

	return 21;
}
