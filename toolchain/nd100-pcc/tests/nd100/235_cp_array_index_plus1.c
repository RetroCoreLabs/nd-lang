/* charptr: array access p[i+1] */
int t141(p, i) char *p; int i; { return p[i+1]; }

int main()
{
	char buf[4];
	buf[0] = 65;
	buf[1] = 66;
	buf[2] = 67;
	if (t141(buf, 0) != 66) return 1;
	return 0;
}
