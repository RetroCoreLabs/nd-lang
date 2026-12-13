/*
 * test_sbyt.c - Test char array assignment via SBYT
 */

int puts();

int
main()
{
	char buf[8];
	buf[0] = 'H';
	buf[1] = 'I';
	buf[2] = '\0';
	puts(buf);
	buf[0] = 'A';
	buf[1] = 'B';
	buf[2] = 'C';
	buf[3] = '\0';
	puts(buf);
	return 0;
}
