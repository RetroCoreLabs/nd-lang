char
get_char()
{
	return 65;
}

char
get_zero()
{
	return 0;
}

int
main()
{
	int x;

	x = get_char();
	if (x != 65) return 1;

	x = get_char() + get_char();
	if (x != 130) return 2;

	x = get_zero();
	if (x != 0) return 3;

	return 0;
}
