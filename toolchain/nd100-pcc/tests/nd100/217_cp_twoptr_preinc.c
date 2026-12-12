/* charptr: two pointer params pre-incremented */
int t72(a, b) char *a; char *b; { return *++a + *++b; }

int main()
{
	char buf[4];
	buf[0] = 10;
	buf[1] = 20;
	buf[2] = 30;
	if (t72(buf, &buf[1]) != 50) return 1;
	return 0;
}
