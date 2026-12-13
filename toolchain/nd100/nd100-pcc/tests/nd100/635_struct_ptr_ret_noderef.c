/* Regression guard: struct ptr return must NOT multiply by 2. */
/* mycallspec rtp[0] for word pointers MUST stay INT. */
/* If rtp changes to PTR|INT or actual type, the return path */
/* may emit sha zin 01 (ptr-to-byte-addr) -- REVERT. */

struct inode {
	int i_flag;
	int i_count;
	int i_number;
	int i_mode;
	int i_nlink;
};

struct inode inodes[8];

struct inode *iget(ino)
	int ino;
{
	struct inode *ip;
	ip = &inodes[ino];
	ip->i_number = ino;
	return ip;
}

main()
{
	struct inode *ip;
	int n;

	inodes[2].i_mode = 040755;
	inodes[2].i_nlink = 3;

	ip = iget(2);

	/* verify pointer is correct (not doubled) */
	if (ip->i_number != 2)
		return 1;
	if (ip->i_mode != 040755)
		return 2;
	if (ip->i_nlink != 3)
		return 3;

	/* verify (int)struct_ptr round-trips */
	n = (int)ip;
	if ((struct inode *)n != ip)
		return 4;

	/* verify two iget calls give correct offset */
	if ((int)iget(3) - (int)iget(0) != 15)
		return 5;

	return 0;
}
