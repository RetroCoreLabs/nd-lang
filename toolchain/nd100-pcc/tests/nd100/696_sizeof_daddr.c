/* sizeof audit: daddr_t[7] - the kernel case
 * This is the exact pattern from ufs_alloc.c ialloc():
 *   bzero((caddr_t)ip->i_addr, sizeof(ip->i_addr))
 * where i_addr is daddr_t[7] (long[7]).
 */
typedef long daddr_t;

struct inode {
	int i_flag;
	daddr_t i_addr[7];
	int i_after;
};

bzero(s, n)
char *s;
int n;
{
	while (n > 0) {
		*s = 0;
		s++;
		n--;
	}
}

int
main()
{
	struct inode ip;
	int *wp;
	int i;

	/* sizeof(daddr_t[7]) must be 28 (7 longs * 4 bytes) */
	if (sizeof(ip.i_addr) != 28) return 1;

	/* sizeof(struct inode) = 1 + 14 + 1 = 16 words = 32 bytes */
	if (sizeof(struct inode) != 32) return 2;

	/* Fill with pattern */
	ip.i_flag = 0x1111;
	wp = (int *)ip.i_addr;
	i = 0;
	while (i < 14) {
		wp[i] = 0x5555;
		i++;
	}
	ip.i_after = 0x2222;

	/* bzero the addr array */
	bzero((char *)ip.i_addr, sizeof(ip.i_addr));

	/* Verify addr is zeroed */
	i = 0;
	while (i < 14) {
		if (wp[i] != 0) return 3;
		i++;
	}

	/* Verify surrounding fields untouched */
	if (ip.i_flag != 0x1111) return 4;
	if (ip.i_after != 0x2222) return 5;

	return 0;
}
