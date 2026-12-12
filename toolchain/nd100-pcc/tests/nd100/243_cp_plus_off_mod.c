/* charptr + (off + n%b): string index with offset and modulus */
char *digits;

int f(n, b, off)
unsigned n;
int b, off;
{
	digits = "0123456789ABCDEF";
	return digits[off + n % b];
}

int main()
{
	int c;
	c = f(255, 16, 0);
	if (c != 70) return 1;
	c = f(10, 16, 0);
	if (c != 65) return 2;
	c = f(0, 16, 0);
	if (c != 48) return 3;
	c = f(3, 10, 2);
	if (c != 53) return 4;
	return 0;
}
