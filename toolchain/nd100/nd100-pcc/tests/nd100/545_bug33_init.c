char msg[6] = "ABCDE";

int
main()
{
	if (msg[0] != 'A') return 1;
	if (msg[1] != 'B') return 2;
	if (msg[2] != 'C') return 3;
	if (msg[3] != 'D') return 4;
	if (msg[4] != 'E') return 5;
	if (msg[5] != 0) return 6;
	return 21;
}
