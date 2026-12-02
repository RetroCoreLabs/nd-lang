/* NC - Norsk Data C -  "stdio.h" standard io include file  Aug-15-88 */

#ifndef _STD_STDIO_INC
#define _STD_STDIO_INC
/*** size used for IO - buffers ***/
#ifdef ND100
# define BUFSIZ 1024
#else
# define BUFSIZ 2048
#endif
/*** max # of files open at the same time ***/
#define _NFILE   32
/*** file descriptor layout and array of file descriptors ***/
#ifndef FILE
extern struct _iobuf {
 int   _cnt;
 char  *_ptr;
 char  *_base;
 short _flag;
 short _file;
 short _s3fno;
 short _s3flags;
 long  _filend;
 int   _size;
} _iob [_NFILE];
#endif

/*** nil pointer and end-of-file return value ***/
#define NULL 0
#define EOF (-1)
/*** define the standard IO files ***/
#define FILE struct _iobuf
#define stdin (&_iob[0])
#define stdout (&_iob[1])
#define stderr (&_iob[2])
#define stdtmp (&_iob[3])
/*** tests on the open file status in FILE._flag ***/
#define _IOREAD   0001 /* read only access */
#define _IOWRT    0002 /* write only access */
#define _IONBF    0004 /* unbuffered io */
#define _IOMYBUF  0010 /* big buffer allocated */
#define _IOEOF    0020 /* reached end-of-file */
#define _IOERR    0040 /* file error in last operation */
#define _IOLBF    0100 /* line-oriented device */
#define _IORW     0200 /* read/write access */
#define _IOBINY   0400 /* transparent io */
#define _IOTOWRT 01000 /* to be written flag */

/* standard macros for standard input/output */
#ifdef ND500
#define getc(fp) \
(((fp)->_flag&_IOBINY) ? \
 ((--(fp)->_cnt>=0) ? *((unsigned char*)((fp)->_ptr++)) : _filbuf(fp)) : \
 (((--(fp)->_cnt>=0)&&(*(fp)->_ptr&0x7f!='\012'))? \
   *(fp)->_ptr++&0x7f : \
   _getc((fp),++(fp)->_cnt)))

static int _ctmp;
#define putc(c,fp) \
 (_ctmp=(c)&0xff, \
  ((_ctmp!='\n') || ((fp)->_flag&_IOBINY) ? \
       ((--(fp)->_cnt>=0) ? \
           ( (((fp)->_flag&(_IOWRT|_IORW))?(fp)->_flag|=_IOTOWRT:0), \
              *((unsigned char*)((fp)->_ptr++))=_ctmp) : \
       _flsbuf(_ctmp,(fp))) : \
    _putc(_ctmp,(fp)) ))
#endif

#define fgetc(p)   getc(p)
#define fputc(x,p) putc(x,p)
#define getchar()  getc(stdin)
#define putchar(x) putc((x), stdout)

/*** standard test of the open file status ***/
#define clearerr(p)  (((p)->_flag&=~(_IOERR|_IOEOF)))
#define feof(p)      ((p)->_flag&_IOEOF)
#define ferror(p)    ((p)->_flag&_IOERR)
#define fileno(p)    (p)->_file
#define fisbinary(p) ((p)->_flag&_IOBINY)

extern FILE *fopen(),*fdopen(),*freopen();
extern long ftell();
extern void rewind(),setbuf();
extern char *fgets(),*gets();
#endif
