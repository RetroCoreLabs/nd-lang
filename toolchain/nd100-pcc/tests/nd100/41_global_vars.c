int counter;

void
increment()
{
	counter = counter + 1;
}

int
main()
{
	counter = 0;
	increment();
	increment();
	return counter;
}
