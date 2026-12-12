/* Bug 035: charptr comparison with struct member + sizeof
 * dp->name + sizeof(dp->name) - 1 fails codegen.
 * Combination of struct ptr deref, char array address,
 * sizeof arithmetic, and charptr comparison.
 */
struct disk {
	char name[16];
	int size;
};

copy_name(dp, buf)
struct disk *dp;
char *buf;
{
	register char *cq, *cp;

	cq = dp->name;
	cp = buf;
	while (cq < dp->name + sizeof(dp->name) - 1 &&
	    (*cq = *cp) && *cq != ':')
		cq++, cp++;
	*cq = 0;
}

main()
{
	struct disk d;
	char *p;

	p = d.name;
	p[0] = 0;
	d.size = 0;

	copy_name(&d, "test:rest");

	p = d.name;
	if (p[0] != 116) return 1;
	if (p[3] != 116) return 2;
	if (p[4] != 0) return 3;
	return 0;
}
