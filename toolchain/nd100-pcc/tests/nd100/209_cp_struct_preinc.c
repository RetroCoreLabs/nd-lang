/* charptr: struct member pre-increment */
struct S {
	char *p;
	char *q;
	int x;
};

int t52(s) struct S *s; { return *++s->p; }

int main()
{
	struct S s;
	char buf[4];
	buf[0] = 77;
	buf[1] = 88;
	s.p = buf;
	if (t52(&s) != 88) return 1;
	return 0;
}
