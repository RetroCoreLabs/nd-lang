long f(n, b) long n; int b; { return n / b; }
int main() {
	long r;
	r = f(100, 5);
	if (r != 20) return 1;
	r = f(17, 3);
	if (r != 5) return 2;
	return 0;
}
