/* NC - Norsk Data C -  "times.h" standard include file  Aug-08-86 */
/* get process times in units of HZ = 1/60 sec */
#ifndef _STD_TIMES_INC
#define _STD_TIMES_INC
struct tms {
        time_t tms_utime;  /* user's time used time */
        time_t tms_stime;  /* user's time used time */
        time_t tms_cutime; /* user's time used time */
        time_t tms_cstime; /* user's time used time */
       };
#endif
