/* charptr: nested pointer arithmetic p+i+1 */
int t80(p, i) char *p; int i; { return *(p + i + 1); }

int main()
{
	char buf[4];
	buf[0] = 10;
	buf[1] = 20;
	buf[2] = 30;
	if (t80(buf, 0) != 20) return 1;
	return 0;
}
