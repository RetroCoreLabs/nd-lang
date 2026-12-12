/* charptr: pointer subtraction */
int t30(a, b) char *a; char *b; { return a - b; }

int main()
{
	char buf[10];
	if (t30(&buf[6], &buf[0]) != 6) return 1;
	return 0;
}
