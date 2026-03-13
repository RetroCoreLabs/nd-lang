/*
 * Bug report: (char *)(int_ptr + 1) dereference fails
 * Pre-existing bug, not related to spill mechanism.
 *
 * char *cp = (char *)(ip + 1);
 * if (*cp == '\0') ...
 *
 * The code generator cannot handle U* char from an address
 * computed by casting an int pointer to char pointer and
 * then dereferencing.
 */

int test(ip)
int *ip;
{
	char *cp;
	cp = (char *)(ip + 1);
	if (*cp == 0)
		return 1;
	return 0;
}

int main()
{
	int data[4];
	data[0] = 100;
	data[1] = 0;
	data[2] = 200;

	if (test(data) != 1) return 1;
	return 0;
}
