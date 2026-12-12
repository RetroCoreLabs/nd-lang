/*
 * Store through a double index of a char ** struct member reached via
 * a GLOBAL struct pointer (BSD port bug #106, store direction).
 * Curses writes the screen image this way: win->_y[win->_cury][x] = ch.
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
char *lines[2];
struct win win;
struct win *w;
int c;

wr()
{
	w->y[w->cy][w->cx] = c;
}

main()
{
	int i;

	for (i = 0; i < 8; i++) {
		line0[i] = '.';
		line1[i] = '.';
	}
	lines[0] = line0;
	lines[1] = line1;
	win.y = lines;
	w = &win;

	w->cy = 1;
	w->cx = 5;
	c = 'Q';
	wr();
	if (line1[5] != 'Q')
		return 1;
	if (line1[4] != '.' || line1[6] != '.')
		return 2;

	w->cy = 0;
	w->cx = 2;
	c = 'Z';
	wr();
	if (line0[2] != 'Z')
		return 3;
	if (line0[1] != '.' || line0[3] != '.' || line1[2] != '.')
		return 4;

	return 0;
}
