/* charptr: array style access p[i] */
int t140(p, i) char *p; int i; { return p[i]; }

int main()
{
	char buf[4];
	buf[0] = 65;
	buf[1] = 66;
	buf[2] = 67;
	if (t140(buf, 1) != 66) return 1;
	return 0;
}
