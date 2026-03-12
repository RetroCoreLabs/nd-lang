/* charptr: pointer comparisons */
int t40(a, b) char *a; char *b; { return a == b; }
int t41(a, b) char *a; char *b; { return a != b; }
int t42(a, b) char *a; char *b; { return a < b; }
int t43(a, b) char *a; char *b; { return a > b; }

int main()
{
	char buf[4];
	if (t40(buf, buf) != 1) return 1;
	if (t41(buf, buf) != 0) return 2;
	return 0;
}
