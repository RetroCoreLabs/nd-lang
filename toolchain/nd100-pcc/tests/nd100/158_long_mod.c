long f(n, b) long n; int b; { return n % b; }
int main() {
	long r;
	long n;
	n = 17;
	r = f(n, 5);
	if (r != 2) return 1;
	n = 100;
	r = f(n, 7);
	if (r != 2) return 2;
	return 0;
}
