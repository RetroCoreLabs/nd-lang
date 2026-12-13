/* charptr: two charptrs with int offset */
int t111(a, b, i) char *a; char *b; int i; { return *(a+i) + *(b+i); }

int main()
{
	char b1[4]; char b2[4];
	b1[0] = 10; b2[0] = 20;
	if (t111(b1, b2, 0) != 30) return 1;
	return 0;
}
