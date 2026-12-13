/* Struct layout with char arrays.
 * char[N] in a struct occupies ceil(N/2) words.
 * Fields after char arrays must be at the correct offset.
 *
 * Currently XFAIL: ninval emits 1 word per char so
 * initialized struct data is too large.
 */

struct s_c2 { int x; char name[2]; int y; };
struct s_c3 { int x; char name[3]; int y; };
struct s_c4 { int x; char name[4]; int y; };
struct s_c10 { int x; char name[10]; int y; };

struct s_c2 g_c2 = { 100, { 0, 0 }, 200 };
struct s_c4 g_c4 = { 300, { 0, 0, 0, 0 }, 400 };

int test_struct_sizeof()
{
	/* x(1) + name[2](1) + y(1) = 3 words = 6 bytes */
	if (sizeof(struct s_c2) != 6) return 1;
	/* x(1) + name[3](2) + y(1) = 4 words = 8 bytes */
	if (sizeof(struct s_c3) != 8) return 2;
	/* x(1) + name[4](2) + y(1) = 4 words = 8 bytes */
	if (sizeof(struct s_c4) != 8) return 3;
	/* x(1) + name[10](5) + y(1) = 7 words = 14 bytes */
	if (sizeof(struct s_c10) != 14) return 4;
	return 0;
}

int test_struct_runtime()
{
	struct s_c4 loc;
	char *p;

	loc.x = 50;
	loc.y = 60;
	p = loc.name;
	p[0] = 65;
	p[1] = 66;
	p[2] = 67;
	p[3] = 68;

	if (loc.x != 50) return 10;
	if (loc.y != 60) return 11;
	if (p[0] != 65) return 12;
	if (p[3] != 68) return 13;

	return 0;
}

int test_struct_init()
{
	if (g_c2.x != 100) return 20;
	if (g_c2.y != 200) return 21;
	if (g_c4.x != 300) return 22;
	if (g_c4.y != 400) return 23;
	return 0;
}

main()
{
	int r;
	r = test_struct_sizeof();
	if (r) return r;
	r = test_struct_runtime();
	if (r) return r;
	r = test_struct_init();
	if (r) return r;
	return 0;
}
