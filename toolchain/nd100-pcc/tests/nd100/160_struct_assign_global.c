struct timeval { long tv_sec; long tv_usec; };
struct timeval a, b;
f() { a = b; }
int main() {
	b.tv_sec = 12345;
	b.tv_usec = 67890;
	f();
	if (a.tv_sec != 12345) return 1;
	if (a.tv_usec != 67890) return 2;
	return 0;
}
