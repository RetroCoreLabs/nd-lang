/* charptr: two nested pointer+offset dereferences wider gap */
int t82(p, i) char *p; int i; { return *(p + i) + *(p + i + 2); }

int main()
{
	char buf[6];
	buf[0] = 10;
	buf[1] = 20;
	buf[2] = 30;
	if (t82(buf, 0) != 40) return 1;
	return 0;
}
