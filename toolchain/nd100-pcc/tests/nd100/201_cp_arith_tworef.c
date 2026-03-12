/* charptr: two pointer+int dereferences added */
int t13(p, i) char *p; int i; { return *(p+i) + *(p+i+1); }

int main()
{
	char buf[4];
	buf[0] = 10;
	buf[1] = 20;
	buf[2] = 30;
	if (t13(buf, 0) != 30) return 1;
	if (t13(buf, 1) != 50) return 2;
	return 0;
}
