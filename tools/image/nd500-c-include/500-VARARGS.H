/* MANUALLY CREATED - NOT AN ORIGINAL ND FILE. Adapted from the ND-100 header 100-VARARGS:H (floppy 10760A00-1) using ND-60.214.01 section 7.3.16 and Appendix A. Replace with the real ND-500 header when found. */
/*      varargs.h       4.1     83/05/03        */

/* No line changed. Appendix A shows CC-500 arguments at rising addresses B.20, B.24, B.28, 4 bytes each, so stepping */
/* by sizeof(mode) works for int, long, pointers (32 bits, 5.2). NOT FROM THE MANUAL: how a char, short or double */
/* argument is laid out on the ND-500 is not given; va_arg with those types is not proven. */
typedef char *va_list;
# define va_dcl int va_alist;
# define va_start(list) list = (char *) &va_alist
# define va_end(list)
# define va_arg(list,mode) ((mode *)(list += sizeof(mode)))[-1]
