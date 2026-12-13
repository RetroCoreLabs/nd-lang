/* charptr: struct member pointer dereference */
struct S {
	char *p;
	char *q;
	int x;
};

int t50(s) struct S *s; { return *s->p; }

int main()
{
	struct S s;
	char buf[4];
	buf[0] = 77;
	s.p = buf;
	if (t50(&s) != 77) return 1;
	return 0;
}
