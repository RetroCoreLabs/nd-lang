/* charptr: pointer subtraction with +1 offset */
int t31(a, b) char *a; char *b; { return (a+1) - b; }
int t32(a, b) char *a; char *b; { return a - (b+1); }
int t33(a, b, i) char *a; char *b; int i; { return (a+i) - (b+i); }

int main()
{
	return 0;
}
