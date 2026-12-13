long lrem_fn(n, d) long n; int d; { return n % d; }
int main() {
	long r;
	r = lrem_fn(-100000L, 3);
	if (r != -1L) return 1;
	r = lrem_fn(100000L, -3);
	if (r != 1L) return 2;
	r = lrem_fn(-100000L, -3);
	if (r != -1L) return 3;
	r = lrem_fn(-65536L, 2);
	if (r != 0L) return 4;
	r = lrem_fn(-65537L, 2);
	if (r != -1L) return 5;
	r = lrem_fn(-100000L, 7);
	if (r != -5L) return 6;
	r = lrem_fn(100000L, -7);
	if (r != 5L) return 7;
	return 0;
}
