long ldiv_fn(n, d) long n; int d; { return n / d; }
int main() {
	long r;
	r = ldiv_fn(-100000L, 3);
	if (r != -33333L) return 1;
	r = ldiv_fn(100000L, -3);
	if (r != -33333L) return 2;
	r = ldiv_fn(-100000L, -3);
	if (r != 33333L) return 3;
	r = ldiv_fn(-65536L, 2);
	if (r != -32768L) return 4;
	r = ldiv_fn(-1L, 1);
	if (r != -1L) return 5;
	r = ldiv_fn(100000L, 1);
	if (r != 100000L) return 6;
	r = ldiv_fn(-100000L, 1);
	if (r != -100000L) return 7;
	return 0;
}
