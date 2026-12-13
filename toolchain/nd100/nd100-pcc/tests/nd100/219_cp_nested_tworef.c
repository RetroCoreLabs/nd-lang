/* charptr: two nested pointer+offset dereferences */
int t81(p, i) char *p; int i; { return *(p + i) + *(p + i + 1); }

int main()
{
	char buf[4];
	buf[0] = 10;
	buf[1] = 20;
	buf[2] = 30;
	if (t81(buf, 0) != 30) return 1;
	return 0;
}
