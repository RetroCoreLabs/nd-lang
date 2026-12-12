/* charptr: two struct member charptrs with int offset */
struct S {
	char *p;
	char *q;
	int x;
};

int t62(s) struct S *s; { return *(s->p + s->x) + *(s->q + s->x); }

int main()
{
	struct S s;
	char buf1[4];
	char buf2[4];
	buf1[0] = 10;
	buf2[0] = 20;
	s.p = buf1;
	s.q = buf2;
	s.x = 0;
	if (t62(&s) != 30) return 1;
	return 0;
}
