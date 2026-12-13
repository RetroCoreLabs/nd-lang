/*
 * Multi-word (char*) arguments read from struct fields and passed one
 * per call -- the shape reported to smash a callee's saved return slot.
 * Verifies each callee receives the correct pointer (returns the byte it
 * points at) and that control returns cleanly.  A mis-staged argument or
 * a clobbered return address shows up as a wrong byte or a crash.
 * Returns 0 on success, else the first failing check number.
 */

char buf[16];

struct s {
	int flag;
	int w1, w2, w3;
	char *f45;
	char *f67;
};

char
byte_at(x)
char *x;
{
	return *x;
}

char
byte_next(x)
char *x;
{
	return *(x + 1);
}

int
work(p)
struct s *p;
{
	char a, b, c, d;

	if (p->flag & 5)
		return 100;
	a = byte_at(p->f45);	/* buf[4] = 40 */
	b = byte_next(p->f45);	/* buf[5] = 50 */
	c = byte_at(p->f67);	/* buf[6] = 60 */
	d = byte_next(p->f67);	/* buf[7] = 70 */
	if (a != 40) return 1;
	if (b != 50) return 2;
	if (c != 60) return 3;
	if (d != 70) return 4;
	return 0;
}

main()
{
	struct s st;
	int i;

	for (i = 0; i < 16; i++)
		buf[i] = i * 10;
	st.flag = 0;
	st.f45 = buf + 4;
	st.f67 = buf + 6;
	return work(&st);
}
