/* Bug 022: compound char* assignment calls function twice.
 * sp->ptr = local = alloc(100) generates two calls to alloc().
 * Root cause of stdio crashes via _flsbuf() double malloc().
 */
int call_count;

char *
fake_alloc(n)
int n;
{
	call_count = call_count + 1;
	return (char *)0;
}

struct foo { int count; char *ptr; };

test_compound(sp)
struct foo *sp;
{
	char *local;
	sp->ptr = local = fake_alloc(100);
}

main()
{
	struct foo s;
	call_count = 0;
	test_compound(&s);
	if (call_count != 1)
		return call_count;
	return 0;
}
