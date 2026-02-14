int
sum_to(int n)
{
	int s;

	s = 0;
	while (n > 0) {
		s += n;
		n--;
	}
	return s;
}

int
main()
{
	return sum_to(5);
}
