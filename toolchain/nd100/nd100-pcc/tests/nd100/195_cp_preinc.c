/* charptr: pre-increment dereference */
int t3(p) char *p; { return *++p; }

int main()
{
	char buf[4];
	buf[0] = 65;
	buf[1] = 66;
	if (t3(buf) != 66) return 1;
	return 0;
}
