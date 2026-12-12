/* charptr: high register pressure - 3 charptrs incremented */
int t110(a, b, c) char *a; char *b; char *c; { return *a++ + *b++ + *c++; }

int main()
{
	char b1[4]; char b2[4]; char b3[4];
	b1[0] = 10; b2[0] = 20; b3[0] = 30;
	if (t110(b1, b2, b3) != 60) return 1;
	return 0;
}
