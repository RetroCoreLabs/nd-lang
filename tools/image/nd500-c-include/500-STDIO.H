/* MANUALLY CREATED - NOT AN ORIGINAL ND FILE. Adapted from the ND-100 header 100-STDIO:H (floppy 10760A00-1) using ND-60.214.01 sections 5.2, 7.4 and 7.4.12. Replace with the real ND-500 header when found. */
/*      @(#)stdio.h     1.1 (Berkeley) 3/9/81   */
/* NOT FROM THE MANUAL: BUFSIZ and _NFILE are the ND-100 values; 7.4.12 names BUFSIZ but gives no number. */
#define BUFSIZ  1024
#define _NFILE  20
/* The _iobuf layout is the ND-100 one. NOT FROM THE MANUAL: it must match CC-LIBRARY-A:NRF, which the manual does not */
/* describe. Each field is int or pointer, both 32 bits on the ND-500 (5.2), 16 on the ND-100. */
# ifndef FILE
extern  struct  _iobuf {
        int     _cnt;
        char    *_ptr;
        char    *_base;
        int     _flag;
        int     _file;
} _iob[_NFILE];
# endif

#define _IOREAD 01
#define _IOWRT  02
#define _IONBF  04
#define _IOMYBUF        010
#define _IOEOF  020
#define _IOERR  040
#define _IOSTRG 0100
#define _IOLBF  0200
#define _IORW   0400
#define _IOTMP  01000
#define _BITIO  020000

#define NULL    0
#define FILE    struct _iobuf
#define EOF     (-1)

#define stdin   (&_iob[0])
#define stdout  (&_iob[1])
#define stderr  (&_iob[2])
#define stdtmp  (&_iob[3])
#define getchar()       getc(stdin)
#define putchar(x)      putc(x,stdout)
#define feof(p)         (((p)->_flag&_IOEOF)!=0)
#define ferror(p)       (((p)->_flag&_IOERR)!=0)
#define fileno(p)       ((p)->_file)

FILE    *fopen();
FILE    *fdopen();
FILE    *freopen();
FILE    *topen();
long    ftell();
char    *fgets();
/* Kept as in 100-STDIO:H: getc and putc are left to the library functions. ND-60.214.01 7.4.1 calls getc a macro, */
/* but neither the manual nor 100-STDIO:H gives the macro body. */
#undef getc
#undef putc
