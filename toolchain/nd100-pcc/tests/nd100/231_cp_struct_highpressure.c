/* charptr: two struct charptrs with int offset - high pressure */
struct S {
	char *p;
	char *q;
	int x;
};

int t112(s) struct S *s; { return *(s->p + s->x) + *(s->q + s->x); }

int main()
{
	struct S s;
	char b1[4]; char b2[4];
	b1[0] = 10; b2[0] = 20;
	s.p = b1; s.q = b2; s.x = 0;
	if (t112(&s) != 30) return 1;
	return 0;
}
