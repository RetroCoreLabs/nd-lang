int
test_goto(int a)
{
	int x;

	x = 0;
	if (a > 0)
		goto positive;
	x = -1;
	goto done;
positive:
	x = 1;
done:
	return x;
}

int
main()
{
	return test_goto(5);
}
