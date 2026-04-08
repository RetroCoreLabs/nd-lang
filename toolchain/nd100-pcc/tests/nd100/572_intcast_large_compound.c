int big_data[300];

int
main()
{
	char *p;
	char *q;
	int diff;
	int round;
	int aligned_p, aligned_q;

	round = 7;

	p = (char *)big_data + 100;
	q = (char *)big_data + 250;

	diff = (int)q - (int)p;
	if (diff != 150) return 1;

	if ((int)q < (int)p) return 2;
	if (!((int)q > (int)p)) return 3;
	if ((int)q - (int)p != 150) return 4;

	p = (char *)big_data + 130;
	q = (char *)big_data + 138;
	aligned_p = (int)p & ~round;
	aligned_q = (int)q & ~round;
	if (aligned_q - aligned_p != 8) return 5;

	q = (char *)big_data + 199;
	if ((int)q + 1 != (int)((char *)big_data + 200)) return 6;

	return 21;
}
