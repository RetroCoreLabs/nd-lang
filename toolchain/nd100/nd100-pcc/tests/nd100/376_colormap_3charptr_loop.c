/* Test: COLORMAP with 3 char* vars + preceding function with char* calls */
/* Reproducer for grep.c pattern: main() with char* args before compile() */

char expbuf[256];
int circf, nbra, retcode, nsucc;
char *braslist[9], *braelist[9];

int execute();
int errexit();

mymain(argc, argv)
int argc;
char **argv;
{
	while (--argc > 0 && (++argv)[0][0] == '-')
		switch (argv[0][1]) {
		case 'v': break;
		case 'c': break;
		case 'h': break;
		}
	if (argc <= 0)
		execute((char *)0);
	else while (--argc >= 0) {
		argv++;
		execute(*argv);
	}
	exit(retcode != 0 ? retcode : nsucc == 0);
}

compile(astr)
char *astr;
{
	register char *ep, *sp;
	char *lastep;
	int c, cclcnt;

	ep = expbuf;
	sp = astr;
	lastep = 0;
	if (*sp == '^')
		sp++;
	while (c = *sp++) {
		switch (c) {
		case '.':
			*ep++ = 4;
			continue;
		case '*':
			if (lastep == 0)
				goto defchar;
			*lastep = *lastep | 01;
			continue;
		case '$':
			if (*sp != 0)
				goto defchar;
			*ep++ = 10;
			continue;
		case '[':
			*ep++ = 6;
			cclcnt = 0;
			if ((c = *sp++) == '^') {
				c = *sp++;
				ep[-1] = 8;
			}
			do {
				*ep++ = c;
				cclcnt++;
			} while ((c = *sp++) != ']');
			lastep[0] = cclcnt;
			continue;
		case '\\':
			if ((c = *sp++) == '(') {
				if (nbra >= 9)
					goto cerror;
				nbra++;
				*ep++ = 1;
				*ep++ = nbra;
				continue;
			}
			goto defchar;
		defchar:
		default:
			lastep = ep;
			*ep++ = 2;
			*ep++ = c;
		}
	}
	*ep++ = 11;
	return 0;

cerror:
	errexit("RE error\n", (char *)0);
	return -1;
}

int execute(f) char *f; { return 0; }
int errexit(a, b) char *a; char *b; { return 0; }

int main()
{
	int r;
	r = compile("hello");
	if (r != 0) return 1;
	return 0;
}
