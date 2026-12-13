/* charptr: post-increment dereference */
int t2(p) char *p; { return *p++; }

int main()
{
	char buf[4];
	buf[0] = 65;
	buf[1] = 66;
	if (t2(buf) != 65) return 1;
	return 0;
}
