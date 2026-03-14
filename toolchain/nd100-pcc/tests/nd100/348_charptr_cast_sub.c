/* Test: char* subtraction with cast */
/* Reproducer: sort.c:249 a = cp - (char *)ip */

int test()
{
	int *ip;
	char *cp;
	int a;
	ip = (int *)0;
	cp = (char *)100;
	a = cp - (char *)ip;
	return a;
}

int main()
{
	int r;
	r = test();
	if (r != 100) return 1;
	return 0;
}
