/* charptr: pre-decrement dereference */
int t5(p) char *p; { return *--p; }

int main()
{
	char buf[4];
	buf[0] = 65;
	buf[1] = 66;
	if (t5(&buf[1]) != 65) return 1;
	return 0;
}
