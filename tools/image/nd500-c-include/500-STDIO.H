/* MANUALLY CREATED - NOT AN ORIGINAL ND FILE. No real ND-500 STDIO:H was found (every floppy image of the software archive and every SINTRAN disk image on this machine hold only 100-STDIO:H). */
/* Started from the ND-100 header 100-STDIO:H (floppy 10760A00-1) and ND-60.214.01 sections 5.2, 7.4 and 7.4.12; the FILE layout, _NFILE, BUFSIZ and the flag bits below are read from the code */
/* and data of NC-LIB-A06 (NC-LIB:NRF of the lane-2 pack, "NC-LIB-A06.FROM.890116"), linked by ND Linker B01 and disassembled with nd500-dis. nd-lang docs/measurements/stdio-fs-2026-12-01.md. */
/*      @(#)stdio.h     1.1 (Berkeley) 3/9/81   */
/* BUFSIZ: _filbuf allocates 4000B (2048) bytes when the buffer size word is -1 (NC-LIB _FILBUF). Inference: that is BUFSIZ. */
#define BUFSIZ  2048
/* _NFILE: _iob is defined with 896 bytes (NRF DDF of _IOB) and one FILE is 28 bytes: 32. */
#define _NFILE  32
/* One FILE is 28 bytes: CLEANUP flushes _iob+0, _iob+28 and _iob+56, _filbuf flushes stdout at _iob+28. Byte offsets: */
# ifndef FILE
extern  struct  _iobuf {
        int     _cnt;     /* +0  count: GETC decrements it and calls _filbuf below 0 */
        char    *_ptr;    /* +4  next byte: GETC reads through it and adds 1, PUTC stores through it */
        char    *_base;   /* +8  buffer: _filbuf sets it from malloc, fflush writes from it */
        short   _flag;    /* +12 flag bits, 16 bits: initial 1, 2, 2, 203B for _iob[0..3] */
        short   _file;    /* +14 file number, 16 bits: initial 0, 1, 2, 100B; widened and given to read and write */
        short   _s3h1;    /* +16 filled by NC-LIB S3__FD from its record of the file at open; meaning not decoded */
        short   _s3h2;    /* +18 filled by S3__FD the same way; meaning not decoded */
        int     _s3w;     /* +20 filled by S3__FD the same way; meaning not decoded */
        int     _bufsiz;  /* +24 buffer size: -1 = not chosen yet (initial for _iob[0], [1], [3]), 0 for _iob[2]; name not known */
} _iob[_NFILE];
# endif

/* Flag bits as NC-LIB tests and sets them (_FILBUF, _FLSBUF, FFLUSH, PUTC, the open routine). */
#define _IOREAD 01      /* _filbuf returns -1 when it is clear */
#define _IOWRT  02
#define _IONBF  04      /* _filbuf uses a one-byte buffer */
#define _IOMYBUF        010     /* set when _filbuf has allocated the buffer */
#define _IOEOF  020     /* set by _filbuf when read gives 0 */
#define _IOERR  040     /* set by _filbuf when read fails */
#define _IORW   0200    /* _filbuf sets _IOREAD when it is set (100-STDIO:H had 0400 here) */
/* Also used by NC-LIB, meaning not decoded: 0100 and 0400 (set by the open routine; GETC and PUTC test 0400 on a */
/* line feed) and 01000 (set by PUTC and _flsbuf, tested by fflush and by _filbuf, which then flushes first). */
/* 100-STDIO:H's _IOSTRG 0100, _IOLBF 0200, _IORW 0400, _IOTMP 01000 and _BITIO 020000 are left out: NC-LIB uses */
/* 0200 for read-and-write, and what the others are in NC-LIB is not known. */

#define NULL    0
#define FILE    struct _iobuf
#define EOF     (-1)

#define stdin   (&_iob[0])
#define stdout  (&_iob[1])
#define stderr  (&_iob[2])
#define stdtmp  (&_iob[3])
#define getchar()       getc(stdin)
#define putchar(x)      putc(x,stdout)
/* NC-LIB has no FEOF, FERROR or FILENO routine: these must be macros. */
#define feof(p)         (((p)->_flag&_IOEOF)!=0)
#define ferror(p)       (((p)->_flag&_IOERR)!=0)
#define fileno(p)       ((p)->_file)

FILE    *fopen();
FILE    *fdopen();
FILE    *freopen();
FILE    *topen();
long    ftell();
char    *fgets();
/* getc and putc are routines in NC-LIB (GETC, PUTC; also FGETC, FPUTC): left to the library, as in 100-STDIO:H. */
#undef getc
#undef putc
