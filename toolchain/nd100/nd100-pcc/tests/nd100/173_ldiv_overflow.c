long ldiv_fn(n, d) long n; int d; { return n / d; }
int main() {
	long r;
	r = ldiv_fn(65536L, 2);
	if (r != 32768L) return 1;
	r = ldiv_fn(100000L, 3);
	if (r != 33333L) return 2;
	r = ldiv_fn(100000L, 2);
	if (r != 50000L) return 3;
	r = ldiv_fn(1000000L, 7);
	if (r != 142857L) return 4;
	r = ldiv_fn(1000000L, 3);
	if (r != 333333L) return 5;
	r = ldiv_fn(131071L, 2);
	if (r != 65535L) return 6;
	r = ldiv_fn(9L, 10);
	if (r != 0L) return 7;
	r = ldiv_fn(10L, 10);
	if (r != 1L) return 8;
	return 0;
}
