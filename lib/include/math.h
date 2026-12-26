#ifndef _MATH_H
#define _MATH_H
double acos(double), asin(double), atan(double), atan2(double, double), ceil(double), cos(double), cosh(double);
double exp(double), fabs(double), floor(double), log(double), log10(double), pow(double, double), sin(double);
double sinh(double), sqrt(double), tan(double), tanh(double);
double fmod(double, double), frexp(double, int *), ldexp(double, int), modf(double, double *);
/* The NS32081 has no infinities */
#define HUGE_VAL 1.7976931348623157e+308
#endif
