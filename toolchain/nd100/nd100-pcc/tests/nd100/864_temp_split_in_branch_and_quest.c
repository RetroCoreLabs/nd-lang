/*
 * A TEMP split (classb_reduce) inside a ?: branch and inside a branch
 * test built by fixbranch():
 *   c = (e == -1 ? -1 : w->y[w->cy][w->cx] & 0177)   (curses mvinch)
 *   if (!(*str)) *str = alloc();                     (rogue init_str)
 *   if (gcp && gcp[gsp->m]) ...
 *
 * Regression found after fix #134 (COMOP form of spill_to_temp()):
 * rmcops() and fixbranch() build new nodes after comops() has run, and
 * clocal() on them can add a COMOP; it reached rmcops() ("COMOP error")
 * or pass2 ("op 66 slipped through").  trees.c now runs comops() on
 * those nodes.  Rogue hit.c, init.c and 9 other files stopped this way.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

struct win {
	short cy, cx;
	char **y;
};

struct gm {
	short a, m;
};

char l0[8], l1[8];
char *lines[2];
struct win win;
struct win *w;
struct gm gg;
struct gm *gsp;
char pool[16];
char *gcp;
int calls;

char *
alloc()
{
	calls++;
	return (pool);
}

mvinch(e)
int e;
{
	return (e == -1 ? -1 : w->y[w->cy][w->cx] & 0177);
}

init_str(str)
char **str;
{
	if (!(*str))
		*str = alloc();
}

guard()
{
	if (gcp && gcp[gsp->m])
		return (1);
	return (0);
}

main()
{
	int k;
	char *s;

	for (k = 0; k < 8; k++) {
		l0[k] = 'a' + k;
		l1[k] = 'A' + k;
	}
	lines[0] = l0;
	lines[1] = l1;
	win.y = lines;
	w = &win;
	w->cy = 1;
	w->cx = 5;
	if (mvinch(0) != 'A' + 5)
		return 1;
	if (mvinch(-1) != -1)
		return 2;

	s = 0;
	calls = 0;
	init_str(&s);
	if (s != pool || calls != 1)
		return 3;
	init_str(&s);
	if (calls != 1)
		return 4;

	gg.m = 2;
	gsp = &gg;
	gcp = 0;
	if (guard() != 0)
		return 5;
	gcp = l0;
	if (guard() != 1)
		return 6;
	return 0;
}
