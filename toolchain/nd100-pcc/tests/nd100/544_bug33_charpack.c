char buf[8];
int
main()
{
	buf[0] = 'A';
	buf[1] = 'B';
	buf[2] = 'C';
	buf[3] = 'D';
	buf[4] = 'E';
	buf[5] = 'F';
	buf[6] = 'G';
	buf[7] = 'H';

	if (buf[0] != 'A') return 1;
	if (buf[1] != 'B') return 2;
	if (buf[2] != 'C') return 3;
	if (buf[3] != 'D') return 4;
	if (buf[4] != 'E') return 5;
	if (buf[5] != 'F') return 6;
	if (buf[6] != 'G') return 7;
	if (buf[7] != 'H') return 8;

	return 21;
}
