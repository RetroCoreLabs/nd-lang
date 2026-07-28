/*
 * nd500-mkproto - Modern C port of NDIX mkproto.c (baseline/etc/mkproto.c 3.1 87/12/15)
 *
 * Populates an already-mkfs'd ND-500 4.3BSD FFS image from a prototype spec:
 * creates directories, copies regular files from host files, and creates
 * character/block special nodes.
 *
 * The ND-500 is a 32-bit BIG-ENDIAN machine.  On-disk fields are 32-bit
 * (daddr_t / long / pointer) or 16-bit (short) big-endian, byte-packed with
 * no host padding.  This port compiles on a little-endian x86-64 host with
 * gcc but reads and writes the exact big-endian on-disk layout.  All on-disk
 * structures are (de)serialized field by field; host structs are never
 * read or written directly.
 *
 * The image produced by nd500-mkfs wraps the FFS partition inside a raw disk
 * image at sector BLKZERO=90.  nd500-mkproto operates in place on that image,
 * offsetting every file-system block access by BLKZERO sectors.
 *
 * usage: nd500-mkproto <image> <protofile>
 *
 * Proto format (recursive), matching the original mkproto.c tokenizer:
 *   <mode> <uid> <gid> [ <content> ]
 * where <mode> is a 6-char field: type in {-,b,c,d}, then u/-, g/-, then
 * three octal permission digits (e.g. "d--755", "---755", "c--666").
 *   - IFREG (-): content is a host filename to copy in.
 *   - IFDIR (d): content is a list of "name <spec>" pairs terminated by "$".
 *   - IFCHR/IFBLK (c/b): content is "major minor".
 *
 * ASCII only.  No unicode in source or comments (legacy toolchain rules).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>

/* ---- constants (from h/param.h, h/fs.h, h/inode.h, h/dir.h) ---- */
#define DEV_BSIZE    1024
#define DEV_BSHIFT   10
#define MAXBSIZE     8192
#define MAXFRAG      8
#define NBBY         8
#define SBSIZE       8192
#define BBSIZE       8192
#define SBLOCK       (BBSIZE / DEV_BSIZE)   /* 8 */
#define FS_MAGIC     0x011954
#define CG_MAGIC     0x090255
#define ROOTINO      2
#define NRPOS        8
#define MAXIPG       2048
#define MAXCPG       32
#define NDADDR       12
#define NIADDR       3
#define DIRBLKSIZ    DEV_BSIZE
#define MAXNAMLEN    255
#define SZ_DINODE    128
#define FS_MAGIC_OFF 1372
#define CG_FREE_OFF  984

/* mode / type bits (h/inode.h) */
#define IFMT   0170000
#define IFCHR  0020000
#define IFDIR  0040000
#define IFBLK  0060000
#define IFREG  0100000
#define ISUID  04000
#define ISGID  02000

#define BLKZERO 90     /* raw sector where FFS partition begins in the image */

/* ---- big-endian byte helpers ---- */
static void put32(uint8_t *b, int off, uint32_t v)
{
    b[off + 0] = (uint8_t)(v >> 24); b[off + 1] = (uint8_t)(v >> 16);
    b[off + 2] = (uint8_t)(v >> 8);  b[off + 3] = (uint8_t)(v);
}
static void put16(uint8_t *b, int off, uint16_t v)
{
    b[off + 0] = (uint8_t)(v >> 8); b[off + 1] = (uint8_t)(v);
}
static uint32_t get32(const uint8_t *b, int off)
{
    return ((uint32_t)b[off] << 24) | ((uint32_t)b[off + 1] << 16) |
           ((uint32_t)b[off + 2] << 8) | (uint32_t)b[off + 3];
}
static uint16_t get16(const uint8_t *b, int off)
{
    return (uint16_t)(((uint16_t)b[off] << 8) | (uint16_t)b[off + 1]);
}

/* ---- super-block state (subset actually used) ---- */
struct fsstate {
    int32_t  fs_sblkno, fs_cblkno, fs_iblkno, fs_dblkno;
    int32_t  fs_cgoffset;
    uint32_t fs_cgmask;
    int32_t  fs_size, fs_bsize, fs_fsize, fs_frag;
    uint32_t fs_bmask, fs_fmask;
    int32_t  fs_bshift, fs_fshift, fs_fragshift, fs_fsbtodb;
    int32_t  fs_nindir, fs_inopb, fs_nspf;
    int32_t  fs_csaddr, fs_cssize, fs_cgsize;
    int32_t  fs_ntrak, fs_nsect, fs_spc;
    int32_t  fs_ipg, fs_fpg, fs_ncg;
    int32_t  cs_ndir, cs_nbfree, cs_nifree, cs_nffree;   /* fs_cstotal */
    int32_t  fs_magic;
};

static struct fsstate fs;

/* image buffer + FS base offset */
static uint8_t *img = NULL;
static long     imgsize = 0;
static long     base = 0;            /* BLKZERO * DEV_BSIZE */
static uint8_t  sbraw[SBSIZE];       /* raw super-block bytes */
static int32_t (*fscs)[4] = NULL;    /* [ncg][4] summary */
static int      errs = 0;
static int      ino = 10;            /* running inode counter */
static FILE    *proto = NULL;
static char     token[BUFSIZ];

/* ---- macro-equivalent helpers ---- */
static int howmany(int x, int y) { return (x + (y - 1)) / y; }
static int roundup_(int x, int y) { return ((x + (y - 1)) / y) * y; }
static int numfrags(int loc)   { return loc >> fs.fs_fshift; }
static int INOPB(void)         { return fs.fs_inopb; }
static int NINDIR(void)        { return fs.fs_nindir; }
static int fsbtodb(int b)      { return b << fs.fs_fsbtodb; }
static int btodb_(int b)       { return (int)((uint32_t)b >> DEV_BSHIFT); }
static int cgbase(int c)       { return fs.fs_fpg * c; }
static int cgstart(int c)      { return cgbase(c) + fs.fs_cgoffset * (int)(c & ~fs.fs_cgmask); }
static int cgtod(int c)        { return cgstart(c) + fs.fs_cblkno; }
static int cgimin(int c)       { return cgstart(c) + fs.fs_iblkno; }
static int itog(int x)         { return x / fs.fs_ipg; }
static int itoo(int x)         { return x % INOPB(); }
static int itod(int x)         { return cgimin(itog(x)) + ((x % fs.fs_ipg) / INOPB() << fs.fs_fragshift); }
static uint32_t fragroundup(int size) { return (uint32_t)(size + fs.fs_fsize - 1) & fs.fs_fmask; }
static int blkoff(int loc)     { return (int)((uint32_t)loc & ~fs.fs_bmask); }
static int cbtocylno(int bno)  { return (bno * fs.fs_nspf) / fs.fs_spc; }
static int cbtorpos(int bno)   { return (bno * fs.fs_nspf) % fs.fs_nsect * NRPOS / fs.fs_nsect; }

/* ---- part[] block I/O (bno in DEV_BSIZE sectors, offset by BLKZERO) ---- */
static void wtfs(int bno, int size, const uint8_t *buf)
{
    long off = base + (long)bno * DEV_BSIZE;
    if (off < 0 || off + size > imgsize) {
        fprintf(stderr, "wtfs out of range: bno=%d size=%d\n", bno, size); exit(1);
    }
    memcpy(img + off, buf, (size_t)size);
}
static void rdfs(int bno, int size, uint8_t *buf)
{
    long off = base + (long)bno * DEV_BSIZE;
    if (off < 0 || off + size > imgsize) {
        fprintf(stderr, "rdfs out of range: bno=%d size=%d\n", bno, size); exit(1);
    }
    memcpy(buf, img + off, (size_t)size);
}

/* ---- fs_frag==8 block-map primitives ---- */
static int  isblock(const uint8_t *cg_free, int h) { return cg_free[h] == 0xff; }
static void clrblock(uint8_t *cg_free, int h) { cg_free[h] = 0; }
static void setbit(uint8_t *a, int i) { a[i / 8] |= (uint8_t)(1 << (i % 8)); }

/* ---- cylinder-group in-core representation ---- */
struct cgstate {
    int32_t cg_time, cg_cgx;
    int16_t cg_ncyl, cg_niblk;
    int32_t cg_ndblk;
    int32_t cg_cs[4];
    int32_t cg_rotor, cg_frotor, cg_irotor;
    int32_t cg_frsum[MAXFRAG];
    int32_t cg_btot[MAXCPG];
    int16_t cg_b[MAXCPG][NRPOS];
    uint8_t cg_iused[MAXIPG / NBBY];
    int32_t cg_magic;
    uint8_t cg_free[MAXBSIZE];
};

static void serialize_cg(const struct cgstate *acg, uint8_t *b)
{
    int k, c, r, o;
    memset(b, 0, MAXBSIZE);
    put32(b, 8, (uint32_t)acg->cg_time);
    put32(b, 12, (uint32_t)acg->cg_cgx);
    put16(b, 16, (uint16_t)acg->cg_ncyl);
    put16(b, 18, (uint16_t)acg->cg_niblk);
    put32(b, 20, (uint32_t)acg->cg_ndblk);
    for (k = 0; k < 4; k++) put32(b, 24 + 4 * k, (uint32_t)acg->cg_cs[k]);
    put32(b, 40, (uint32_t)acg->cg_rotor);
    put32(b, 44, (uint32_t)acg->cg_frotor);
    put32(b, 48, (uint32_t)acg->cg_irotor);
    for (k = 0; k < MAXFRAG; k++) put32(b, 52 + 4 * k, (uint32_t)acg->cg_frsum[k]);
    for (k = 0; k < MAXCPG; k++)  put32(b, 84 + 4 * k, (uint32_t)acg->cg_btot[k]);
    o = 212;
    for (c = 0; c < MAXCPG; c++)
        for (r = 0; r < NRPOS; r++) { put16(b, o, (uint16_t)acg->cg_b[c][r]); o += 2; }
    memcpy(b + 724, acg->cg_iused, 256);
    put32(b, 980, (uint32_t)acg->cg_magic);
    memcpy(b + CG_FREE_OFF, acg->cg_free, (size_t)(fs.fs_bsize - CG_FREE_OFF));
}

static void deserialize_cg(const uint8_t *buf, int len, struct cgstate *acg)
{
    int k, c, r, o, freelen;
    memset(acg, 0, sizeof(*acg));
    acg->cg_time = (int32_t)get32(buf, 8);
    acg->cg_cgx = (int32_t)get32(buf, 12);
    acg->cg_ncyl = (int16_t)get16(buf, 16);
    acg->cg_niblk = (int16_t)get16(buf, 18);
    acg->cg_ndblk = (int32_t)get32(buf, 20);
    for (k = 0; k < 4; k++) acg->cg_cs[k] = (int32_t)get32(buf, 24 + 4 * k);
    acg->cg_rotor = (int32_t)get32(buf, 40);
    acg->cg_frotor = (int32_t)get32(buf, 44);
    acg->cg_irotor = (int32_t)get32(buf, 48);
    for (k = 0; k < MAXFRAG; k++) acg->cg_frsum[k] = (int32_t)get32(buf, 52 + 4 * k);
    for (k = 0; k < MAXCPG; k++)  acg->cg_btot[k] = (int32_t)get32(buf, 84 + 4 * k);
    o = 212;
    for (c = 0; c < MAXCPG; c++)
        for (r = 0; r < NRPOS; r++) { acg->cg_b[c][r] = (int16_t)get16(buf, o); o += 2; }
    memcpy(acg->cg_iused, buf + 724, 256);
    acg->cg_magic = (int32_t)get32(buf, 980);
    freelen = len - CG_FREE_OFF;
    if (freelen > 0) {
        if (freelen > (int)sizeof(acg->cg_free)) freelen = (int)sizeof(acg->cg_free);
        memcpy(acg->cg_free, buf + CG_FREE_OFF, (size_t)freelen);
    }
}

/* ---- inode ---- */
struct inode {
    int32_t  i_number;
    uint16_t i_mode;
    int16_t  i_nlink;
    uint16_t i_uid, i_gid;
    int32_t  i_size;
    int32_t  i_atime, i_mtime, i_ctime;
    int32_t  i_db[NDADDR];
    int32_t  i_ib[NIADDR];
    int32_t  i_blocks;
    int32_t  i_rdev;
};

static void serialize_dinode(const struct inode *n, uint8_t *b)
{
    int k;
    memset(b, 0, SZ_DINODE);
    put16(b, 0, n->i_mode);
    put16(b, 2, (uint16_t)n->i_nlink);
    put16(b, 4, n->i_uid);
    put16(b, 6, n->i_gid);
    put32(b, 8, (uint32_t)n->i_size); put32(b, 12, 0);
    put32(b, 16, (uint32_t)n->i_atime); put32(b, 20, 0);
    put32(b, 24, (uint32_t)n->i_mtime); put32(b, 28, 0);
    put32(b, 32, (uint32_t)n->i_ctime); put32(b, 36, 0);
    /* i_rdev aliases i_db[0] for special files */
    for (k = 0; k < NDADDR; k++) put32(b, 40 + 4 * k, (uint32_t)n->i_db[k]);
    for (k = 0; k < NIADDR; k++) put32(b, 88 + 4 * k, (uint32_t)n->i_ib[k]);
    put32(b, 100, 0);
    put32(b, 104, (uint32_t)n->i_blocks);
}

/* ---- directory entry sizing ---- */
static int DIRSIZ(int namlen) { return 8 + ((namlen + 1 + 3) & ~3); }

/* blksize(fs, ip, lbn) */
static int blksize(const struct inode *ip, int lbn)
{
    if (lbn >= NDADDR || ip->i_size >= ((lbn + 1) << fs.fs_bshift))
        return fs.fs_bsize;
    return (int)fragroundup(blkoff(ip->i_size));
}

/* ---- proto tokenizer (matches original getstr/getnum/gmode) ---- */
static void getstr(void)
{
    int i, c;
loop:
    c = getc(proto);
    switch (c) {
    case ' ': case '\t': case '\n': goto loop;
    case EOF: fprintf(stderr, "Unexpected EOF\n"); exit(1);
    case ':':
        while (getc(proto) != '\n') ;
        goto loop;
    }
    i = 0;
    do {
        token[i++] = (char)c;
        c = getc(proto);
    } while (c != ' ' && c != '\t' && c != '\n' && c != '\0' && c != EOF);
    token[i] = 0;
}

static long getnum(void)
{
    int i, c;
    long n;
    getstr();
    n = 0;
    for (i = 0; (c = token[i]) != 0; i++) {
        if (c < '0' || c > '9') {
            fprintf(stderr, "%s: bad number\n", token);
            errs++;
            return 0;
        }
        n = n * 10 + (c - '0');
    }
    return n;
}

static int gmode(char c, const char *s, int m0, int m1, int m2, int m3)
{
    int i;
    int m[4]; m[0] = m0; m[1] = m1; m[2] = m2; m[3] = m3;
    for (i = 0; s[i]; i++)
        if (c == s[i])
            return m[i];
    fprintf(stderr, "%c/%s: bad mode\n", c, token);
    errs++;
    return 0;
}

/* ---- allocation (mkproto style: returns absolute fs block number) ---- */
static int alloc(int size)
{
    static uint8_t cgbuf[MAXBSIZE];
    static int cg = 0;
    struct cgstate acg;
    int d, i, frag;

again:
    rdfs(fsbtodb(cgtod(cg)), fs.fs_cgsize, cgbuf);
    deserialize_cg(cgbuf, fs.fs_cgsize, &acg);
    if (acg.cg_magic != CG_MAGIC) { fprintf(stderr, "cg %d: bad magic\n", cg); return 0; }
    if (acg.cg_cs[1] == 0) {
        cg++;
        if (cg >= fs.fs_ncg) { fprintf(stderr, "ran out of space\n"); return 0; }
        goto again;
    }
    for (d = 0; d < acg.cg_ndblk; d += fs.fs_frag)
        if (isblock(acg.cg_free, d / fs.fs_frag)) break;
    if (d >= acg.cg_ndblk) { fprintf(stderr, "can't find block in cyl %d\n", cg); return 0; }

    clrblock(acg.cg_free, d / fs.fs_frag);
    acg.cg_cs[1]--; fs.cs_nbfree--; fscs[cg][1]--;
    acg.cg_btot[cbtocylno(d)]--;
    acg.cg_b[cbtocylno(d)][cbtorpos(d)]--;
    if (size != fs.fs_bsize) {
        frag = howmany(size, fs.fs_fsize);
        fscs[cg][3] += fs.fs_frag - frag;
        fs.cs_nffree += fs.fs_frag - frag;
        acg.cg_cs[3] += fs.fs_frag - frag;
        acg.cg_frsum[fs.fs_frag - frag]++;
        for (i = frag; i < fs.fs_frag; i++) setbit(acg.cg_free, d + i);
    }
    serialize_cg(&acg, cgbuf);
    wtfs(fsbtodb(cgtod(cg)), fs.fs_cgsize, cgbuf);
    return acg.cg_cgx * fs.fs_fpg + d;
}

/* allocate an inode number and mark it used */
static void ialloc(struct inode *ip)
{
    static uint8_t cgbuf[MAXBSIZE];
    struct cgstate acg;
    int c;

    ip->i_number = ++ino;
    c = itog(ip->i_number);
    rdfs(fsbtodb(cgtod(c)), fs.fs_cgsize, cgbuf);
    deserialize_cg(cgbuf, fs.fs_cgsize, &acg);
    if (acg.cg_magic != CG_MAGIC) { fprintf(stderr, "cg %d: bad magic\n", c); exit(1); }
    if (ip->i_mode & IFDIR) { acg.cg_cs[0]++; fs.cs_ndir++; fscs[c][0]++; }
    acg.cg_cs[2]--;
    setbit(acg.cg_iused, ip->i_number);
    serialize_cg(&acg, cgbuf);
    wtfs(fsbtodb(cgtod(c)), fs.fs_cgsize, cgbuf);
    fs.cs_nifree--; fscs[c][2]--;
    if (ip->i_number >= fs.fs_ipg * fs.fs_ncg) {
        fprintf(stderr, "inode value out of range (%d)\n", ip->i_number);
        exit(1);
    }
}

/* write a data/dir block; record its block number in ib[] */
static int newblk(uint8_t *buf, int *aibc, int32_t *ib, int size)
{
    int bno = alloc(size);
    wtfs(fsbtodb(bno), fs.fs_bsize, buf);
    memset(buf, 0, (size_t)fs.fs_bsize);
    ib[(*aibc)++] = bno;
    if (*aibc >= NINDIR()) {
        fprintf(stderr, "indirect block full\n");
        errs++;
        *aibc = 0;
    }
    return size;
}

/* write inode to disk, building a single indirect block if needed */
static void iput(struct inode *ip, int *aibc, int32_t *ib)
{
    static uint8_t blkbuf[MAXBSIZE];
    static uint8_t ibbuf[MAXBSIZE];
    uint8_t dn[SZ_DINODE];
    int d, i, o;
    int32_t now = (int32_t)time((time_t *)0);

    ip->i_atime = ip->i_mtime = ip->i_ctime = now;
    switch (ip->i_mode & IFMT) {
    case IFDIR:
    case IFREG:
        for (i = 0; i < *aibc; i++) {
            if (i >= NDADDR) break;
            ip->i_db[i] = ib[i];
        }
        if (*aibc > NDADDR) {
            ip->i_ib[0] = alloc(fs.fs_bsize);
            ip->i_blocks += btodb_(fs.fs_bsize);
            for (i = 0; i < NINDIR() - NDADDR; i++) {
                ib[i] = ib[i + NDADDR];
                ib[i + NDADDR] = 0;
            }
            memset(ibbuf, 0, (size_t)fs.fs_bsize);
            for (i = 0; i < NINDIR(); i++) put32(ibbuf, 4 * i, (uint32_t)ib[i]);
            wtfs(fsbtodb(ip->i_ib[0]), fs.fs_bsize, ibbuf);
        }
        break;
    case IFBLK:
    case IFCHR:
        break;
    default:
        fprintf(stderr, "bad mode %o\n", ip->i_mode);
        exit(1);
    }
    d = fsbtodb(itod(ip->i_number));
    rdfs(d, fs.fs_bsize, blkbuf);
    serialize_dinode(ip, dn);
    o = itoo(ip->i_number) * SZ_DINODE;
    memcpy(blkbuf + o, dn, SZ_DINODE);
    wtfs(d, fs.fs_bsize, blkbuf);
}

/* add a directory entry (ino, name) into directory block buf */
static void entry(struct inode *ip, int inum, const char *str, uint8_t *buf)
{
    int odp, dp, oldsize, newsize, spacefree, namlen;

    odp = dp = 0;
    while (dp < ip->i_size) {
        odp = dp;
        dp = dp + (int)get16(buf, dp + 4);
    }
    if (odp != dp)
        oldsize = DIRSIZ((int)get16(buf, odp + 6));
    else
        oldsize = 0;
    spacefree = (int)get16(buf, odp + 4) - oldsize;
    dp = odp + oldsize;
    namlen = (int)strlen(str);
    put32(buf, dp, (uint32_t)inum);
    put16(buf, dp + 6, (uint16_t)namlen);
    newsize = DIRSIZ(namlen);
    if (spacefree >= newsize) {
        put16(buf, odp + 4, (uint16_t)oldsize);
        put16(buf, dp + 4, (uint16_t)spacefree);
    } else {
        dp = odp + (int)get16(buf, odp + 4);
        if (dp >= fs.fs_bsize) { fprintf(stderr, "directory too large\n"); exit(1); }
        put32(buf, dp, (uint32_t)inum);
        put16(buf, dp + 6, (uint16_t)namlen);
        put16(buf, dp + 4, (uint16_t)DIRBLKSIZ);
    }
    strcpy((char *)buf + dp + 8, str);
    ip->i_size = dp + newsize;
}

/* recursively build the tree from the proto file */
static void descend(struct inode *par)
{
    struct inode in;
    int ibc = 0;
    int i, f, c;
    static uint8_t inosbuf[MAXBSIZE];
    int32_t ib[MAXBSIZE / 4];
    uint8_t buf[MAXBSIZE];

    memset(&in, 0, sizeof(in));
    getstr();
    in.i_mode = (uint16_t)gmode(token[0], "-bcd", IFREG, IFBLK, IFCHR, IFDIR);
    in.i_mode |= (uint16_t)gmode(token[1], "-u", 0, ISUID, 0, 0);
    in.i_mode |= (uint16_t)gmode(token[2], "-g", 0, ISGID, 0, 0);
    for (i = 3; i < 6; i++) {
        c = token[i];
        if (c < '0' || c > '7') {
            fprintf(stderr, "%c/%s: bad octal mode digit\n", c, token);
            errs++;
            c = '0';
        }
        in.i_mode |= (uint16_t)((c - '0') << (15 - 3 * i));
    }
    in.i_uid = (uint16_t)getnum();
    in.i_gid = (uint16_t)getnum();

    memset(buf, 0, (size_t)fs.fs_bsize);
    for (i = 0; i < NINDIR(); i++) ib[i] = 0;
    in.i_nlink = 1;
    in.i_size = 0;
    in.i_blocks = 0;

    if (par != NULL) {
        ialloc(&in);
    } else {
        par = &in;
        i = itod(ROOTINO);
        rdfs(fsbtodb(i), fs.fs_bsize, inosbuf);
        {
            int doff = (ROOTINO % INOPB()) * SZ_DINODE;
            in.i_number = ROOTINO;
            in.i_nlink = (int16_t)get16(inosbuf, doff + 2);
            in.i_size = (int32_t)get32(inosbuf, doff + 8);
            in.i_blocks = btodb_(roundup_(in.i_size, fs.fs_fsize));
            in.i_db[0] = (int32_t)get32(inosbuf, doff + 40);
        }
        rdfs(fsbtodb(in.i_db[0]), fs.fs_bsize, buf);
    }

    switch (in.i_mode & IFMT) {
    case IFREG:
        getstr();
        f = open(token, 0);
        if (f < 0) {
            fprintf(stderr, "%s: cannot open\n", token);
            errs++;
            break;
        }
        while ((i = (int)read(f, buf, (size_t)fs.fs_bsize)) > 0) {
            in.i_size += i;
            in.i_blocks += btodb_(newblk(buf, &ibc, ib, blksize(&in, ibc)));
        }
        close(f);
        break;

    case IFBLK:
    case IFCHR:
        i = (int)(getnum() & 0377);
        f = (int)(getnum() & 0377);
        in.i_rdev = (i << 8) | f;
        in.i_db[0] = in.i_rdev;     /* i_rdev aliases i_db[0] */
        break;

    case IFDIR:
        if (in.i_number != ROOTINO) {
            par->i_nlink++;
            in.i_nlink++;
            entry(&in, in.i_number, ".", buf);
            entry(&in, par->i_number, "..", buf);
        }
        for (;;) {
            getstr();
            if (token[0] == '$' && token[1] == '\0') break;
            entry(&in, ino + 1, token, buf);
            descend(&in);
        }
        if (in.i_number != ROOTINO)
            in.i_blocks += btodb_(newblk(buf, &ibc, ib, blksize(&in, 0)));
        else
            wtfs(fsbtodb(in.i_db[0]), fs.fs_bsize, buf);
        break;
    }
    iput(&in, &ibc, ib);
}

/* ---- read super-block fields we need ---- */
static void read_superblock(void)
{
    rdfs(SBLOCK, SBSIZE, sbraw);
    fs.fs_magic = (int32_t)get32(sbraw, FS_MAGIC_OFF);
    if (fs.fs_magic != FS_MAGIC) {
        fprintf(stderr, "bad super-block magic 0x%x (expected 0x%x) - not an nd500-mkfs image?\n",
                (unsigned)fs.fs_magic, FS_MAGIC);
        exit(1);
    }
    fs.fs_sblkno = (int32_t)get32(sbraw, 8);
    fs.fs_cblkno = (int32_t)get32(sbraw, 12);
    fs.fs_iblkno = (int32_t)get32(sbraw, 16);
    fs.fs_dblkno = (int32_t)get32(sbraw, 20);
    fs.fs_cgoffset = (int32_t)get32(sbraw, 24);
    fs.fs_cgmask = get32(sbraw, 28);
    fs.fs_size = (int32_t)get32(sbraw, 36);
    fs.fs_ncg = (int32_t)get32(sbraw, 44);
    fs.fs_bsize = (int32_t)get32(sbraw, 48);
    fs.fs_fsize = (int32_t)get32(sbraw, 52);
    fs.fs_frag = (int32_t)get32(sbraw, 56);
    fs.fs_bmask = get32(sbraw, 72);
    fs.fs_fmask = get32(sbraw, 76);
    fs.fs_bshift = (int32_t)get32(sbraw, 80);
    fs.fs_fshift = (int32_t)get32(sbraw, 84);
    fs.fs_fragshift = (int32_t)get32(sbraw, 96);
    fs.fs_fsbtodb = (int32_t)get32(sbraw, 100);
    fs.fs_nindir = (int32_t)get32(sbraw, 116);
    fs.fs_inopb = (int32_t)get32(sbraw, 120);
    fs.fs_nspf = (int32_t)get32(sbraw, 124);
    fs.fs_csaddr = (int32_t)get32(sbraw, 152);
    fs.fs_cssize = (int32_t)get32(sbraw, 156);
    fs.fs_cgsize = (int32_t)get32(sbraw, 160);
    fs.fs_ntrak = (int32_t)get32(sbraw, 164);
    fs.fs_nsect = (int32_t)get32(sbraw, 168);
    fs.fs_spc = (int32_t)get32(sbraw, 172);
    fs.fs_ipg = (int32_t)get32(sbraw, 184);
    fs.fs_fpg = (int32_t)get32(sbraw, 188);
    fs.cs_ndir = (int32_t)get32(sbraw, 192);
    fs.cs_nbfree = (int32_t)get32(sbraw, 196);
    fs.cs_nifree = (int32_t)get32(sbraw, 200);
    fs.cs_nffree = (int32_t)get32(sbraw, 204);
}

int main(int argc, char *argv[])
{
    int fd, i, n;
    long sz;

    if (argc != 3) {
        fprintf(stderr, "usage: %s <image> <protofile>\n", argv[0]);
        return 1;
    }

    /* load the whole image into memory */
    fd = open(argv[1], O_RDWR);
    if (fd < 0) { perror(argv[1]); return 1; }
    sz = lseek(fd, 0, SEEK_END);
    if (sz <= 0) { fprintf(stderr, "%s: empty or unseekable\n", argv[1]); return 1; }
    lseek(fd, 0, SEEK_SET);
    img = malloc((size_t)sz);
    if (!img) { fprintf(stderr, "out of memory\n"); return 1; }
    if (read(fd, img, (size_t)sz) != sz) { perror("read"); return 1; }
    imgsize = sz;
    base = (long)BLKZERO * DEV_BSIZE;

    read_superblock();

    /* read the cylinder-group summary area */
    fscs = calloc((size_t)fs.fs_ncg, sizeof(*fscs));
    if (!fscs) { fprintf(stderr, "out of memory\n"); return 1; }
    {
        static uint8_t csbuf[MAXBSIZE * 2];
        int off = 0, k, j;
        (void)off;
        for (i = 0; i < fs.fs_cssize; i += fs.fs_bsize) {
            n = (fs.fs_cssize - i < fs.fs_bsize) ? (fs.fs_cssize - i) : fs.fs_bsize;
            rdfs(fsbtodb(fs.fs_csaddr + numfrags(i)), n, csbuf + i);
        }
        for (k = 0; k < fs.fs_ncg; k++)
            for (j = 0; j < 4; j++)
                fscs[k][j] = (int32_t)get32(csbuf, 16 * k + 4 * j);
    }

    proto = fopen(argv[2], "r");
    if (!proto) { perror(argv[2]); return 1; }

    descend(NULL);

    /* write back super-block cstotal */
    put32(sbraw, 192, (uint32_t)fs.cs_ndir);
    put32(sbraw, 196, (uint32_t)fs.cs_nbfree);
    put32(sbraw, 200, (uint32_t)fs.cs_nifree);
    put32(sbraw, 204, (uint32_t)fs.cs_nffree);
    wtfs(SBLOCK, SBSIZE, sbraw);

    /* write back the cylinder-group summary area */
    {
        static uint8_t csbuf[MAXBSIZE * 2];
        int k, j;
        memset(csbuf, 0, sizeof(csbuf));
        for (k = 0; k < fs.fs_ncg; k++)
            for (j = 0; j < 4; j++)
                put32(csbuf, 16 * k + 4 * j, (uint32_t)fscs[k][j]);
        for (i = 0; i < fs.fs_cssize; i += fs.fs_bsize) {
            n = (fs.fs_cssize - i < fs.fs_bsize) ? (fs.fs_cssize - i) : fs.fs_bsize;
            wtfs(fsbtodb(fs.fs_csaddr + numfrags(i)), n, csbuf + i);
        }
    }

    fclose(proto);

    /* flush the modified image back to disk */
    lseek(fd, 0, SEEK_SET);
    if (write(fd, img, (size_t)imgsize) != imgsize) { perror("write"); return 1; }
    close(fd);
    free(img);
    free(fscs);
    return errs;
}
