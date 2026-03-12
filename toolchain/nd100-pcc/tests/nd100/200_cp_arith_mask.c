/* charptr: pointer plus int with 0377 mask */
int t12(p, i) char *p; int i; { return *(p+i) & 0377; }

int main()
{
	char buf[4];
	buf[0] = 200;
	if (t12(buf, 0) != 200) return 1;
	return 0;
}
