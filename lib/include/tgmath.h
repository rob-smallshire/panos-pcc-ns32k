#ifndef _TGMATH_H
#define _TGMATH_H
/* The functions of <math.h> for the type of the argument. There are no complex numbers. */
#include <math.h>

#undef acos
#define acos(x) _Generic((x), float: acosf, default: ansi_acos)(x)
#define acosh(x) _Generic((x), float: acoshf, default: acosh)(x)
#undef asin
#define asin(x) _Generic((x), float: asinf, default: ansi_asin)(x)
#define asinh(x) _Generic((x), float: asinhf, default: asinh)(x)
#undef atan
#define atan(x) _Generic((x), float: atanf, default: ansi_atan)(x)
#undef atan2
#define atan2(x, y) _Generic((x), float: _Generic((y), float: atan2f, default: ansi_atan2), default: ansi_atan2)(x, y)
#define atanh(x) _Generic((x), float: atanhf, default: atanh)(x)
#define cbrt(x) _Generic((x), float: cbrtf, default: cbrt)(x)
#undef ceil
#define ceil(x) _Generic((x), float: ceilf, default: ansi_ceil)(x)
#define copysign(x, y) _Generic((x), float: _Generic((y), float: copysignf, default: copysign), default: copysign)(x, y)
#undef cos
#define cos(x) _Generic((x), float: cosf, default: ansi_cos)(x)
#undef cosh
#define cosh(x) _Generic((x), float: coshf, default: ansi_cosh)(x)
#define erf(x) _Generic((x), float: erff, default: erf)(x)
#define erfc(x) _Generic((x), float: erfcf, default: erfc)(x)
#undef exp
#define exp(x) _Generic((x), float: expf, default: ansi_exp)(x)
#define exp2(x) _Generic((x), float: exp2f, default: exp2)(x)
#define expm1(x) _Generic((x), float: expm1f, default: expm1)(x)
#undef fabs
#define fabs(x) _Generic((x), float: fabsf, default: ansi_fabs)(x)
#define fdim(x, y) _Generic((x), float: _Generic((y), float: fdimf, default: fdim), default: fdim)(x, y)
#undef floor
#define floor(x) _Generic((x), float: floorf, default: ansi_floor)(x)
#define fma(x, y, z) \
	_Generic((x), float: _Generic((y), float: _Generic((z), float: fmaf, default: fma), default: fma), default: fma)(x, y, z)
#define fmax(x, y) _Generic((x), float: _Generic((y), float: fmaxf, default: fmax), default: fmax)(x, y)
#define fmin(x, y) _Generic((x), float: _Generic((y), float: fminf, default: fmin), default: fmin)(x, y)
#define fmod(x, y) _Generic((x), float: _Generic((y), float: fmodf, default: fmod), default: fmod)(x, y)
#define frexp(x, n) _Generic((x), float: frexpf, default: frexp)(x, n)
#define hypot(x, y) _Generic((x), float: _Generic((y), float: hypotf, default: hypot), default: hypot)(x, y)
#define ilogb(x) _Generic((x), float: ilogbf, default: ilogb)(x)
#define ldexp(x, n) _Generic((x), float: ldexpf, default: ldexp)(x, n)
#define lgamma(x) _Generic((x), float: lgammaf, default: lgamma)(x)
#define llrint(x) _Generic((x), float: llrintf, default: llrint)(x)
#define llround(x) _Generic((x), float: llroundf, default: llround)(x)
#undef log
#define log(x) _Generic((x), float: logf, default: ansi_log)(x)
#undef log10
#define log10(x) _Generic((x), float: log10f, default: ansi_log10)(x)
#define log1p(x) _Generic((x), float: log1pf, default: log1p)(x)
#define log2(x) _Generic((x), float: log2f, default: log2)(x)
#define logb(x) _Generic((x), float: logbf, default: logb)(x)
#define lrint(x) _Generic((x), float: lrintf, default: lrint)(x)
#define lround(x) _Generic((x), float: lroundf, default: lround)(x)
#define nearbyint(x) _Generic((x), float: nearbyintf, default: nearbyint)(x)
#define nextafter(x, y) _Generic((x), float: _Generic((y), float: nextafterf, default: nextafter), default: nextafter)(x, y)
#undef nexttoward
#define nexttoward(x, y) _Generic((x), float: nexttowardf, default: nextafter)(x, y)
#undef pow
#define pow(x, y) _Generic((x), float: _Generic((y), float: powf, default: ansi_pow), default: ansi_pow)(x, y)
#define remainder(x, y) _Generic((x), float: _Generic((y), float: remainderf, default: remainder), default: remainder)(x, y)
#define remquo(x, y, q) \
	_Generic((x), float: _Generic((y), float: remquof, default: remquo), default: remquo)(x, y, q)
#define rint(x) _Generic((x), float: rintf, default: rint)(x)
#define round(x) _Generic((x), float: roundf, default: round)(x)
#define scalbln(x, n) _Generic((x), float: scalblnf, default: scalbln)(x, n)
#define scalbn(x, n) _Generic((x), float: scalbnf, default: scalbn)(x, n)
#undef sin
#define sin(x) _Generic((x), float: sinf, default: ansi_sin)(x)
#undef sinh
#define sinh(x) _Generic((x), float: sinhf, default: ansi_sinh)(x)
#undef sqrt
#define sqrt(x) _Generic((x), float: sqrtf, default: ansi_sqrt)(x)
#undef tan
#define tan(x) _Generic((x), float: tanf, default: ansi_tan)(x)
#undef tanh
#define tanh(x) _Generic((x), float: tanhf, default: ansi_tanh)(x)
#define tgamma(x) _Generic((x), float: tgammaf, default: tgamma)(x)
#define trunc(x) _Generic((x), float: truncf, default: trunc)(x)
#endif
