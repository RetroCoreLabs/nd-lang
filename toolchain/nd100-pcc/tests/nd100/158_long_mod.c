long f(n, b) long n; int b; { return n % b; }
int main() {
	long r;
	r = f(17, 5);
	if (r != 2) return 1;
	r = f(100, 7);
	if (r != 2) return 2;
	return 0;
}
