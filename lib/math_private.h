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
double _ksin(double, double, int), _kcos(double, double);
