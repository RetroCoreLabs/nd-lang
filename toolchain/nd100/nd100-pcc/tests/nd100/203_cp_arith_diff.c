/* charptr: subtraction of two offset dereferences */
int t15(p, i) char *p; int i; { return *(p+i+1) - *(p+i); }

int main()
{
	char buf[4];
	buf[0] = 10;
	buf[1] = 30;
	buf[2] = 25;
	if (t15(buf, 0) != 20) return 1;
	return 0;
}
