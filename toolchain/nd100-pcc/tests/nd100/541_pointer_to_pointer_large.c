struct big {
	int	buf[140];
	int	val;
};

struct big s;
struct big *sp;
struct big **spp;

int
main()
{
	s.val = 0x7777;
	s.buf[0] = 0x1111;

	sp = &s;
	spp = &sp;

	if ((*spp)->val != 0x7777) return 1;

	(*spp)->val = 0x8888;
	if (s.val != 0x8888) return 2;
	if (s.buf[0] != 0x1111) return 3;

	return 21;
}
