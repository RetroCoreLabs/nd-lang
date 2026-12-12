long ga, gb;

int
test_gt_same_msw()
{
	ga = 300;
	gb = 200;
	if (!(ga > gb)) return 1;

	ga = 200;
	gb = 300;
	if (ga > gb) return 2;

	ga = 200;
	gb = 200;
	if (ga > gb) return 3;

	ga = 0;
	gb = 0;
	if (ga > gb) return 4;

	ga = 1;
	gb = 0;
	if (!(ga > gb)) return 5;

	ga = 0;
	gb = 1;
	if (ga > gb) return 6;

	ga = 65535;
	gb = 65534;
	if (!(ga > gb)) return 7;

	ga = 65535;
	gb = 65535;
	if (ga > gb) return 8;

	return 20;
}

int
test_gt_diff_msw()
{
	ga = 70000;
	gb = 60000;
	if (!(ga > gb)) return 11;

	ga = 60000;
	gb = 70000;
	if (ga > gb) return 12;

	ga = -1;
	gb = 1;
	if (ga > gb) return 13;

	ga = 1;
	gb = -1;
	if (!(ga > gb)) return 14;

	ga = -100;
	gb = -200;
	if (!(ga > gb)) return 15;

	ga = -200;
	gb = -100;
	if (ga > gb) return 16;

	return 20;
}

int
main()
{
	int r;
	r = test_gt_same_msw();
	if (r != 20) return r;
	r = test_gt_diff_msw();
	return r;
}
