/* Regression test: inode-like struct with unions containing u_char */
/* After Bug #104, ip->i_mode may read 0 for valid inode. */

struct icommon1 {
	int ic_mode;
	int ic_nlink;
};

struct inode {
	int i_flag;
	int i_count;
	int i_number;
	union {
		int I_rdev;
		int I_dummy;
	} i_un1;
	union {
		unsigned char I_shlockc;
		int I_shlockw;
	} i_un2;
	union {
		unsigned char I_exlockc;
		int I_exlockw;
	} i_un3;
	struct icommon1 i_ic1;
};

struct inode inodes[4];

struct inode *iget(ino)
	int ino;
{
	struct inode *ip;
	ip = &inodes[ino];
	return ip;
}

main()
{
	struct inode *ip;
	int mode_off, expect_off;

	inodes[2].i_number = 2;
	inodes[2].i_ic1.ic_mode = 040755;

	ip = iget(2);

	if (ip->i_number != 2)
		return 1;
	if (ip->i_ic1.ic_mode != 040755)
		return 2;

	/* check offset via same-type pointer cast */
	/* both (int) casts return word addresses (consistent) */
	mode_off = (int)&ip->i_ic1.ic_mode - (int)ip;
	/* i_flag(1) + i_count(1) + i_number(1) + union1(1) */
	/* + union2(1) + union3(1) + ic_mode(0) = 6 words */
	if (mode_off != 6)
		return 3;

	return 0;
}
