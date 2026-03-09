int arr[8];
f(p) int *p; { return *(p + 3); }
g(p) int *p; { return *(p - 1); }
int main() {
	int i;
	i = 0;
	while (i < 8) {
		arr[i] = i * 10;
		i = i + 1;
	}
	if (f(arr) != 30) return 1;
	if (f(arr + 1) != 40) return 2;
	if (g(arr + 3) != 20) return 3;
	return 0;
}
