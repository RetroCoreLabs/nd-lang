/* Minimal reproduction with kernel-like struct and parameter */
typedef long off_t;

struct inode {
	int i_flag;
	int i_count;
	int i_dev;
	int i_number;
	int i_nlink;
	int i_uid;
	int i_gid;
	int i_pad;
	off_t i_size;
};

struct nameidata {
	int ni_offset;
	int ni_count;
	struct inode *ni_pdir;
};

struct inode rootino;
int sink;

int helper(a, b) int a, b; { sink = a + b; return a; }

int
namei(ndp)
	struct nameidata *ndp;
{
	char path[256];
	int flags, wantparent, docache, rdonly, isdotdot;
	int error, lockparent, follow, i;
	struct inode *dp;
	off_t endsearch;
	int off, count;

	flags = 3;
	wantparent = 1;
	docache = 0;
	rdonly = 0;
	isdotdot = 0;
	error = 0;
	lockparent = 1;
	follow = 0;
	path[0] = 47;
	path[1] = 0;

	dp = ndp->ni_pdir;
	i = helper(flags, lockparent);

	endsearch = dp->i_size;
	if (endsearch != 1024)
		return 1;

	off = 0;
	count = 0;
	while (off < (int)endsearch) {
		off = off + 16;
		count = count + 1;
	}
	if (count != 64)
		return 2;
	return 7;
}

int
main()
{
	struct nameidata nd;

	rootino.i_flag = 5;
	rootino.i_size = 1024;
	nd.ni_pdir = &rootino;
	return namei(&nd);
}
