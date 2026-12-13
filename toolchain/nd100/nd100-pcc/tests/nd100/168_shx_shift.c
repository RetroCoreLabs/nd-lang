int result;
f(x) int x; {
	result = (x >> 5) & 017;
}
int main() {
	int i;
	f(192);
	if (result != 6) return 1;
	f(32);
	if (result != 1) return 2;
	i = 100;
	if ((i >> 2) != 25) return 3;
	if ((i << 3) != 800) return 4;
	return 0;
}
