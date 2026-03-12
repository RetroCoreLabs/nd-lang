/* charptr: pointer minus int dereference */
int t11(p, i) char *p; int i; { return *(p-i); }

int main()
{
	char buf[4];
	buf[0] = 65;
	buf[1] = 66;
	buf[2] = 67;
	if (t11(&buf[2], 2) != 65) return 1;
	return 0;
}
