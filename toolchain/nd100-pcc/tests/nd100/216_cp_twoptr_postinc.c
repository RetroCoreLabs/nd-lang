/* charptr: two pointer params post-incremented */
int t71(a, b) char *a; char *b; { return *a++ + *b++; }

int main()
{
	char buf[4];
	buf[0] = 10;
	buf[1] = 20;
	if (t71(buf, &buf[1]) != 30) return 1;
	return 0;
}
