int
count_down(int n)
{
	int c;

	c = 0;
	do {
		c++;
		n--;
	} while (n > 0);
	return c;
}

int
main()
{
	return count_down(5);
}
