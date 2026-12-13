long f(x) int x; { return (long)x << 11; }
long g(n) int n; { return 1L << n; }
int main() {
	long r;
	r = f(1);
	if (r != 2048) return 1;
	r = g(8);
	if (r != 256) return 2;
	return 0;
}
