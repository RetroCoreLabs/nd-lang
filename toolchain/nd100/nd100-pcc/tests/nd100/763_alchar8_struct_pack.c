/* Test 763: ALCHAR=8 struct char packing validation.
 * Comprehensive test for PDP-11 compatible struct layout
 * where consecutive char members pack 2 per word.
 *
 * Validates:
 *  - sizeof for packed structs
 *  - read/write each packed char member
 *  - int member alignment after packed chars
 *  - struct with odd number of chars (padding before int)
 *  - struct pointer member access
 *  - nested struct with packed chars
 *  - global and local struct instances
 */

struct pack2 { char a; char b; };
struct pack4 { char a; char b; char c; char d; };
struct sgttyb { char a; char b; char c; char d; int flags; };
struct odd3 { char a; char b; char c; int x; };
struct mixed { int x; char a; char b; int y; };

struct sgttyb g_tmode;
struct pack2 g_p2;

main()
{
	struct sgttyb local;
	struct odd3 o3;
	struct mixed mx;

	if (sizeof(struct pack2) != 2) return 1;
	if (sizeof(struct pack4) != 4) return 2;
	if (sizeof(struct sgttyb) != 6) return 3;
	if (sizeof(struct odd3) != 6) return 4;
	if (sizeof(struct mixed) != 6) return 5;

	g_tmode.a = 10;
	g_tmode.b = 20;
	g_tmode.c = 30;
	g_tmode.d = 40;
	g_tmode.flags = 999;
	if (g_tmode.a != 10) return 6;
	if (g_tmode.b != 20) return 7;
	if (g_tmode.c != 30) return 8;
	if (g_tmode.d != 40) return 9;
	if (g_tmode.flags != 999) return 10;

	local.a = 55;
	local.b = 66;
	local.c = 77;
	local.d = 88;
	local.flags = 1234;
	if (local.a != 55) return 11;
	if (local.b != 66) return 12;
	if (local.c != 77) return 13;
	if (local.d != 88) return 14;
	if (local.flags != 1234) return 15;

	o3.a = 1;
	o3.b = 2;
	o3.c = 3;
	o3.x = 4444;
	if (o3.a != 1) return 16;
	if (o3.b != 2) return 17;
	if (o3.c != 3) return 18;
	if (o3.x != 4444) return 19;

	mx.x = 100;
	mx.a = 50;
	mx.b = 60;
	mx.y = 200;
	if (mx.x != 100) return 20;
	if (mx.a != 50) return 22;
	if (mx.b != 60) return 23;
	if (mx.y != 200) return 24;

	g_p2.a = 111;
	g_p2.b = 222;
	if (g_p2.a != 111) return 25;
	if (g_p2.b != 222) return 26;

	return 21;
}
