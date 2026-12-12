/* charptr: struct member ptr + struct member int offset */
struct S {
	char *p;
	char *q;
	int x;
};

int t54(s) struct S *s; { return *(s->p + s->x); }

int main()
{
	struct S s;
	char buf[4];
	buf[0] = 10;
	s.p = buf;
	s.x = 0;
	if (t54(&s) != 10) return 1;
	return 0;
}
