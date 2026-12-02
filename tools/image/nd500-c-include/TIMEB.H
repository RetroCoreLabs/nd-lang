/* NC - Norsk Data C -  "timeb.h" standard include file  Aug-08-86 */
/* time definitions for time/ftime - see also "time.h" and "types.h" */
#ifndef _STD_TIMEB_INC
#define _STD_TIMEB_INC
struct timeb {
        time_t         time;     /* seconds since Jan. 1970 */
        unsigned short millitm;  /* milliseconds of current second */
        short          timezone; /* min westward of Greenwich (always 0) */
        short          dstflag;  /* daylight saving flag (always 0) */
       };
extern long time ();
extern ftime ();
#endif
