/* NC - Norsk Data C -  "stat.h" standard include file  Aug-08-86 */
/* file descriptor contents returned from "stat" etc. */
/* necessary types are defined in <time.h> and <types.h> */
#ifndef _STD_STAT_INC
#define _STD_STAT_INC
struct stat
{
  dev_t          st_dev;    /* directory index the file resides on */
  short          st_spare0;
  ino_t          st_ino;    /* object index */
  unsigned short st_mode;   /* access protection bits */
  unsigned short st_s3mode; /* sintran access protection bits */
                            /* u dcawr(publ) dcawr(friend) dcawr(own) */
  short          st_nlink;  /* always 1 */
  short          st_uid;    /* user index */
  short          st_gid;    /* user index */
  dev_t          st_rdev;   /* is <> 0 if peripheral device */
  off_t          st_size;   /* number of bytes in file */
  time_t         st_atime;  /* time of last read access */
  int            st_spare1;
  time_t         st_mtime;  /* time of last write access */
  int            st_spare2;
  time_t         st_ctime;  /* time of creation */
  int            st_spare3;
  long           st_blksize; /* optimal blocksize for file io = 2048 */
  long           st_blocks;  /* number of pages allocated for the file */
  long           st_spare4[2];
};

#define  S_IFCHR  020000 /* character device    */
#define  S_IREAD  000400 /* own read access     */
#define  S_IWRITE 000200 /* own write access    */
#define  S_GREAD  000040 /* friend read access  */
#define  S_GWRITE 000020 /* friend write access */
#define  S_PREAD  000004 /* public read access  */
#define  S_PWRITE 000002 /* public write access */
#endif
