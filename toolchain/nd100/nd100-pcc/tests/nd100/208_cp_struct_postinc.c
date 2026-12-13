/* charptr: struct member post-increment */
struct S {
	char *p;
	char *q;
	int x;
};

int t51(s) struct S *s; { return *s->p++; }

int main()
{
	struct S s;
	char buf[4];
	buf[0] = 77;
	buf[1] = 88;
	s.p = buf;
	if (t51(&s) != 77) return 1;
	if (t51(&s) != 88) return 2;
	return 0;
}
