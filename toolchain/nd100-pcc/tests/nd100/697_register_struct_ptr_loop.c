/*
 * Test 697: register struct pointer + loop stores to large struct.
 * Regression test for register-struct-ptr-loop bug.
 *
 * A loop using register struct *p to walk a global array and
 * store to fields at offset > 64 from the base. Previously
 * stores were silently dropped.
 *
 * Checks:
 *  1 - payloads[0].ident wrong
 *  2 - payloads[0].present wrong
 *  3 - payloads[0].flag1 wrong
 *  4 - payloads[0].flag2 wrong
 *  5 - payloads[1].ident wrong
 *  6 - payloads[1].present wrong
 * 21 - all pass
 */

struct payload {
	int buf[64];
	int ident;
	int present;
	int flag1;
	int flag2;
};

struct entry {
	int base;
	int ident;
	int enable;
};

struct entry table[4];
struct payload payloads[4];

init_table()
{
	table[0].base = 0300;
	table[0].ident = 1;
	table[0].enable = 1;
	table[1].base = 0340;
	table[1].ident = 44;
	table[1].enable = 0;
	table[2].base = 0350;
	table[2].ident = 45;
	table[2].enable = 0;
	table[3].base = 0360;
	table[3].ident = 46;
	table[3].enable = 0;
}

probe()
{
	register int i;
	register struct payload *p;
	int b, id, en;

	for (i = 0; i < 4; i++) {
		p = &payloads[i];
		b  = table[i].base;
		id = table[i].ident;
		en = table[i].enable;
		p->ident   = id;
		p->present = en;
		p->flag1   = b;
		p->flag2   = 0;
	}
}

main()
{
	init_table();
	probe();

	if (payloads[0].ident != 1) return 1;
	if (payloads[0].present != 1) return 2;
	if (payloads[0].flag1 != 0300) return 3;
	if (payloads[0].flag2 != 0) return 4;
	if (payloads[1].ident != 44) return 5;
	if (payloads[1].present != 0) return 6;

	return 21;
}
