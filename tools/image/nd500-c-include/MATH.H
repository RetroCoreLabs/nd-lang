/* NC - Norsk Data C -  "math.h" standard include file  Nov-13-86 */
/* mathematical functions: use "define HARDWARE 1" to get micro code */
/* versions of sin,cos,etc. */
#ifndef _STD_MATH_INC
#define _STD_MATH_INC
#ifndef HARDWARE
#define _Minstr(no) 
#else
#define _Minstr(no) #no
#endif
#define abs(e) (((e)<0)?-(e):(e))
extern double acos _Minstr(1208)();
extern double asin _Minstr(1206)();
extern double atan _Minstr(1210)();
extern double atan2();
extern double atof();
extern double cabs();
/* #define ceil(x) (-floor(-(x))) */
extern double ceil();
extern double cos _Minstr(1207)();
extern double cosh();
extern double erf();
extern double erfc();
extern double exp _Minstr(1212)();
extern double fabs();
extern double floor();
extern double fmod();
extern double frexp();
extern double gamma();
extern double hypot();
extern double j0();
extern double j1();
extern double jn();
extern double ldexp();
extern double log _Minstr(1213)();
extern double modf();
extern double pow();
extern int    signgam;
extern double sin _Minstr(1205)();
extern double sinh();
extern double sqrt _Minstr(1204)();
extern double tan _Minstr(1209)();
extern double tanh();
extern double y0();
extern double y1();
extern double yn();
extern int ipow _Minstr(1202)();  /* int ** int */
extern double dpow _Minstr(1201)();  /* double ** int */
extern double dint _Minstr(1034)();  /* integer part */
extern double dintr _Minstr(1035)(); /* integer part with rounding */
#ifdef HARDWARE
extern double log2 _Minstr(1214)();
extern double log10 _Minstr(1215)();
#else
#define log2(z) (log(z)/log(2.))
#define log10(z) (log(z)/log(10.))
#endif
#define EDOM     33 /* "errno" value if argument is illegal  */
#define ERANGE   34 /* "errno" value if result would be ill. */
#define MAXDOUBLE 5.78960446186580e76
#define MAXFLOAT  5.78960377169117e76
#define HUGE_VAL  MAXFLOAT
#define HUGE      MAXFLOAT
#undef  _Minstr
#endif
