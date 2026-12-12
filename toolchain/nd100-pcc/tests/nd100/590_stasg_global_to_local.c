struct rec {
	int a;
	int b;
	int c;
	int d;
};

struct rec g;

int
main()
{
	struct rec local;

	g.a = 11;
	g.b = 22;
	g.c = 33;
	g.d = 44;

	local = g;

	if (local.a != 11) return 1;
	if (local.b != 22) return 2;
	if (local.c != 33) return 3;
	if (local.d != 44) return 4;

	g.a = 999;
	if (local.a != 11) return 5;

	return 21;
}
