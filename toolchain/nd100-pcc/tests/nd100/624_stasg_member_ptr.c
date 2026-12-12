/* Bug: ip->i_ic1 = dp->di_ic1 stores to frame instead of through pointer */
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

test(ip, dp)
	struct inode *ip;
	struct dinode *dp;
{
	ip->i_ic1 = dp->di_ic1;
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
	ip->i_ic1.ic_nlink = 0;

	test(ip, dp);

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
