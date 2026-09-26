/*
 * A char * indexed by a member read through a pointer, guarded by a
 * NULL test on that pointer (gp && q[gp->x], p ? q[p->x] : 0).
 * The member read must come after the test.
 *
 * Found while fixing BSD port bugs #106/#107: the index was moved to
 * a TEMP via ecomp(), which emitted the gp->x read before the whole
 * statement, i.e. before the NULL test.  The ND-100 emulator does not
 * fault on that read, so the run result alone cannot show it; the
 * .expected assembly shows the read after the test.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

struct s {
	short a, x;
};

char buf[16];
char *q;
struct s gs;
struct s *gp;
int c;

g_and()
{
	c = 0;
	if (gp && q[gp->x])
		c = 1;
}

p_and(p)
struct s *p;
{
	c = 0;
	if (p && q[p->x])
		c = 2;
}

g_quest()
{
	return (gp ? q[gp->x] : 7);
}

main()
{
	int k;

	for (k = 0; k < 16; k++)
		buf[k] = 'a' + k;
	q = buf;
	gs.x = 3;

	gp = 0;
	g_and();
	if (c != 0)
		return 1;
	gp = &gs;
	g_and();
	if (c != 1)
		return 2;

	p_and((struct s *)0);
	if (c != 0)
		return 3;
	p_and(&gs);
	if (c != 2)
		return 4;

	gp = 0;
	if (g_quest() != 7)
		return 5;
	gp = &gs;
	if (g_quest() != 'a' + 3)
		return 6;
	return 0;
}
