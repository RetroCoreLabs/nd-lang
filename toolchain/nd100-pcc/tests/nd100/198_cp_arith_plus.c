/* charptr: pointer plus int dereference */
int t10(p, i) char *p; int i; { return *(p+i); }

int main()
{
	char buf[4];
	buf[0] = 65;
	buf[1] = 66;
	buf[2] = 67;
	if (t10(buf, 2) != 67) return 1;
	return 0;
}
