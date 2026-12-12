/* charptr: two struct member charptrs incremented */
struct S {
	char *p;
	char *q;
	int x;
};

int t60(s) struct S *s; { return *s->p++ + *s->q++; }

int main()
{
	struct S s;
	char buf1[4];
	char buf2[4];
	buf1[0] = 10;
	buf2[0] = 20;
	s.p = buf1;
	s.q = buf2;
	if (t60(&s) != 30) return 1;
	return 0;
}
