struct payload {
	int	buf[64];
	int	ident;
	int	present;
	int	flag1;
	int	flag2;
};

struct entry {
	int	base;
	int	ident;
	int	enable;
};

struct entry table[4];
struct payload payloads[4];

probe()
{
	register int i;
	register struct payload *p;
	int b, id, en;

	for (i = 0; i < 4; i = i + 1) {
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

int
main()
{
	table[0].base = 100;
	table[0].ident = 1;
	table[0].enable = 1;
	table[1].base = 200;
	table[1].ident = 2;
	table[1].enable = 0;
	table[2].base = 300;
	table[2].ident = 3;
	table[2].enable = 0;
	table[3].base = 400;
	table[3].ident = 4;
	table[3].enable = 0;

	probe();

	if (payloads[0].ident != 1) return 1;
	if (payloads[0].present != 1) return 2;
	if (payloads[0].flag1 != 100) return 3;
	if (payloads[0].flag2 != 0) return 4;

	if (payloads[1].ident != 2) return 5;
	if (payloads[1].present != 0) return 6;
	if (payloads[1].flag1 != 200) return 7;

	return 21;
}
