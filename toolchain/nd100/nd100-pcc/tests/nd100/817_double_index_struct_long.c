/*
 * Bug: double-indexed long load ptr[var].member[expr] reads wrong address.
 * ibits is a pointer to an array of structs; the inner index is into a
 * member array of long. The effective address must be
 * base + outer*sizeof(struct) + inner*sizeof(long). PCC computed garbage
 * (register-pressure sensitive, as in 2.11BSD selscan()).
 */
struct fds { long b[1]; };
struct fds storage[3];

long
scan(ibits, nfd)
	struct fds *ibits;
	int nfd;
{
	int i, which, n;
	long bits;

	n = 0;
	for (which = 0; which < 3; which++) {
		for (i = 0; i < nfd; i += 32) {
			bits = ibits[which].b[i / 32];
			if (bits != 0)
				n = n + (int)bits;
		}
	}
	return n;
}

int
main()
{
	long r;

	storage[0].b[0] = 8;
	storage[1].b[0] = 5;
	storage[2].b[0] = 0;
	r = scan(storage, 32);
	if (r != 13)
		return 1;
	return 0;
}
