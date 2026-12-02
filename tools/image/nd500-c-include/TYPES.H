/* NC - Norsk Data C -  "types.h" standard include file  Aug-08-86 */
/* standard types for system functions */
#ifndef _STD_TYPES_INC
#define _STD_TYPES_INC
typedef unsigned char  u_char;
typedef unsigned short u_short;
typedef unsigned int   u_int;
typedef unsigned long  u_long;
typedef unsigned short ushort;

typedef struct _quad { long val[2]; } quad;
typedef long   daddr_t;
typedef char   *caddr_t;
typedef u_long ino_t;
typedef long   swblk_t;
typedef int    size_t;
typedef long   time_t;
typedef short  dev_t;
typedef int    off_t;
#endif
