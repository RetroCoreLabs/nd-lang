/* charptr: post-decrement dereference */
int t4(p) char *p; { return *p--; }

int main()
{
	char buf[4];
	buf[0] = 65;
	buf[1] = 66;
	if (t4(&buf[1]) != 66) return 1;
	return 0;
}
