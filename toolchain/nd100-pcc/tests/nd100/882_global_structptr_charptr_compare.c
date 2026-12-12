/*
 * char pointer compared with a char pointer member reached through a
 * GLOBAL struct pointer, member on the right.
 *
 * The OPLOG template "SBREG, SNAME|SOREG" (Zu, arch/nd100/table.c) put
 * the left operand in T:X and read the right one word at a time into
 * scratch A.  An OREG on the right based on another register (here A,
 * holding the global pointer) needs X as its index, which holds the
 * left operand's low word: "lda i [.word _gf]; lda ,x 6" read through
 * the wrong address.  The template now takes only a NAME or a
 * B-relative OREG (new special shape SBOREG); other right operands go
 * through the register/register entry.  Test 800 uses a local struct
 * pointer and passed.  2.11BSD sh f->fnxt != f->fend with f global.
 *
 * Check 10 (gp == gf->fend, global char pointer left) then showed a
 * second fault: the global char pointer load (ZH) and char pointer
 * constant load (ZM) wrote their scratch pair but carried NRES(RegTX),
 * so when the pair was AD gencode added "copy st da; copy sx dd" and
 * overwrote the loaded value with T:X.  NRES is dropped from both.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

struct fileblk {
	int fdes;
	unsigned flin;
	char feof;
	char fsiz;
	char *fnxt;
	char *fend;
	char **feval;
	struct fileblk *fstak;
	char fbuf[64];
};

struct fileblk standin_blk;
struct fileblk *gf;
char *gp;

main()
{
	char *p;

	gf = &standin_blk;
	gf->fnxt = gf->fend = gf->fbuf;
	p = gf->fend;
	if (gf->fnxt != p) return 1;
	if (p != gf->fend) return 2;
	if (gf->fnxt != gf->fend) return 3;
	if (!(p == gf->fnxt)) return 4;
	gp = p;
	if (gp != gf->fend) return 5;
	gf->fend = gf->fbuf + 1;
	if (p == gf->fend) return 6;
	if (!(p < gf->fend)) return 7;
	if (p >= gf->fend) return 8;
	if (gf->fnxt == gf->fend) return 9;
	if (gp == gf->fend) return 10;
	return 0;
}
