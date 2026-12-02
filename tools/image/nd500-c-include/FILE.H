/* NC - Norsk Data C -  "file.h" standard io include file  Aug-08-86 */
/* flags for operations on file descriptors */
#ifndef _STD_FILE_INC
#define _STD_FILE_INC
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

#define R_OK 4 /* test for read  permission */
#define W_OK 2 /* test for write permission */
#define X_OK 1 /* test for execute/search permission */
#define F_OK 0 /* test for presence of file */
#endif
