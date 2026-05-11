/* Bug #108 regression: long at high base address.
 * When base + offset > 0x8000, the address is negative
 * as signed 16-bit. Tests that this doesn't break
 * address emission.
 *
 * 0xE400 + 0x1A0 = 0xE5A0 -- the original namei pattern.
 * 0xE400 + 0x400 = 0xE800 -- large offset.
 * 0xF000 + 0x100 = 0xF100 -- high base.
 */

struct ucache {
	int pad[0x1A0];
	long nc_prevoffset;
	int nc_inumber;
};

struct highoff {
	int pad[0x400];
	long bigval;
};

struct nearend {
	int pad[0x100];
	long last;
};

#define u (*(struct ucache *)0xE400)
#define h (*(struct highoff *)0xE400)
#define n (*(struct nearend *)0xF000)

int
test_highaddr_store()
{
	u.nc_prevoffset = 12345;
	u.nc_inumber = 42;
	return 0;
}

int
test_highaddr_large_offset()
{
	h.bigval = 67890;
	return 0;
}

int
test_highaddr_near_end()
{
	n.last = 11111;
	return 0;
}

main()
{
	return 0;
}
