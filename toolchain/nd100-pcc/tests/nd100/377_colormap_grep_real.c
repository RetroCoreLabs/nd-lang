
# 1 "~/repos/bsd211_481/usr/src/bin/grep.c"

static char sccsid[] = "@(#)grep.c	4.6 (Berkeley) 5/14/84";
# 1 "~/repos/bsd211_481/usr/include/stdio.h"

# 11 "~/repos/bsd211_481/usr/include/stdio.h"
extern	struct	_iobuf {
int	_cnt;
char	*_ptr;		 
char	*_base;		 
int	_bufsiz;
short	_flag;
char	_file;		 
} _iob[];
# 68 "~/repos/bsd211_481/usr/include/stdio.h"
struct _iobuf	*fopen();
struct _iobuf	*fdopen();
struct _iobuf	*freopen();
struct _iobuf	*popen();
long	ftell();
char	*fgets();
char	*gets();
# 14 "~/repos/bsd211_481/usr/src/bin/grep.c"

# 1 "~/repos/bsd211_481/usr/include/ctype.h"
 
# 12 "~/repos/bsd211_481/usr/include/ctype.h"
extern	char	_ctype_[];
# 15 "~/repos/bsd211_481/usr/src/bin/grep.c"

# 35 "~/repos/bsd211_481/usr/src/bin/grep.c"
char	expbuf[256];
long	lnum;
char	linebuf[1024+1];
char	ybuf[256];
int	bflag;
int	lflag;
int	nflag;
int	cflag;
int	vflag;
int	nfile;
int	hflag	= 1;
int	sflag;
int	yflag;
int	wflag;
int	retcode = 0;
int	circf;
int	blkno;
long	tln;
int	nsucc;
char	*braslist[9];
char	*braelist[9];
char	bittab[] = {
1,
2,
4,
8,
16,
32,
64,
128
};
compile(astr)
char *astr;
{
register c;
register char *ep, *sp;
char *cstart;
char *lastep;
int cclcnt;
char bracket[9], *bracketp;
int closed;
char numbra;
char neg;

ep = expbuf;
sp = astr;
lastep = 0;
bracketp = bracket;
closed = numbra = 0;
if (*sp == '^') {
circf++;
sp++;
}
if (wflag)
*ep++ = 14;
for (;;) {
if (ep >= &expbuf[256])
goto cerror;
if ((c = *sp++) != '*')
lastep = ep;
switch (c) {

case '\0':
if (wflag)
*ep++ = 15;
*ep++ = 11;
return;

case '.':
*ep++ = 4;
continue;

case '*':
if (lastep==0 || *lastep==1 || *lastep==12 ||
*lastep == 14 || *lastep == 15)
goto defchar;
*lastep |= 01;
continue;

case '$':
if (*sp != '\0')
goto defchar;
*ep++ = 10;
continue;

case '[':
if(&ep[17] >= &expbuf[256])
goto cerror;
*ep++ = 6;
neg = 0;
if((c = *sp++) == '^') {
neg = 1;
c = *sp++;
}
cstart = sp;
do {
if (c=='\0')
goto cerror;
if (c=='-' && sp>cstart && *sp!=']') {
for (c = sp[-2]; c<*sp; c++)
ep[c>>3] |= bittab[c&07];
sp++;
}
ep[c>>3] |= bittab[c&07];
} while((c = *sp++) != ']');
if(neg) {
for(cclcnt = 0; cclcnt < 16; cclcnt++)
ep[cclcnt] ^= -1;
ep[0] &= 0376;
}

ep += 16;

continue;

case '\\':
if((c = *sp++) == 0)
goto cerror;
if(c == '<') {
*ep++ = 14;
continue;
}
if(c == '>') {
*ep++ = 15;
continue;
}
if(c == '(') {
if(numbra >= 9) {
goto cerror;
}
*bracketp++ = numbra;
*ep++ = 1;
*ep++ = numbra++;
continue;
}
if(c == ')') {
if(bracketp <= bracket) {
goto cerror;
}
*ep++ = 12;
*ep++ = *--bracketp;
closed++;
continue;
}

if(c >= '1' && c <= '9') {
if((c -= '1') >= closed)
goto cerror;
*ep++ = 18;
*ep++ = c;
continue;
}

defchar:
default:
*ep++ = 2;
*ep++ = c;
}
}
cerror:
errexit("grep: RE error\n", (char *)0);
}

int errexit(){return 0;}
int main(){compile("test");return 0;}
