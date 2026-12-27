#ifndef _MATH_H
#define _MATH_H
/*
 * The NS32081 has no infinities, NaNs or denormal numbers. INFINITY and NAN can be stored, passed, returned and
 * printed, and given to the functions and macros here; but any other use of them, such as adding, comparing with <,
 * negating, or converting between float and double, stops the program. So nothing here gives an infinity unless it was
 * given one: a result too large is HUGE_VAL, the largest number, with ERANGE in errno. An argument that has no result
 * gives NAN, with EDOM in errno.
 *
 * That is so unless a program is compiled with --ieee. Functions then do all its arithmetic, so infinities and NaNs may
 * be used in every way, and a result too large is an infinity.
 */
#ifdef __PCC_ieee__
#define HUGE_VAL 1e999
#define HUGE_VALF 1e999F
#define HUGE_VALL 1e999L
#else
#define HUGE_VAL 1.7976931348623157e+308
#define HUGE_VALF 3.40282347e+38F
#define HUGE_VALL 1.7976931348623157e+308L
#endif
#define INFINITY 1e999f
#define NAN __builtin_nanf("")
#define MATH_ERRNO 1
#define MATH_ERREXCEPT 2
#define math_errhandling MATH_ERRNO
#define FP_ILOGB0 (-2147483647 - 1)
#define FP_ILOGBNAN 2147483647
typedef float float_t;
typedef double double_t;

/* Acorn's library has functions with some of these names, which are less accurate, and some are wrong */
/* PCC's functions that replace Acorn's have other names for the linker, which refuses a name that is both in a program
 * and in a library. For C they are ordinary names, so that a member or a variable may be called the same. */
#ifndef _RENAMED
#define _RENAMED(name) __asm__("_ansi_" name)
#endif

double acos(double) _RENAMED("acos"), asin(double) _RENAMED("asin"), atan(double) _RENAMED("atan");
double atan2(double, double) _RENAMED("atan2"), ceil(double) _RENAMED("ceil"), cos(double) _RENAMED("cos");
double cosh(double) _RENAMED("cosh");
double exp(double) _RENAMED("exp"), fabs(double) _RENAMED("fabs"), floor(double) _RENAMED("floor");
double log(double) _RENAMED("log"), log10(double) _RENAMED("log10"), pow(double, double) _RENAMED("pow");
double sin(double) _RENAMED("sin");
double sinh(double) _RENAMED("sinh"), sqrt(double) _RENAMED("sqrt"), tan(double) _RENAMED("tan");
double tanh(double) _RENAMED("tanh");
double fmod(double, double), frexp(double, int *), ldexp(double, int), modf(double, double *);

double acosh(double), asinh(double), atanh(double), cbrt(double), copysign(double, double), erf(double), erfc(double);
double exp2(double), expm1(double), fdim(double, double), fma(double, double, double), fmax(double, double);
double fmin(double, double), hypot(double, double), lgamma(double), log1p(double), log2(double), logb(double);
double nan(const char *), nearbyint(double), nextafter(double, double), remainder(double, double);
double remquo(double, double, int *), rint(double), round(double), scalbln(double, long), scalbn(double, int);
double tgamma(double), trunc(double);
int ilogb(double);
long lrint(double), lround(double);
long long llrint(double), llround(double);
extern int signgam;

float acosf(float), acoshf(float), asinf(float), asinhf(float), atan2f(float, float), atanf(float), atanhf(float);
float cbrtf(float), ceilf(float), copysignf(float, float), cosf(float), coshf(float), erfcf(float), erff(float);
float exp2f(float), expf(float), expm1f(float), fabsf(float), fdimf(float, float), floorf(float);
float fmaf(float, float, float), fmaxf(float, float), fminf(float, float), fmodf(float, float), frexpf(float, int *);
float hypotf(float, float), ldexpf(float, int), lgammaf(float), log10f(float), log1pf(float), log2f(float);
float logbf(float), logf(float), modff(float, float *), nanf(const char *), nearbyintf(float);
float nextafterf(float, float), nexttowardf(float, double), powf(float, float), remainderf(float, float);
float remquof(float, float, int *), rintf(float), roundf(float), scalblnf(float, long), scalbnf(float, int);
float sinf(float), sinhf(float), sqrtf(float), tanf(float), tanhf(float), tgammaf(float), truncf(float);
int ilogbf(float);
long lrintf(float), lroundf(float);
long long llrintf(float), llroundf(float);

#define FP_NAN 0
#define FP_INFINITE 1
#define FP_ZERO 2
#define FP_SUBNORMAL 3
#define FP_NORMAL 4
int _classify(double), _classifyf(float), _signbit(double), _signbitf(float), _compare(double, double);
double _widen(float);
#define fpclassify(x) _Generic((x), float: _classifyf(x), default: _classify(x))
#define signbit(x) _Generic((x), float: _signbitf(x), default: _signbit(x))
#define isnan(x) (fpclassify(x) == FP_NAN)
#define isinf(x) (fpclassify(x) == FP_INFINITE)
#define isfinite(x) (fpclassify(x) > FP_INFINITE)
#define isnormal(x) (fpclassify(x) == FP_NORMAL)
#define _DOUBLE(x) _Generic((x), float: _widen(x), default: (x))
#define _COMPARE(x, y) _compare(_DOUBLE(x), _DOUBLE(y))
#define isgreater(x, y) (_COMPARE(x, y) == 1)
#define isgreaterequal(x, y) ((unsigned int)_COMPARE(x, y) < 2)
#define isless(x, y) (_COMPARE(x, y) == -1)
#define islessequal(x, y) (_COMPARE(x, y) <= 0)
#define islessgreater(x, y) ((_COMPARE(x, y) & 1) != 0)
#define isunordered(x, y) (_COMPARE(x, y) == 2)

/* A long double is a double */
#define acoshl acosh
#define acosl acos
#define asinhl asinh
#define asinl asin
#define atan2l atan2
#define atanhl atanh
#define atanl atan
#define cbrtl cbrt
#define ceill ceil
#define copysignl copysign
#define coshl cosh
#define cosl cos
#define erfcl erfc
#define erfl erf
#define exp2l exp2
#define expl exp
#define expm1l expm1
#define fabsl fabs
#define fdiml fdim
#define floorl floor
#define fmal fma
#define fmaxl fmax
#define fminl fmin
#define fmodl fmod
#define frexpl frexp
#define hypotl hypot
#define ilogbl ilogb
#define ldexpl ldexp
#define lgammal lgamma
#define llrintl llrint
#define llroundl llround
#define log10l log10
#define log1pl log1p
#define log2l log2
#define logbl logb
#define logl log
#define lrintl lrint
#define lroundl lround
#define modfl(x, whole) modf(x, (double *)(whole))
#define nanl nan
#define nearbyintl nearbyint
#define nextafterl nextafter
#define nexttoward nextafter
#define nexttowardl nextafter
#define powl pow
#define remainderl remainder
#define remquol remquo
#define rintl rint
#define roundl round
#define scalblnl scalbln
#define scalbnl scalbn
#define sinhl sinh
#define sinl sin
#define sqrtl sqrt
#define tanhl tanh
#define tanl tan
#define tgammal tgamma
#define truncl trunc
#endif
