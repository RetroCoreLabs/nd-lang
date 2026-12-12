int
test_switch(int x)
{
	int r;

	switch (x) {
	case 1:
		r = 10;
		break;
	case 2:
		r = 20;
		break;
	case 3:
		r = 30;
		break;
	default:
		r = 0;
		break;
	}
	return r;
}

int
main()
{
	return test_switch(2);
}
