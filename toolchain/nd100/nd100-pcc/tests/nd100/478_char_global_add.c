char Fflg = 3;
char Rflg = 5;

main()
{
	int x;
	x = Fflg + Rflg;
	if (x != 8) return 1;
	Fflg = 10;
	Rflg = 20;
	x = Fflg + Rflg;
	if (x != 30) return 2;
	return 0;
}
