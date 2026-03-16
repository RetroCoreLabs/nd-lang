/* Bug: cannot color graph - COLORMAP() bug
 * Pattern: execute() from fgrep.c - string search with char * pointers.
 * char *file param + char *p register + char *buf static + char *nlp local
 * = 4 char pointers (CLASSB) in a single function. Combined with complex
 * char array comparisons through struct member derefs (c->inp == *p),
 * buffer pointer arithmetic (&buf[2*blksize] - p), and the _ctype_ array
 * lookups for case-insensitive matching.
 * From fgrep.c line 255 (execute function).
 */
char _ctype_[129];

int open(f, m) char *f; int m; { return -1; }
int read(f, b, n) int f; char *b; int n; { return 0; }
int close(f) int f; { return 0; }
char *malloc(n) int n; { return (char *)0; }
int printf() { return 0; }
int putchar(c) int c; { return c; }

struct words {
	char inp;
	char out;
	struct words *nst;
	struct words *link;
	struct words *fail;
} w[6000];

long lnum;
int bflag, cflag, lflag, nflag, vflag, xflag, yflag;
int hflag;
int sflag;
int nfile;
long blkno;
int nsucc;
long tln;

execute(file)
char *file;
{
	struct words *c;
	int ccount;
	char ch;
	char *p;
	static char *buf;
	static int blksize;
	int f;
	int failed;
	char *nlp;

	if (file) {
		if ((f = open(file, 0)) < 0) {
			return;
		}
	} else
		f = 0;
	if (buf == 0) {
		blksize = 8192;
		buf = (char *)malloc(2*blksize);
		if (buf == 0) {
			return;
		}
	}
	ccount = 0;
	failed = 0;
	lnum = 1;
	tln = 0;
	blkno = 0;
	p = buf;
	nlp = p;
	c = w;
	for (;;) {
		if (--ccount <= 0) {
			if (p == &buf[2*blksize]) p = buf;
			if (p > &buf[blksize]) {
				if ((ccount = read(f, p, &buf[2*blksize] - p)) <= 0) break;
			}
			else if ((ccount = read(f, p, blksize)) <= 0) break;
			blkno += ccount;
		}
	nstate:
		if ((yflag ? (((_ctype_+1)[c->inp]&01) ? ((c->inp)-'A'+'a') : c->inp)==(((_ctype_+1)[*p]&01) ? ((*p)-'A'+'a') : *p) : c->inp==*p)) {
			c = c->nst;
		}
		else if (c->link != 0) {
			c = c->link;
			goto nstate;
		}
		else {
			c = c->fail;
			failed = 1;
			if (c==0) {
				c = w;
			istate:
				if ((yflag ? (((_ctype_+1)[c->inp]&01) ? ((c->inp)-'A'+'a') : c->inp)==(((_ctype_+1)[*p]&01) ? ((*p)-'A'+'a') : *p) : c->inp==*p)) {
					c = c->nst;
				}
				else if (c->link != 0) {
					c = c->link;
					goto istate;
				}
			}
			else goto nstate;
		}
		if (c->out) {
			while (*p++ != '\n') {
				if (--ccount <= 0) {
					if (p == &buf[2*blksize]) p = buf;
					if (p > &buf[blksize]) {
						if ((ccount = read(f, p, &buf[2*blksize] - p)) <= 0) break;
					}
					else if ((ccount = read(f, p, blksize)) <= 0) break;
					blkno += ccount;
				}
			}
			if ((vflag && (failed == 0 || xflag == 0)) || (vflag == 0 && xflag && failed))
				goto nomatch;
		succeed:
			nsucc = 1;
			if (cflag) tln++;
			else if (sflag)
				;
			else if (lflag) {
				printf("%s\n", file);
				close(f);
				return;
			}
			else {
				if (nfile > 1 && hflag) printf("%s:", file);
				if (bflag) printf("%ld:", (blkno-ccount-1)/512);
				if (nflag) printf("%ld:", lnum);
				if (p <= nlp) {
					while (nlp < &buf[2*blksize]) putchar(*nlp++);
					nlp = buf;
				}
				while (nlp < p) putchar(*nlp++);
			}
		nomatch:
			lnum++;
			nlp = p;
			c = w;
			failed = 0;
			continue;
		}
		if (*p++ == '\n')
			if (vflag) goto succeed;
			else {
				lnum++;
				nlp = p;
				c = w;
				failed = 0;
			}
	}
	close(f);
	if (cflag) {
		if (nfile > 1)
			printf("%s:", file);
		printf("%ld\n", tln);
	}
}

main()
{
	return 0;
}
