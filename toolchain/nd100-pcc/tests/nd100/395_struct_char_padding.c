/* Bug 032: .space directive byte/word mismatch
 * PCC emitted .space 01 for sub-word struct padding.
 * nd100-as reads .space N as N words, not bytes.
 * Fix: SPACE_UNIT=SZINT in macdefs.h so zbits()
 * converts to words. No .space for sub-word padding.
 *
 * Tests: int fields around a single char member in
 * initialized and local structs. Verifies .space
 * does not insert an extra word between members.
 */

struct padtest {
	int a;
	char b;
	int c;
};

struct padtest g1 = { 100, 0, 200 };

main()
{
	struct padtest loc;

	if (g1.a != 100) return 1;
	if (g1.c != 200) return 2;

	loc.a = 10;
	loc.b = 0;
	loc.c = 20;
	if (loc.a != 10) return 3;
	if (loc.c != 20) return 4;

	return 0;
}
