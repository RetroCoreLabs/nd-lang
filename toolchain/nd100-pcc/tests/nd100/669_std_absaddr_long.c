struct ncache {
	int nc_prevhash;
	long nc_prevoffset;
	int nc_inumber;
	int nc_dev;
};

struct small_user {
	int padding[100];
	struct ncache u_ncache;
};

#define u (*(struct small_user *)050000)

int
test_std_absaddr()
{
	u.u_ncache.nc_prevhash = 42;
	u.u_ncache.nc_prevoffset = 12345;
	u.u_ncache.nc_inumber = 7;
	u.u_ncache.nc_dev = 3;
	return 0;
}

main()
{
	return 0;
}
