/*
 * Test 758: long struct member, array element, through pointer
 * Return 42 on success, 1-20 on specific failure
 */

struct s1 {
	int x;
	long y;
	int z;
};

long garr[4];

int
test_struct_member()
{
	struct s1 s;

	s.x = 10;
	s.y = 70000;
	s.z = 20;

	if (s.x != 10) return 1;
	if (s.y != 70000) return 2;
	if (s.z != 20) return 3;

	s.y = -1;
	if (s.y != -1) return 4;

	s.y = 65536;
	if (s.y != 65536) return 5;

	return 0;
}

int
test_array()
{
	long arr[4];

	arr[0] = 0;
	arr[1] = 65535;
	arr[2] = 65536;
	arr[3] = -1;

	if (arr[0] != 0) return 6;
	if (arr[1] != 65535) return 7;
	if (arr[2] != 65536) return 8;
	if (arr[3] != -1) return 9;

	return 0;
}

int
test_global_array()
{
	garr[0] = 100000;
	garr[1] = 200000;
	garr[2] = 300000;
	garr[3] = -400000;

	if (garr[0] != 100000) return 10;
	if (garr[1] != 200000) return 11;
	if (garr[2] != 300000) return 12;
	if (garr[3] != -400000) return 13;

	return 0;
}

int
test_pointer()
{
	long val;
	long *p;

	val = 70000;
	p = &val;

	if (*p != 70000) return 14;

	*p = 131072;
	if (val != 131072) return 15;

	*p = -1;
	if (val != -1) return 16;

	return 0;
}

int
test_struct_pointer()
{
	struct s1 s;
	struct s1 *sp;

	sp = &s;
	sp->x = 5;
	sp->y = 1000000;
	sp->z = 99;

	if (sp->y != 1000000) return 17;
	if (s.y != 1000000) return 18;

	s.y = 65536;
	if (sp->y != 65536) return 19;

	return 0;
}

int
main()
{
	int r;

	r = test_struct_member();
	if (r != 0) return r;

	r = test_array();
	if (r != 0) return r;

	r = test_global_array();
	if (r != 0) return r;

	r = test_pointer();
	if (r != 0) return r;

	r = test_struct_pointer();
	if (r != 0) return r;

	return 42;
}
