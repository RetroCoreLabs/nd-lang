/* NC - Norsk Data C -  "time.h" standard include file  Aug-08-86 */
/* time definitions - see also "timeb.h" and "types.h" */
#ifndef _STD_TIME_INC
#define _STD_TIME_INC
struct timeval {
         long tv_sec;  /* seconds since Jan. 1970 */
         long tv_usec; /* microseconds of current second */
       };

struct timezone {
        int tz_minuteswest; /* min westward of Greenwich (always 0) */
        int tz_dsttime;     /* daylight saving flag (always 0) */
       };

/* structure returned by gmtime and localtime */
struct tm {
  int tm_sec;    /* 0..59 */
  int tm_min;    /* 0..59 */
  int tm_hour;   /* 0..23 */
  int tm_mday;   /* 1..31 */
  int tm_mon;    /* 0(jan)..11(dec) */
  int tm_year;   /* year since 1900 */
  int tm_wday;   /* day of the week (0 = Sunday) */
  int tm_yday;   /* day of the year */
  int tm_isdst;  /* daylight saving time flag (always 0) */
};

extern struct tm *gmtime(), *localtime();
extern char      *asctime(), *ctime();
#ifdef ND100
extern long time();
#endif
#endif

