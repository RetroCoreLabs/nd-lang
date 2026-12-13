/* Test: COLORMAP with register char* + complex struct ops */
/* Reproducer for tty.c ttyrub pattern */
struct clist { int c_cc; char *c_cf; };
struct tty {
	int t_flags;
	int t_state;
	int t_col;
	int t_erase;
	int t_rocount;
	int t_rocol;
	struct clist t_rawq;
};
ttyoutput(c, tp) int c; struct tty *tp; { return 0; }
char *nextc(q, cp) struct clist *q; char *cp; { return cp + 1; }
ttyrub(c, tp)
int c;
register struct tty *tp;
{
	register char *cp;
	int savecol, s;
	if ((tp->t_flags & 0100) == 0) {
		ttyoutput(tp->t_erase, tp);
		return;
	}
	if (tp->t_rocount == 0) return;
	savecol = tp->t_col;
	tp->t_state = tp->t_state | 010;
	cp = tp->t_rawq.c_cf;
	while (cp) {
		c = *cp;
		cp = nextc(&tp->t_rawq, cp);
		ttyoutput(c, tp);
	}
	tp->t_col = savecol;
	tp->t_rocount--;
}
int main()
{
	struct tty t;
	t.t_flags = 0;
	t.t_rocount = 0;
	t.t_erase = 8;
	ttyrub(65, &t);
	return 0;
}
