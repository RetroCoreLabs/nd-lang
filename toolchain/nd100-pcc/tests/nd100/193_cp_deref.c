/* charptr: base dereference */
int t1(p) char *p; { return *p; }

int main()
{
	char buf[4];
	buf[0] = 65;
	if (t1(buf) != 65) return 1;
	return 0;
}
