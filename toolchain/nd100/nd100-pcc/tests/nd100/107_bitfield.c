
int
set_bit(int val, int bit)
{
	return val | (1 << bit);
}

int
clear_bit(int val, int bit)
{
	int mask;

	mask = ~(1 << bit);
	return val & mask;
}

int
test_bit(int val, int bit)
{
	return (val >> bit) & 1;
}

int
main()
{
	int x;

	x = 0;
	x = set_bit(x, 3);
	x = set_bit(x, 5);
	return x;
}
