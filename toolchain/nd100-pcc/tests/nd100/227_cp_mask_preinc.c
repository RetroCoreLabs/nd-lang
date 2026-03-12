/* charptr: pre-increment with 0377 mask */
int t102(p) char *p; { return *++p & 0377; }

int main()
{
	char buf[4];
	buf[0] = 200;
	buf[1] = 210;
	if (t102(buf) != 210) return 1;
	return 0;
}
