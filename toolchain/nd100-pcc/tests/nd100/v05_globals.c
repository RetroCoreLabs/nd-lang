int g_val;
int g_a;
int g_b;

int
add_globals()
{
	return g_a + g_b;
}

int
main()
{
	g_val = 42;
	if (g_val != 42) return 1;

	g_val = g_val + 8;
	if (g_val != 50) return 2;

	g_a = 100;
	g_b = 200;
	if (add_globals() != 300) return 3;

	g_val = 0;
	if (g_val != 0) return 4;

	g_val = -1;
	if (g_val != -1) return 5;

	return 0;
}
