/*
 * Double index of a char ** struct member through a GLOBAL struct
 * pointer (BSD port bug #106).  This is the curses.h winch() macro,
 * win->_y[win->_cury][win->_curx], used by mvinch()/inch().
 *
 * Before the fix: "cannot color graph - COLORMAP() bug?".
 *
 * Returns 0 on success, else the number of the first failing check.
 */

struct win {
	short cy, cx;
	char **y;
};

char line0[8];
char line1[8];
char line2[8];
char *lines[3];
struct win win;
struct win *w;
int c;

rd()
{
	c = w->y[w->cy][w->cx];
}

rd0()
{
	c = w->y[0][w->cx];
}

rdrow()
{
	char *p;

	p = w->y[w->cy];
	c = p[w->cx];
}

main()
{
	int i;

	for (i = 0; i < 8; i++) {
		line0[i] = 'a' + i;
		line1[i] = 'i' + i;
		line2[i] = 'A' + i;
	}
	lines[0] = line0;
	lines[1] = line1;
	lines[2] = line2;
	win.y = lines;
	w = &win;

	w->cy = 1;
	w->cx = 3;
	c = 0;
	rd();
	if (c != 'i' + 3)
		return 1;

	w->cy = 2;
	w->cx = 6;
	c = 0;
	rd();
	if (c != 'A' + 6)
		return 2;

	w->cx = 5;
	c = 0;
	rd0();
	if (c != 'a' + 5)
		return 3;

	w->cy = 1;
	w->cx = 0;
	c = 0;
	rdrow();
	if (c != 'i')
		return 4;

	return 0;
}
