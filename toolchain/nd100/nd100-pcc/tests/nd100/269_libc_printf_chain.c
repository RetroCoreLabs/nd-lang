/* Test: chain of calls with different frame sizes all using printf.
 * small(NNN=62) -> medium(NNN~72) -> large(NNN~112) -> printf
 * Exercises csav reading different NNN values at each level. */
extern int printf();
extern int exit();

int
large_fn(int x)
{
	int arr[100];
	int i, sum;
	sum = 0;
	for (i = 0; i < 100; i = i + 1) {
		arr[i] = x + i;
		sum = sum + arr[i];
	}
	/* sum = sum(x+i, i=0..99) = 100*x + 4950 */
	printf("large sum=%d\n", sum);
	return sum;
}

int
medium_fn(int x)
{
	int buf[10];
	int i;
	for (i = 0; i < 10; i = i + 1)
		buf[i] = x + i;
	printf("medium first=%d\n", buf[0]);
	return large_fn(buf[0]);
}

int
small_fn(int x)
{
	int a;
	a = medium_fn(x);
	printf("small got=%d\n", a);
	return a;
}

int
main()
{
	int r;
	r = small_fn(1);
	/* large_fn(1): 100*1 + 4950 = 5050 */
	if (r != 5050)
		exit(1);
	exit(0);
}
