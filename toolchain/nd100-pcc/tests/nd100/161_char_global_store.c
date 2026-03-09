char flag;
f() { flag = 0; }
g(x) int x; { flag = x; }
int main() {
	flag = 99;
	f();
	if (flag != 0) return 1;
	g(42);
	if (flag != 42) return 2;
	return 0;
}
