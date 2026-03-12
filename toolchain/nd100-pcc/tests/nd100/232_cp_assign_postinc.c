/* charptr: assign from post-increment */
int t130(p) char *p; { int a; a = *p++; return a; }

int main()
{
	char buf[4];
	buf[0] = 65;
	if (t130(buf) != 65) return 1;
	return 0;
}
