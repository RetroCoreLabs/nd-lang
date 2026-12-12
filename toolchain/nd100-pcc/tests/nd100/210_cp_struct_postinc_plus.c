/* charptr: struct member postinc + second deref */
struct S {
	char *p;
	char *q;
	int x;
};

int t53(s) struct S *s; { return *s->p++ + *s->p; }

int main()
{
	struct S s;
	char buf[4];
	buf[0] = 10;
	buf[1] = 20;
	s.p = buf;
	/* undefined order, just test compilation */
	t53(&s);
	return 0;
}
