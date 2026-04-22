/* BSD iget() pattern: ip->i_ic1 = dp->di_ic1 with many locals */
struct icommon1 {
	unsigned short ic_mode;
	unsigned short ic_nlink;
	short ic_uid;
	short ic_gid;
	long ic_size;
};

struct inode {
	int *i_chain0, *i_chain1;
	unsigned short i_flag, i_count;
	short i_dev;
	unsigned short i_number, i_id;
	int *i_fs;
	struct icommon1 i_ic1;
};

struct dinode {
	struct icommon1 di_ic1;
};

static struct inode inode_buf;
static struct dinode dinode_buf;

/* Simulate iget() with many locals before the STASG */
iget(dev, ino, ip, dp)
	int dev;
	unsigned short ino;
	struct inode *ip;
	struct dinode *dp;
{
	int a, b, c, d, e, f, g, h;

	/* Use locals to push STASG offsets further */
	a = dev + 1;
	b = ino + 2;
	c = a + b;
	d = c * 2;
	e = d - 1;
	f = e + a;
	g = f - b;
	h = g + c;

	/* The critical STASG */
	ip->i_ic1 = dp->di_ic1;

	return h + ip->i_ic1.ic_mode;
}

main()
{
	struct inode *ip;
	struct dinode *dp;

	ip = &inode_buf;
	dp = &dinode_buf;

	dp->di_ic1.ic_mode = 0755;
	dp->di_ic1.ic_nlink = 3;
	dp->di_ic1.ic_uid = 100;
	dp->di_ic1.ic_gid = 50;

	ip->i_ic1.ic_mode = 0;

	iget(1, 2, ip, dp);

	if (ip->i_ic1.ic_mode != 0755)
		return 1;
	if (ip->i_ic1.ic_nlink != 3)
		return 2;
	if (ip->i_ic1.ic_uid != 100)
		return 3;
	if (ip->i_ic1.ic_gid != 50)
		return 4;
	return 21;
}
