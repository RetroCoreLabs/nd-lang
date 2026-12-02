/* NC - Norsk Data C -  "setjmp.h" standard include file  Aug-08-86 */
/* global jumps are handled by :                */
/* int  setjmp (env) jmp_buf env  and           */
/* void longjmp (env, val) jmpbuf env; int val; */
#ifndef _STD_SETJMP_INC
#define _STD_SETJMP_INC
#define _JBLEN 2
typedef int jmp_buf[_JBLEN];
#endif
