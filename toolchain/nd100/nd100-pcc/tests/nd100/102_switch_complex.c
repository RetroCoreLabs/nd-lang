
int
classify(int x)
{
	int r;

	r = 0;
	switch (x) {
	case 0:
		r = 100;
		break;
	case 1:
	case 2:
	case 3:
		r = x + 10;
		break;
	case 10:
		r = 200;
		break;
	case 20:
		if (x > 15)
			r = 300;
		else
			r = 301;
		break;
	default:
		r = -1;
		break;
	}
	return r;
}

int
main()
{
	int s;

	s = classify(0);
	s += classify(2);
	s += classify(10);
	s += classify(20);
	s += classify(99);
	return s;
}
