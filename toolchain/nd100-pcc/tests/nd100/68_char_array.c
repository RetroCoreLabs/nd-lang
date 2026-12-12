int
test_char_array()
{
	char buf[4];

	buf[0] = 'A';
	buf[1] = 'B';
	buf[2] = 'C';
	buf[3] = 0;
	return buf[1];
}

int
main()
{
	return test_char_array();
}
