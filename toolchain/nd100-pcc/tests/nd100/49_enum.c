enum color {
	RED,
	GREEN,
	BLUE
};

int
test_enum(enum color c)
{
	int x;

	switch (c) {
	case RED:
		x = 0;
		break;
	case GREEN:
		x = 1;
		break;
	case BLUE:
		x = 2;
		break;
	default:
		x = -1;
		break;
	}
	return x;
}

int
main()
{
	return test_enum(GREEN);
}
