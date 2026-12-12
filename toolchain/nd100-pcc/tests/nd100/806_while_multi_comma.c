/*
 * Bug #119 regression: multiple comma operators in a while condition.
 * Every left operand (a = nextv(), b = nextv()) must run each
 * iteration, not just once in the preheader.
 * main() returns the number of FAILED sub-tests.
 */

int g_counter;

int
nextv()
{
	return g_counter++;	/* 0, 1, 2, 3, ... */
}

/* while (a = nextv(), b = nextv(), a + b < 6) */
int
m1()
{
	int a, b, n;

	g_counter = 0;
	n = 0;
	a = -1;
	b = -1;
	while (a = nextv(), b = nextv(), a + b < 6) {
		n++;
		if (n > 50)
			break;
	}
	/*
	 * iter1: a=0,b=1 sum1 <6 go
	 * iter2: a=2,b=3 sum5 <6 go
	 * iter3: a=4,b=5 sum9 >=6 stop -> n==2, a==4, b==5
	 */
	if (n == 2 && a == 4 && b == 5)
		return 0;
	return 1;
}

int
main()
{
	return m1();
}
