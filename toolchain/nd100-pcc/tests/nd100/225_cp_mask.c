/* charptr: dereference with 0377 mask */
int t100(p) char *p; { return *p & 0377; }

int main()
{
	char buf[4];
	buf[0] = 200;
	if (t100(buf) != 200) return 1;
	return 0;
}
