/*
 * nd500-mkfs - Modern C port of NDIX mkfs.c (baseline/etc/mkfs.c 3.1 87/12/15)
 *
 * Creates an EMPTY ND-500 4.3BSD FFS image (root inode 2 + lost+found inode 3).
 *
 * The ND-500 is a 32-bit BIG-ENDIAN machine.  On-disk fields are 32-bit
 * (daddr_t / long / pointer) or 16-bit (short) big-endian, byte-packed with
 * no host padding and no 64-bit longs.  This port compiles on a little-endian
 * x86-64 host with gcc but emits the exact big-endian on-disk layout the
 * ND-500 kernel expects.  Every on-disk structure is serialized field by
 * field into a byte buffer at explicit offsets; host structs are never
 * written directly.
 *
 * This is a faithful reimplementation of the original algorithm (initcg,
 * fsinit, alloc, iput) and the byte layout verified against the real
 * rootfs.img.
 *
 * usage: nd500-mkfs special fssize nsect ntrak bsize fsize cpg minfree rps nbpi outfile
 *
 * The FFS partition is placed at raw sector BLKZERO=90 (DEV_BSIZE=1024) in
 * the output image, matching the NDIX disk layout.
 *
 * ASCII only.  No unicode in source or comments (legacy toolchain rules).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>

/* ---- constants (from h/param.h, h/fs.h, h/inode.h, h/dir.h) ---- */
#define DEV_BSIZE    1024
#define DEV_BSHIFT   10
#define MAXBSIZE     8192
#define MAXFRAG      8
#define NBBY         8
#define BBSIZE       8192
#define SBSIZE       8192
#define BBLOCK       0
#define SBLOCK       (BBLOCK + BBSIZE / DEV_BSIZE)   /* 8 */
#define FS_MAGIC     0x011954
#define CG_MAGIC     0x090255
#define ROOTINO      2
#define LOSTFOUNDINO 3
#define NRPOS        8
#define MAXIPG       2048
#define MAXCPG       32
#define MAXMNTLEN    512
#define MAXCSBUFS    32
#define NDADDR       12
#define NIADDR       3
#define DIRBLKSIZ    DEV_BSIZE
#define MAXNAMLEN    255
#define SZ_DINODE    128
#define SZ_DIRECT    (4 + 2 + 2 + (MAXNAMLEN + 1))   /* 264 */
#define IFDIR        040000
#define UMASK        0755
#define NBPI         2048
#define ROTDELAY     4
#define MAXCONTIG    1

/* offsets/sizes fixed by the on-disk layout (see mkndixfs.py) */
#define FS_MAGIC_OFF 1372
#define SIZEOF_FS    1377          /* through fs_rotbl[1] */
#define SIZEOF_CG    985           /* through cg_free[1] */
#define CG_FREE_OFF  984

#define BLKZERO      90            /* raw sector where FFS partition starts */

/* ---- super-block state ---- */
struct fsstate {
    int32_t  fs_sblkno, fs_cblkno, fs_iblkno, fs_dblkno;
    int32_t  fs_cgoffset;
    uint32_t fs_cgmask;
    int32_t  fs_time, fs_size, fs_dsize, fs_ncg, fs_bsize, fs_fsize, fs_frag;
    int32_t  fs_minfree, fs_rotdelay, fs_rps;
    uint32_t fs_bmask, fs_fmask;
    int32_t  fs_bshift, fs_fshift, fs_maxcontig, fs_maxbpg, fs_fragshift, fs_fsbtodb;
    int32_t  fs_sbsize;
    uint32_t fs_csmask;
    int32_t  fs_csshift, fs_nindir, fs_inopb, fs_nspf;
    int32_t  fs_sparecon[6];
    int32_t  fs_csaddr, fs_cssize, fs_cgsize, fs_ntrak, fs_nsect, fs_spc, fs_ncyl;
    int32_t  fs_cpg, fs_ipg, fs_fpg;
    int32_t  cs_ndir, cs_nbfree, cs_nifree, cs_nffree;   /* fs_cstotal */
    int32_t  fs_cgrotor, fs_cpc, fs_magic;
    int16_t  fs_postbl[MAXCPG][NRPOS];
    uint8_t  fs_rotbl[SBSIZE - FS_MAGIC_OFF - 4];         /* remainder of sb */
};

static struct fsstate fs;

/* image / summary buffers */
static uint8_t *part = NULL;
static int32_t  partsize = 0;
static int32_t (*fscs)[4] = NULL;   /* [ncg][4] cs_ndir,nbfree,nifree,nffree */

/* ---- big-endian byte helpers ---- */
static void put32(uint8_t *b, int off, uint32_t v)
{
    b[off + 0] = (uint8_t)(v >> 24);
    b[off + 1] = (uint8_t)(v >> 16);
    b[off + 2] = (uint8_t)(v >> 8);
    b[off + 3] = (uint8_t)(v);
}
static void put16(uint8_t *b, int off, uint16_t v)
{
    b[off + 0] = (uint8_t)(v >> 8);
    b[off + 1] = (uint8_t)(v);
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

/* ---- macro-equivalent helpers (parameterized on global fs) ---- */
static int howmany(int x, int y) { return (x + (y - 1)) / y; }
static int roundup(int x, int y) { return ((x + (y - 1)) / y) * y; }

static int numfrags(int loc)   { return loc >> fs.fs_fshift; }
static int NSPB(void)          { return fs.fs_nspf << fs.fs_fragshift; }
static int NSPF(void)          { return fs.fs_nspf; }
static int INOPB(void)         { return fs.fs_inopb; }
static int INOPF(void)         { return fs.fs_inopb >> fs.fs_fragshift; }
static int fsbtodb(int b)      { return b << fs.fs_fsbtodb; }
static int dbtofsb(int b)      { return b >> fs.fs_fsbtodb; }
static int cgbase(int c)       { return fs.fs_fpg * c; }
static int cgstart(int c)      { return cgbase(c) + fs.fs_cgoffset * (int)(c & ~fs.fs_cgmask); }
static int cgsblock(int c)     { return cgstart(c) + fs.fs_sblkno; }
static int cgtod(int c)        { return cgstart(c) + fs.fs_cblkno; }
static int cgimin(int c)       { return cgstart(c) + fs.fs_iblkno; }
static int cgdmin(int c)       { return cgstart(c) + fs.fs_dblkno; }
static int itog(int x)         { return x / fs.fs_ipg; }
static int itoo(int x)         { return x % INOPB(); }
static int itod(int x)         { return cgimin(itog(x)) + ((x % fs.fs_ipg) / INOPB() << fs.fs_fragshift); }
static uint32_t fragroundup(int size) { return (uint32_t)(size + fs.fs_fsize - 1) & fs.fs_fmask; }
static int MAXBPG(void)        { return (NBBY * (fs.fs_bsize - SIZEOF_CG)) >> fs.fs_fragshift; }
static int MAXBLKPG(void)      { return fs.fs_fsize / 4; }
static int cbtocylno(int bno)  { return (bno * NSPF()) / fs.fs_spc; }
static int cbtorpos(int bno)   { return (bno * NSPF()) % fs.fs_nsect * NRPOS / fs.fs_nsect; }

/* ---- part[] block I/O (bno in DEV_BSIZE sectors) ---- */
static void wtfs(int bno, int size, const uint8_t *buf)
{
    int off = bno * DEV_BSIZE;
    if (off < 0 || off + size > partsize) {
        fprintf(stderr, "wtfs out of range: bno=%d size=%d\n", bno, size);
        exit(1);
    }
    memcpy(part + off, buf, (size_t)size);
}
static void rdfs(int bno, int size, uint8_t *buf)
{
    int off = bno * DEV_BSIZE;
    if (off < 0 || off + size > partsize) {
        fprintf(stderr, "rdfs out of range: bno=%d size=%d\n", bno, size);
        exit(1);
    }
    memcpy(buf, part + off, (size_t)size);
}

/* ---- fs_frag==8 block-map primitives (matches isblock/setblock/clrblock) ---- */
static void setblock(uint8_t *cg_free, int h) { cg_free[h] = 0xff; }
static void clrblock(uint8_t *cg_free, int h) { cg_free[h] = 0; }
static int  isblock(const uint8_t *cg_free, int h) { return cg_free[h] == 0xff; }
static void setbit(uint8_t *a, int i) { a[i / 8] |= (uint8_t)(1 << (i % 8)); }
static void clrbit(uint8_t *a, int i) { a[i / 8] &= (uint8_t)~(1 << (i % 8)); }

/* ---- cylinder-group in-core representation ---- */
struct cgstate {
    int32_t cg_time, cg_cgx;
    int16_t cg_ncyl, cg_niblk;
    int32_t cg_ndblk;
    int32_t cg_cs[4];        /* cs_ndir,nbfree,nifree,nffree */
    int32_t cg_rotor, cg_frotor, cg_irotor;
    int32_t cg_frsum[MAXFRAG];
    int32_t cg_btot[MAXCPG];
    int16_t cg_b[MAXCPG][NRPOS];
    uint8_t cg_iused[MAXIPG / NBBY];       /* 256 */
    int32_t cg_magic;
    uint8_t cg_free[MAXBSIZE];             /* free map (bsize-984 meaningful) */
};

/* serialize a cg into an 8192-byte buffer (big-endian, exact offsets) */
static void serialize_cg(const struct cgstate *acg, uint8_t *b)
{
    int k, c, r, o;
    memset(b, 0, MAXBSIZE);
    put32(b, 0, 0); put32(b, 4, 0);                 /* cg_link, cg_rlink */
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

/* deserialize a cg from a buffer of "len" bytes (len==fs_cgsize in alloc/iput) */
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

/* serialize the cylinder-group summary area */
static void serialize_csum(uint8_t *b)
{
    int k, j;
    memset(b, 0, (size_t)fs.fs_cssize);
    for (k = 0; k < fs.fs_ncg; k++)
        for (j = 0; j < 4; j++)
            put32(b, 16 * k + 4 * j, (uint32_t)fscs[k][j]);
}

/* serialize the super-block into an SBSIZE buffer (big-endian, exact offsets) */
static void serialize_fs(uint8_t *b)
{
    int off, k, c, r;
    memset(b, 0, SBSIZE);
    off = 8;                                   /* skip fs_link, fs_rlink */
#define L(v)  do { put32(b, off, (uint32_t)(int32_t)(v)); off += 4; } while (0)
#define LU(v) do { put32(b, off, (uint32_t)(v)); off += 4; } while (0)
    LU(fs.fs_sblkno); LU(fs.fs_cblkno); LU(fs.fs_iblkno); LU(fs.fs_dblkno);
    L(fs.fs_cgoffset); LU(fs.fs_cgmask); L(fs.fs_time); L(fs.fs_size); L(fs.fs_dsize);
    L(fs.fs_ncg); L(fs.fs_bsize); L(fs.fs_fsize); L(fs.fs_frag); L(fs.fs_minfree);
    L(fs.fs_rotdelay); L(fs.fs_rps); LU(fs.fs_bmask); LU(fs.fs_fmask); L(fs.fs_bshift);
    L(fs.fs_fshift); L(fs.fs_maxcontig); L(fs.fs_maxbpg); L(fs.fs_fragshift); L(fs.fs_fsbtodb);
    L(fs.fs_sbsize); LU(fs.fs_csmask); L(fs.fs_csshift); L(fs.fs_nindir); L(fs.fs_inopb);
    L(fs.fs_nspf);
    for (k = 0; k < 6; k++) L(fs.fs_sparecon[k]);
    LU(fs.fs_csaddr); L(fs.fs_cssize); L(fs.fs_cgsize); L(fs.fs_ntrak); L(fs.fs_nsect);
    L(fs.fs_spc); L(fs.fs_ncyl); L(fs.fs_cpg); L(fs.fs_ipg); L(fs.fs_fpg);
    L(fs.cs_ndir); L(fs.cs_nbfree); L(fs.cs_nifree); L(fs.cs_nffree);
    /* off should now be 208 (fs_fmod..fs_flags are chars at 208..211) */

    off = 212 + MAXMNTLEN;                      /* skip fs_fsmnt[MAXMNTLEN] -> 724 */
    put32(b, off, (uint32_t)fs.fs_cgrotor); off += 4;   /* 724 */
    off += 4 * MAXCSBUFS;                        /* fs_csp[] pointers -> 856 */
    put32(b, off, (uint32_t)fs.fs_cpc); off += 4;       /* 856 -> 860 */

    for (c = 0; c < MAXCPG; c++)
        for (r = 0; r < NRPOS; r++) { put16(b, off, (uint16_t)fs.fs_postbl[c][r]); off += 2; }
    /* off == FS_MAGIC_OFF (1372) */
    put32(b, off, (uint32_t)fs.fs_magic); off += 4;     /* 1372 -> 1376 */
    /* fs_rotbl bytes follow at 1376 */
    memcpy(b + off, fs.fs_rotbl, sizeof(fs.fs_rotbl));
#undef L
#undef LU
}

/* ---- inode ---- */
struct inodestate {
    int32_t  i_number;
    uint16_t i_mode;
    int16_t  i_nlink;
    int32_t  i_size;
    int32_t  i_atime, i_mtime, i_ctime;
    int32_t  i_db[NDADDR];
    int32_t  i_ib[NIADDR];
    int32_t  i_blocks;
    int32_t  i_rdev;    /* aliases i_db[0] for special files */
};

/* serialize a dinode into a 128-byte buffer (big-endian, exact offsets) */
static void serialize_dinode(const struct inodestate *n, uint8_t *b)
{
    int k;
    memset(b, 0, SZ_DINODE);
    put16(b, 0, n->i_mode);
    put16(b, 2, (uint16_t)n->i_nlink);
    put16(b, 4, 0); put16(b, 6, 0);            /* i_uid, i_gid */
    put32(b, 8, (uint32_t)n->i_size); put32(b, 12, 0);   /* quad size, val[1]=0 */
    put32(b, 16, (uint32_t)n->i_atime); put32(b, 20, 0);
    put32(b, 24, (uint32_t)n->i_mtime); put32(b, 28, 0);
    put32(b, 32, (uint32_t)n->i_ctime); put32(b, 36, 0);
    for (k = 0; k < NDADDR; k++) put32(b, 40 + 4 * k, (uint32_t)n->i_db[k]);
    for (k = 0; k < NIADDR; k++) put32(b, 88 + 4 * k, (uint32_t)n->i_ib[k]);
    put32(b, 100, 0);                          /* ic_flags */
    put32(b, 104, (uint32_t)n->i_blocks);
}

/* ---- directory building ---- */
struct dent { int32_t d_ino; int32_t d_reclen; int32_t d_namlen; const char *d_name; };

static int DIRSIZ(int namlen) { return 8 + ((namlen + 1 + 3) & ~3); }

static void emit(uint8_t *buf, int off, const struct dent *e)
{
    int n = (int)strlen(e->d_name);
    put32(buf, off, (uint32_t)e->d_ino);
    put16(buf, off + 4, (uint16_t)e->d_reclen);
    put16(buf, off + 6, (uint16_t)e->d_namlen);
    if (n > MAXNAMLEN) n = MAXNAMLEN;
    memcpy(buf + off + 8, e->d_name, (size_t)n);
}

/* build directory block(s) in buf; returns bytes used (cp) */
static int makedir(struct dent *protodir, int entries, uint8_t *buf)
{
    int i, cp = 0, spcleft = DIRBLKSIZ;
    memset(buf, 0, MAXBSIZE);
    for (i = 0; i < entries - 1; i++) {
        protodir[i].d_reclen = DIRSIZ(protodir[i].d_namlen);
        emit(buf, cp, &protodir[i]);
        cp += protodir[i].d_reclen;
        spcleft -= protodir[i].d_reclen;
    }
    i = entries - 1;
    protodir[i].d_reclen = spcleft;
    emit(buf, cp, &protodir[i]);
    cp += DIRSIZ(protodir[i].d_namlen);
    return cp;
}

/* ---- allocation ---- */
static int alloc(int size, int mode)
{
    static uint8_t cgbuf[MAXBSIZE];
    struct cgstate acg;
    int d, i, frag;

    rdfs(fsbtodb(cgtod(0)), fs.fs_cgsize, cgbuf);
    deserialize_cg(cgbuf, fs.fs_cgsize, &acg);
    if (acg.cg_magic != CG_MAGIC) { fprintf(stderr, "cg 0: bad magic\n"); exit(1); }

    for (d = 0; d < acg.cg_ndblk; d += fs.fs_frag)
        if (isblock(acg.cg_free, d / fs.fs_frag)) break;
    clrblock(acg.cg_free, d / fs.fs_frag);
    acg.cg_cs[1]--; fs.cs_nbfree--; fscs[0][1]--;
    if (mode & IFDIR) { acg.cg_cs[0]++; fs.cs_ndir++; fscs[0][0]++; }
    acg.cg_btot[cbtocylno(d)]--;
    acg.cg_b[cbtocylno(d)][cbtorpos(d)]--;
    if (size != fs.fs_bsize) {
        frag = howmany(size, fs.fs_fsize);
        fscs[0][3] += fs.fs_frag - frag;
        fs.cs_nffree += fs.fs_frag - frag;
        acg.cg_cs[3] += fs.fs_frag - frag;
        acg.cg_frsum[fs.fs_frag - frag]++;
        for (i = frag; i < fs.fs_frag; i++) setbit(acg.cg_free, d + i);
    }
    serialize_cg(&acg, cgbuf);
    wtfs(fsbtodb(cgtod(0)), fs.fs_cgsize, cgbuf);
    return d;
}

static void iput(const struct inodestate *node)
{
    static uint8_t cgbuf[MAXBSIZE];
    static uint8_t blkbuf[MAXBSIZE];
    uint8_t dn[SZ_DINODE];
    struct cgstate acg;
    int d, o;

    rdfs(fsbtodb(cgtod(0)), fs.fs_cgsize, cgbuf);
    deserialize_cg(cgbuf, fs.fs_cgsize, &acg);
    if (acg.cg_magic != CG_MAGIC) { fprintf(stderr, "cg 0: bad magic\n"); exit(1); }
    acg.cg_cs[2]--;
    setbit(acg.cg_iused, node->i_number);
    serialize_cg(&acg, cgbuf);
    wtfs(fsbtodb(cgtod(0)), fs.fs_cgsize, cgbuf);
    fs.cs_nifree--; fscs[0][2]--;
    if (node->i_number >= fs.fs_ipg * fs.fs_ncg) {
        fprintf(stderr, "fsinit: inode value out of range (%d)\n", node->i_number);
        exit(1);
    }
    d = fsbtodb(itod(node->i_number));
    rdfs(d, fs.fs_bsize, blkbuf);
    serialize_dinode(node, dn);
    o = itoo(node->i_number) * SZ_DINODE;
    memcpy(blkbuf + o, dn, SZ_DINODE);
    wtfs(d, fs.fs_bsize, blkbuf);
}

/* ---- cylinder group initialization ---- */
static void initcg(int cylno, int32_t utime)
{
    static uint8_t cgbuf[MAXBSIZE];
    static uint8_t zino[MAXIPG * SZ_DINODE];
    struct cgstate acg;
    int cs[4] = {0, 0, 0, 0};
    int cbase, dmax, dlower, dupper, d, i, j, k;
    int off;

    memset(&acg, 0, sizeof(acg));
    acg.cg_time = utime;
    acg.cg_magic = CG_MAGIC;
    acg.cg_cgx = cylno;
    acg.cg_ncyl = (int16_t)((cylno == fs.fs_ncg - 1) ? (fs.fs_ncyl % fs.fs_cpg) : fs.fs_cpg);
    acg.cg_niblk = (int16_t)fs.fs_ipg;
    acg.cg_rotor = acg.cg_frotor = acg.cg_irotor = 0;

    cbase = cgbase(cylno);
    dmax = cbase + fs.fs_fpg;
    if (dmax > fs.fs_size) dmax = fs.fs_size;
    dlower = cgsblock(cylno) - cbase;
    dupper = cgdmin(cylno) - cbase;
    acg.cg_ndblk = dmax - cbase;

    i = 0;
    while (i < fs.fs_ipg) {
        for (j = INOPB(); j > 0; j--) { clrbit(acg.cg_iused, i); i++; }
        cs[2] += INOPB();
    }
    if (cylno == 0) {
        for (k = 0; k < ROOTINO; k++) { setbit(acg.cg_iused, k); cs[2]--; }
    }

    /* zero the inode blocks for this cg */
    memset(zino, 0, (size_t)(fs.fs_ipg * SZ_DINODE));
    off = fsbtodb(cgimin(cylno)) * DEV_BSIZE;
    memcpy(part + off, zino, (size_t)(fs.fs_ipg * SZ_DINODE));

    d = 0;
    if (cylno == 0) {
        dupper += howmany(fs.fs_cssize, fs.fs_fsize);
        for (d = 0; d < dlower; d += fs.fs_frag)
            clrblock(acg.cg_free, d / fs.fs_frag);
    } else {
        for (d = 0; d < dlower; d += fs.fs_frag) {
            setblock(acg.cg_free, d / fs.fs_frag);
            cs[1]++;
            acg.cg_btot[cbtocylno(d)]++;
            acg.cg_b[cbtocylno(d)][cbtorpos(d)]++;
        }
        fs.fs_dsize += dlower;
    }
    fs.fs_dsize += acg.cg_ndblk - dupper;
    for (; d < dupper; d += fs.fs_frag)
        clrblock(acg.cg_free, d / fs.fs_frag);
    if (d > dupper) {
        acg.cg_frsum[d - dupper]++;
        for (i = d - 1; i >= dupper; i--) { setbit(acg.cg_free, i); cs[3]++; }
    }
    while ((d + fs.fs_frag) <= dmax - cbase) {
        setblock(acg.cg_free, d / fs.fs_frag);
        cs[1]++;
        acg.cg_btot[cbtocylno(d)]++;
        acg.cg_b[cbtocylno(d)][cbtorpos(d)]++;
        d += fs.fs_frag;
    }
    if (d < dmax - cbase) {
        acg.cg_frsum[dmax - cbase - d]++;
        for (; d < dmax - cbase; d++) { setbit(acg.cg_free, d); cs[3]++; }
        for (; d % fs.fs_frag != 0; d++) clrbit(acg.cg_free, d);
    }
    for (d /= fs.fs_frag; d < MAXBPG(); d++)
        clrblock(acg.cg_free, d);

    fs.cs_ndir   += cs[0];
    fs.cs_nffree += cs[3];
    fs.cs_nbfree += cs[1];
    fs.cs_nifree += cs[2];
    for (k = 0; k < 4; k++) { fscs[cylno][k] = cs[k]; acg.cg_cs[k] = cs[k]; }

    serialize_cg(&acg, cgbuf);
    wtfs(fsbtodb(cgtod(cylno)), fs.fs_bsize, cgbuf);
}

/* ---- initial file system contents ---- */
static void fsinit(int32_t utime)
{
    static uint8_t buf[MAXBSIZE];
    struct inodestate node;
    struct dent lost_found_dir[3] = {
        { LOSTFOUNDINO, SZ_DIRECT, 1, "." },
        { ROOTINO,      SZ_DIRECT, 2, ".." },
        { 0,            DIRBLKSIZ, 0, "" },
    };
    struct dent root_dir[3] = {
        { ROOTINO,      SZ_DIRECT, 1, "." },
        { ROOTINO,      SZ_DIRECT, 2, ".." },
        { LOSTFOUNDINO, SZ_DIRECT, 10, "lost+found" },
    };
    int i, sz;

    /* lost+found */
    memset(&node, 0, sizeof(node));
    node.i_atime = node.i_mtime = node.i_ctime = utime;
    makedir(lost_found_dir, 2, buf);
    for (i = DIRBLKSIZ; i < fs.fs_bsize; i += DIRBLKSIZ)
        emit(buf, i, &lost_found_dir[2]);
    node.i_number = LOSTFOUNDINO;
    node.i_mode = IFDIR | UMASK;
    node.i_nlink = 2;
    node.i_size = fs.fs_bsize;
    node.i_db[0] = alloc(node.i_size, node.i_mode);
    node.i_blocks = (int32_t)(fragroundup(node.i_size) >> DEV_BSHIFT);
    wtfs(fsbtodb(node.i_db[0]), node.i_size, buf);
    iput(&node);

    /* root */
    memset(&node, 0, sizeof(node));
    node.i_atime = node.i_mtime = node.i_ctime = utime;
    node.i_number = ROOTINO;
    node.i_mode = IFDIR | UMASK;
    node.i_nlink = 3;
    sz = makedir(root_dir, 3, buf);
    node.i_size = sz;
    node.i_db[0] = alloc(fs.fs_fsize, node.i_mode);
    node.i_blocks = (int32_t)(fragroundup(node.i_size) >> DEV_BSHIFT);
    wtfs(fsbtodb(node.i_db[0]), fs.fs_fsize, buf);
    iput(&node);
}

/* ---- build the file system (mirrors mkfs.c main + Python build) ---- */
static int build_fs(int fssize_arg, int nsect, int ntrak, int bsize, int fsize,
                    int cpg, int minfree, int rps, int nbpi, int32_t utime)
{
    static uint8_t sbbuf[SBSIZE];
    static uint8_t csbuf[MAXBSIZE];
    int i, j, fssize, blk, cyl, rp, warn = 0;
    int MAXBPC, inos;

    memset(&fs, 0, sizeof(fs));

    fssize = fssize_arg;
    fs.fs_nsect = nsect;
    fs.fs_ntrak = ntrak;
    fs.fs_spc = fs.fs_ntrak * fs.fs_nsect;
    fs.fs_bsize = bsize;
    fs.fs_fsize = fsize;
    fs.fs_bmask = ~(uint32_t)(fs.fs_bsize - 1);
    fs.fs_fmask = ~(uint32_t)(fs.fs_fsize - 1);
    for (fs.fs_bshift = 0, i = fs.fs_bsize; i > 1; i >>= 1) fs.fs_bshift++;
    for (fs.fs_fshift = 0, i = fs.fs_fsize; i > 1; i >>= 1) fs.fs_fshift++;
    fs.fs_frag = numfrags(fs.fs_bsize);
    for (fs.fs_fragshift = 0, i = fs.fs_frag; i > 1; i >>= 1) fs.fs_fragshift++;
    if (fs.fs_frag > MAXFRAG) { fprintf(stderr, "fragment too small\n"); exit(1); }
    fs.fs_nindir = fs.fs_bsize / 4;
    fs.fs_inopb = fs.fs_bsize / SZ_DINODE;
    fs.fs_nspf = fs.fs_fsize / DEV_BSIZE;
    for (fs.fs_fsbtodb = 0, i = fs.fs_nspf; i > 1; i >>= 1) fs.fs_fsbtodb++;
    fs.fs_sblkno = roundup(howmany(BBSIZE + SBSIZE, fs.fs_fsize), fs.fs_frag);
    fs.fs_cblkno = fs.fs_sblkno + roundup(howmany(SBSIZE, fs.fs_fsize), fs.fs_frag);
    fs.fs_iblkno = fs.fs_cblkno + fs.fs_frag;
    fs.fs_cgoffset = roundup(howmany(fs.fs_nsect, fs.fs_fsize / DEV_BSIZE), fs.fs_frag);
    fs.fs_cgmask = 0xffffffffu;
    for (i = fs.fs_ntrak; i > 1; i >>= 1) fs.fs_cgmask <<= 1;
    if ((fs.fs_ntrak & (fs.fs_ntrak - 1)) != 0) fs.fs_cgmask <<= 1;
    for (fs.fs_cpc = NSPB(), i = fs.fs_spc;
         fs.fs_cpc > 1 && (i & 1) == 0;
         fs.fs_cpc >>= 1, i >>= 1)
        ;
    if (fs.fs_cpc > MAXCPG) { fprintf(stderr, "cpc too big\n"); exit(1); }

    fs.fs_cpg = cpg;
    fs.fs_fpg = (fs.fs_cpg * fs.fs_spc) / NSPF();
    if (fs.fs_cpg < 1 || fs.fs_cpg > MAXCPG || (fs.fs_cpg % fs.fs_cpc) != 0) {
        fprintf(stderr, "bad cpg\n"); exit(1);
    }

    fs.fs_size = fssize = dbtofsb(fssize);
    fs.fs_ncyl = fssize * NSPF() / fs.fs_spc;
    if (fssize * NSPF() > fs.fs_ncyl * fs.fs_spc) { fs.fs_ncyl++; warn = 1; }
    if (fs.fs_ncyl < 1) { fprintf(stderr, "need at least 1 cylinder\n"); exit(1); }

    if (fs.fs_ntrak == 1) {
        fs.fs_cpc = 0;
    } else {
        MAXBPC = SBSIZE - SIZEOF_FS;
        if (fs.fs_spc * fs.fs_cpc > MAXBPC * NSPB() ||
            fs.fs_nsect > (1 << NBBY) * NSPB()) {
            fs.fs_cpc = 0;
        } else {
            for (cyl = 0; cyl < MAXCPG; cyl++)
                for (rp = 0; rp < NRPOS; rp++)
                    fs.fs_postbl[cyl][rp] = -1;
            blk = fs.fs_spc * fs.fs_cpc / NSPF();
            for (i = 0; i < blk; i += fs.fs_frag)
                ;
            for (i -= fs.fs_frag; i >= 0; i -= fs.fs_frag) {
                int cc = cbtocylno(i), rr = cbtorpos(i), bb = i / fs.fs_frag;
                if (fs.fs_postbl[cc][rr] == -1)
                    fs.fs_rotbl[bb] = 0;
                else
                    fs.fs_rotbl[bb] = (uint8_t)(fs.fs_postbl[cc][rr] - bb);
                fs.fs_postbl[cc][rr] = (int16_t)bb;
            }
        }
    }

    if (fs.fs_spc > MAXBPG() * NSPB()) { fprintf(stderr, "too many sect/cyl\n"); exit(1); }
    if (fs.fs_fpg > MAXBPG() * fs.fs_frag) { fprintf(stderr, "cyl group too large\n"); exit(1); }

    fs.fs_cgsize = (int32_t)fragroundup(SIZEOF_CG + howmany(fs.fs_fpg, NBBY));
    fs.fs_ncg = fs.fs_ncyl / fs.fs_cpg;
    if (fs.fs_ncyl % fs.fs_cpg) fs.fs_ncg++;
    if ((fs.fs_spc * fs.fs_cpg) % NSPF()) { fprintf(stderr, "not tolerable\n"); exit(1); }

    inos = (NBPI > fs.fs_fsize) ? NBPI : fs.fs_fsize;
    if (nbpi > 0) inos = nbpi;
    i = fs.fs_iblkno + MAXIPG / INOPF();
    inos = (fssize - fs.fs_ncg * i) * fs.fs_fsize / inos / INOPB();
    if (inos <= 0) inos = 1;
    fs.fs_ipg = ((inos / fs.fs_ncg) + 1) * INOPB();
    if (fs.fs_ipg > MAXIPG) fs.fs_ipg = MAXIPG;
    fs.fs_dblkno = fs.fs_iblkno + fs.fs_ipg / INOPF();

    j = fs.fs_ncg - 1;
    i = fssize - j * fs.fs_fpg;
    if (i < fs.fs_fpg && (cgdmin(j) - cgbase(j)) > i) {
        fs.fs_ncg--;
        fs.fs_ncyl -= fs.fs_ncyl % fs.fs_cpg;
        fs.fs_size = fssize = fs.fs_ncyl * fs.fs_spc / NSPF();
        warn = 0;
    }
    (void)warn;

    fs.fs_csaddr = cgdmin(0);
    fs.fs_cssize = (int32_t)fragroundup(fs.fs_ncg * 16);
    i = fs.fs_bsize / 16;
    fs.fs_csmask = ~(uint32_t)(i - 1);
    for (fs.fs_csshift = 0; i > 1; i >>= 1) fs.fs_csshift++;
    i = SIZEOF_FS + howmany(fs.fs_spc * fs.fs_cpc, NSPB());
    fs.fs_sbsize = (int32_t)fragroundup(i);
    fs.fs_magic = FS_MAGIC;
    fs.fs_rotdelay = ROTDELAY;
    fs.fs_minfree = minfree;
    fs.fs_maxcontig = MAXCONTIG;
    fs.fs_maxbpg = MAXBLKPG();
    fs.fs_rps = rps;
    fs.fs_cgrotor = 0;
    fs.cs_ndir = fs.cs_nbfree = fs.cs_nifree = fs.cs_nffree = 0;
    fs.fs_time = utime;

    /* allocate summary + partition buffers */
    fscs = calloc((size_t)fs.fs_ncg, sizeof(*fscs));
    partsize = fssize * DEV_BSIZE;
    part = calloc((size_t)partsize, 1);
    if (!fscs || !part) { fprintf(stderr, "out of memory\n"); exit(1); }

    for (cyl = 0; cyl < fs.fs_ncg; cyl++) initcg(cyl, utime);
    fsinit(utime);

    fs.fs_time = utime;
    serialize_fs(sbbuf);
    wtfs(SBLOCK, SBSIZE, sbbuf);

    serialize_csum(csbuf);
    for (i = 0; i < fs.fs_cssize; i += fs.fs_bsize) {
        int n = (fs.fs_cssize - i < fs.fs_bsize) ? (fs.fs_cssize - i) : fs.fs_bsize;
        wtfs(fsbtodb(fs.fs_csaddr + numfrags(i)), n, csbuf + i);
    }
    for (cyl = 0; cyl < fs.fs_ncg; cyl++) {
        serialize_fs(sbbuf);
        wtfs(fsbtodb(cgsblock(cyl)), SBSIZE, sbbuf);
    }
    return fssize;
}

int main(int argc, char *argv[])
{
    int fssize, nsect, ntrak, bsize, fsize, cpg, minfree, rps, nbpi;
    int32_t utime;
    const char *outfile;
    int fssize_final, total_sectors, fd;
    uint8_t *img;
    long imgbytes;

    if (argc != 12) {
        fprintf(stderr,
            "usage: %s special fssize nsect ntrak bsize fsize cpg minfree rps nbpi outfile\n",
            argv[0]);
        return 1;
    }
    /* argv[1] = special (device name, informational only) */
    fssize  = atoi(argv[2]);
    nsect   = atoi(argv[3]);
    ntrak   = atoi(argv[4]);
    bsize   = atoi(argv[5]);
    fsize   = atoi(argv[6]);
    cpg     = atoi(argv[7]);
    minfree = atoi(argv[8]);
    rps     = atoi(argv[9]);
    nbpi    = atoi(argv[10]);
    outfile = argv[11];

    /*
     * Fixed timestamp used by the verified reference image so that mkfs
     * output is reproducible / byte-identical to rootfs.img.
     */
    utime = 1231164274;

    fssize_final = build_fs(fssize, nsect, ntrak, bsize, fsize, cpg, minfree,
                            rps, nbpi, utime);

    /* Wrap the FFS partition in a raw disk image: FS bytes at sector 90. */
    total_sectors = BLKZERO + fssize_final;
    imgbytes = (long)total_sectors * DEV_BSIZE;
    img = calloc((size_t)imgbytes, 1);
    if (!img) { fprintf(stderr, "out of memory\n"); return 1; }
    memcpy(img + (long)BLKZERO * DEV_BSIZE, part, (size_t)partsize);

    fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) { perror(outfile); return 1; }
    if (write(fd, img, (size_t)imgbytes) != imgbytes) {
        perror("write");
        close(fd);
        return 1;
    }
    close(fd);
    free(img);
    free(part);
    free(fscs);
    return 0;
}
