/* What the modules of the mathematical library share. None of these names is for programs. */
#include <errno.h>
#include <math.h>

union words {
	double d;
	unsigned int w[2];		/* low half first */
};

/* These look at a number's bits without the FPU, which traps infinities, NaNs and denormal numbers. Moving is safe. */
#define EXTRACT_WORDS(high, low, x) \
	do { union words u_; u_.d = (x); (high) = u_.w[1]; (low) = u_.w[0]; } while (0)
#define GET_HIGH_WORD(high, x) do { union words u_; u_.d = (x); (high) = u_.w[1]; } while (0)
#define GET_LOW_WORD(low, x) do { union words u_; u_.d = (x); (low) = u_.w[0]; } while (0)
#define INSERT_WORDS(x, high, low) \
	do { union words u_; u_.w[1] = (high); u_.w[0] = (low); (x) = u_.d; } while (0)
#define SET_HIGH_WORD(x, high) do { union words u_; u_.d = (x); u_.w[1] = (high); (x) = u_.d; } while (0)
#define SET_LOW_WORD(x, low) do { union words u_; u_.d = (x); u_.w[0] = (low); (x) = u_.d; } while (0)

extern int _ieee;			/* infinities are welcome: see cieeemn.c */
double _overflow(int negative);		/* these set errno */
double _underflow(int negative);
double _invalid(void);
float _narrow(double);
double _expparts(double x, double *low);	/* e^x for an x of 0.5 to 700, as a sum */
double _exphalves(double x, double sign);	/* e^x / 2 + sign / e^x, for an x of 0.5 to 22 */
double _ksin(double), _kcos(double);	/* for up to pi/4 or so */

/* The nearest whole number, which must fit an int; the even one of two. The FPU has an instruction for it that C can't express. */
#ifdef __ns32k__
static inline int _nearest(double x)
{
	int n;

	__asm__("roundld %1,%0" : "=r" (n) : "f" (x));
	return n;
}

/* fabs without a call, but not for infinities and NaNs, which would trap */
static inline double _size(double x)
{
	double y;

	__asm__("absl %1,%0" : "=f" (y) : "f" (x));
	return y;
}
#else
#define _size(x) __builtin_fabs(x)
#define _nearest(x) ((int)__builtin_lrint(x))
#endif
