/* Bug: cannot color graph - COLORMAP() bug
 * Pattern: ufs_df() with char *file param (CLASSB) + char *mntpt local
 * + bcopy() calls passing char ptrs + static int synced increment
 * + struct member assignments through pointer.
 * The combination of two CLASSB char pointers (file param + mntpt local)
 * plus complex struct member stores and function calls exhausts registers.
 * From df.c line 280 (ufs_df function).
 */
typedef long daddr_t;
typedef long off_t;
typedef unsigned short ino_t;

struct fs {
	unsigned short fs_isize;
	daddr_t fs_fsize;
	daddr_t fs_tfree;
	ino_t fs_tinode;
};

struct statfs {
	short f_type;
	unsigned short f_flags;
	short f_bsize;
	short f_iosize;
	daddr_t f_blocks;
	daddr_t f_bfree;
	daddr_t f_bavail;
	ino_t f_files;
	ino_t f_ffree;
	long f_fsid[2];
	long f_spare[5];
	char f_mntonname[90];
	char f_mntfromname[90];
};

int rfd;
union {
	struct fs fs;
	char dummy[512];
} sb;

char *
getmntpt(file)
char *file;
{
	return (char *)0;
}

void
prtstat(sfsp, maxwidth)
struct statfs *sfsp;
int maxwidth;
{
}

int
bread(off, buf, cnt)
long off;
char *buf;
int cnt;
{
	return 0;
}

void
bcopy(src, dst, n)
char *src, *dst;
int n;
{
}

int
open(f, m)
char *f;
int m;
{
	return -1;
}

int
close(f)
int f;
{
	return 0;
}

void
sync()
{
}

void
ufs_df(file, maxwidth)
char *file;
int maxwidth;
{
	struct statfs statfsbuf;
	struct statfs *sfsp;
	char *mntpt;
	static int synced;

	if (synced++ == 0)
		sync();
	if ((rfd = open(file, 0)) < 0)
		return;
	if (bread((off_t)512, &sb.fs, 512) == 0) {
		close(rfd);
		return;
	}
	sfsp = &statfsbuf;
	sfsp->f_type = 1;
	sfsp->f_flags = 0;
	sfsp->f_bsize = 1024;
	sfsp->f_iosize = 1024;
	sfsp->f_blocks = sb.fs.fs_fsize - sb.fs.fs_isize;
	sfsp->f_bfree = sb.fs.fs_tfree;
	sfsp->f_bavail = sb.fs.fs_tfree;
	if (sfsp->f_bavail < 0)
		sfsp->f_bavail = 0;
	sfsp->f_files = (sb.fs.fs_isize - 2) * 16;
	sfsp->f_ffree = sb.fs.fs_tinode;
	sfsp->f_fsid[0] = 0;
	sfsp->f_fsid[1] = 0;
	if ((mntpt = getmntpt(file)) == 0)
		mntpt = "";
	bcopy(mntpt, &sfsp->f_mntonname[0], 90);
	bcopy(file, &sfsp->f_mntfromname[0], 90);
	prtstat(sfsp, maxwidth);
	close(rfd);
}

main()
{
	return 0;
}
