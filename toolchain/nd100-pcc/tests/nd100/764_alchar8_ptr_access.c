/* Test 764: ALCHAR=8 struct member access through pointers.
 * Tests packed char struct member read/write via struct pointers.
 */

struct sgttyb { char a; char b; char c; char d; int flags; };

struct sgttyb g;

set_via_ptr(tp, va, vb, vc, vd, vf)
struct sgttyb *tp;
int va, vb, vc, vd, vf;
{
	tp->a = va;
	tp->b = vb;
	tp->c = vc;
	tp->d = vd;
	tp->flags = vf;
}

int check_via_ptr(tp, va, vb, vc, vd, vf)
struct sgttyb *tp;
int va, vb, vc, vd, vf;
{
	if (tp->a != va) return 1;
	if (tp->b != vb) return 2;
	if (tp->c != vc) return 3;
	if (tp->d != vd) return 4;
	if (tp->flags != vf) return 5;
	return 0;
}

main()
{
	struct sgttyb local;
	int r;

	set_via_ptr(&g, 11, 22, 33, 44, 5555);
	r = check_via_ptr(&g, 11, 22, 33, 44, 5555);
	if (r) return r;

	set_via_ptr(&local, 55, 66, 77, 88, 9999);
	r = check_via_ptr(&local, 55, 66, 77, 88, 9999);
	if (r) return r + 5;

	set_via_ptr(&g, 0, 0, 0, 0, 0);
	r = check_via_ptr(&g, 0, 0, 0, 0, 0);
	if (r) return r + 10;

	set_via_ptr(&g, 255, 255, 255, 255, 32767);
	r = check_via_ptr(&g, 255, 255, 255, 255, 32767);
	if (r) return r + 15;

	return 21;
}
