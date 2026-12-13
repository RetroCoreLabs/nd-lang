/* Bug #108 regression: long store/load at absolute address.
 * Tests various struct offsets to catch addr>>16 vs full addr.
 * All offsets produce addresses < 0xFFFF (16-bit valid).
 */

struct t0 {
	long val;
};
struct t1 {
	int pad;
	long val;
};
struct t2 {
	int pad[10];
	long val;
};
struct t3 {
	int pad[100];
	long val;
};
struct t4 {
	int pad[200];
	long val;
};
struct t5 {
	int pad[500];
	long val;
};

#define a0 (*(struct t0 *)010000)
#define a1 (*(struct t1 *)010000)
#define a2 (*(struct t2 *)010000)
#define a3 (*(struct t3 *)010000)
#define a4 (*(struct t4 *)010000)
#define a5 (*(struct t5 *)010000)

int
test_long_offsets()
{
	a0.val = 100;
	a1.val = 200;
	a2.val = 300;
	a3.val = 400;
	a4.val = 500;
	a5.val = 600;
	return 0;
}

main()
{
	return 0;
}
