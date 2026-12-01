/* MANUALLY CREATED - NOT AN ORIGINAL ND FILE. Adapted from the ND-100 header 100-MATH:H (floppy 10760A00-1) using ND-60.214.01 sections 5.2 and 7.5. Replace with the real ND-500 header when found. */
/* The function list matches ND-60.214.01 7.5; atof and exp10 are in 100-MATH:H, kept as they are. */
extern double fabs(), floor(), ceil(), fmod(), ldexp(), frexp();
extern double sqrt(), hypot(), atof();
extern double sin(), cos(), tan(), asin(), acos(), atan(), atan2();
extern double exp(), log(), log10(), pow(), exp10();
extern double sinh(), cosh(), tanh();
extern double gamma();
extern double j0(), j1(), jn(), y0(), y1(), yn();

/* NOT FROM THE MANUAL: HUGE is the ND-100 value. ND-60.214.01 5.2 says the ND-500 double is 64 bits (ND-100: 48), */
/* so the largest ND-500 value may differ, but the manual gives no number. Kept as in 100-MATH:H. */
#define HUGE    1.701411733192644270e38
