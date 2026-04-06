/*
 * PCC mis-codegen: register struct pointer + array indexing in loop.
 *
 * Loop with `register struct foo *p; p = &arr[i]; p->field = X` emits
 * no stores -- the struct fields stay zero.  The same writes via
 * direct `arr[i].field = X` work fine.
 *
 * Reduced from cons_tty.c ttprobe() in the ND-BSD kernel.
 */

#define NTTY 4

struct payload {
	int		buf[64];	/* 64 ints to make struct large */
	int		ident;
	int		present;
	int		flag1;
	int		flag2;
};

struct entry {
	int	base;
	int	ident;
	int	enable;
};

static struct entry table[NTTY] = {
	{ 0300,  1, 1 },
	{ 0340, 44, 0 },
	{ 0350, 45, 0 },
	{ 0360, 46, 0 }
};

static struct payload payloads[NTTY];

probe()
{
	register int i;
	register struct payload *p;
	int b, id, en;

	for (i = 0; i < NTTY; i++) {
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
	probe();
	/* If the bug is present, payloads[0].present == 0 here even
	   though we wrote 1.  Direct array writes (commented out)
	   would do the right thing. */
	/* payloads[0].present = 1; */
	return payloads[0].present;
}
