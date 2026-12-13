int main() {
	long a;
	long r;
	a = 65536L;
	r = a >> 1;
	if (r != 32768L) return 1;
	r = a >> 8;
	if (r != 256L) return 2;
	r = a >> 16;
	if (r != 1L) return 3;
	a = -65536L;
	r = a >> 1;
	if (r != -32768L) return 4;
	r = a >> 16;
	if (r != -1L) return 5;
	a = 100000L;
	r = a >> 4;
	if (r != 6250L) return 6;
	a = 12345L;
	r = a >> 0;
	if (r != 12345L) return 7;
	a = 1000000L;
	r = a >> 10;
	if (r != 976L) return 8;
	return 0;
}
