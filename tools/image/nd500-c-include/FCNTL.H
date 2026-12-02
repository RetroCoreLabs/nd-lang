/* NC - Norsk Data C -  "fcntl.h" standard io include file  Aug-08-86 */
/* flags for open and fcntl */

#ifndef _STD_FCNTL_INC
#define _STD_FCNTL_INC
/* flags for open */
#define O_RDONLY    0 /* open for read access */
#define O_WRONLY    1 /* open for write access */
#define O_RDWR      2 /* open for read and write access */
#define O_NDELAY    4 /* don't access locked files */
#define O_APPEND    8 /* set file position to the end-of-file */
#define O_CREAT    16 /* open and create, if necessary */
#define O_TRUNC    32 /* open with truncation */
#define O_EXCL     64 /* exclusive open */
#define O_S3NABBR 128 /* no abbreviated file name allowed */
#define O_S3CHAR  256 /* remove parity bits on read */
#define O_S3SEG   512 /* connect to a segment */
#define O_S3COM  2048 /* open file with common access */
#define O_S3BYTE 4096 /* file of byte (ND100) */

/* flags for fcntl */
#define F_DUPFD 0 /* Duplicate fildes */
#define F_GETFD 1 /* Get fildes flags */
#define F_SETFD 2 /* Set fildes flags */
#define F_GETFL 3 /* Get file flags */
#define F_SETFL 4 /* Set file flags */
#endif
