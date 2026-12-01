/* MANUALLY CREATED - NOT AN ORIGINAL ND FILE. Adapted from the ND-100 header 100-SETJMP:H (floppy 10760A00-1) using ND-60.214.01 sections 5.2 and 7.3.15. Replace with the real ND-500 header when found. */
/*      setjmp.h        4.1     83/05/03        */

/* NOT FROM THE MANUAL: 10 is the ND-100 count. ND-60.214.01 7.3.15 gives no jmp_buf size. With 32-bit int on the */
/* ND-500 (5.2) this is 40 bytes instead of 20 on the ND-100; whether the ND-500 setjmp needs more is not known. */
typedef int jmp_buf[10];
