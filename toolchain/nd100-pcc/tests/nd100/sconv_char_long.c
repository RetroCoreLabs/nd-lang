int main()
{
	long n;
	char c;
	int result;

	result = 0;

	c = 5;
	n = c;
	if (n != 5) result = result + 1;

	c = -5;
	n = c;

	return result;
}
