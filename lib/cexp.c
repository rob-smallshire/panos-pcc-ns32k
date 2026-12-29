/*
 * Exponentials, logarithms, powers, cube roots and hypot
 *
 * cbrt and hypot are from FreeBSD's msun, release 13.2, changed for the NS32081: no result is infinite, as that would trap, and neither
 * is any step on the way; and what was only there to raise flags is left out. msun has long comments on the methods.
 *
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */
#include "math_private.h"

/*
 * exp, exp2, log, log2, log10 and pow aren't from msun. They are made for the NS32081, which does one thing at a time: a sum takes it as
 * long as a product, and a quotient less than two products. So it is the number of operations that counts, and a table saves many.
 */
#define WANT_EXP
#define WANT_LOG
#include "maths_tables.h"

/*
 * 2^(k/64) * e^r, for an r of up to ln 2 / 128 or so: 2^(k/64) is from the table and a power of 2. The union for the result is
 * the caller's, as PCC inlines only functions that have no variables in memory. A call costs as much as three products.
 */
static inline double power(double r, int k, int negative, union words *u)
{
	const double *t = &exp_table[(k & 63) * 2];
	int exponent;

	u->d = t[0] + (t[0] * (r + r * r * (EXP_C2 + r * (EXP_C3 + r * (EXP_C4 + r * EXP_C5)))) + t[1]);
	exponent = (int)(u->w[1] >> 20) + (k >> 6);
	if (exponent > 2046)
		return _overflow(negative);
	if (exponent < 1)
		return _underflow(negative);
	u->w[1] += (unsigned int)(k >> 6) << 20;
	if (negative)
		u->w[1] |= 0x80000000;
	return u->d;
}

double exp(double x)
{
	union words u;
	int ix, k;
	double steps;

	u.d = x;
	ix = u.w[1] & 0x7fffffff;
	if (ix >= 0x40880000) {			/* 768 */
		if (_classify(x) == FP_NAN)
			return x;
		if (_signbit(x))
			return isfinite(x) ? _underflow(0) : 0.0;
		return isfinite(x) ? _overflow(0) : x;
	}
	if (ix < 0x3c900000)			/* 2^-54 */
		return 1.0;
	k = _nearest(x * EXP_STEPS);
	steps = k;
	return power((x - steps * EXP_STEP_HIGH) - steps * EXP_STEP_LOW, k, 0, &u);
}

/* e^x for an x of 0.5 to 700, as a high part, which is returned, and a low part of less than a hundredth of it. u is for the work */
static inline double parts(double x, double *low, union words *u)
{
	const double *t;
	int k;

	k = _nearest(x * EXP_STEPS);
	t = &exp_table[(k & 63) * 2];
	u->w[0] = 0;
	u->w[1] = (unsigned int)(1023 + (k >> 6)) << 20;
	*low = k;
	x = (x - *low * EXP_STEP_HIGH) - *low * EXP_STEP_LOW;
	x = x + x * x * (EXP_C2 + x * (EXP_C3 + x * (EXP_C4 + x * EXP_C5)));
	*low = (t[0] * x + t[1]) * u->d;
	return t[0] * u->d;
}

double _expparts(double x, double *low)
{
	union words u;

	return parts(x, low, &u);
}

/* e^x / 2, and half of e^-x with the sign of the second argument, for an x of 0.5 to 22. Only the last sum is rounded at full size. */
double _exphalves(double x, double sign)
{
	union words u;
	double low;

	x = parts(x, &low, &u);
	sign = sign / (x + low);
	return 0.5 * x + (0.5 * low + sign);
}

double exp2(double x)
{
	union words u;
	int ix, k;

	u.d = x;
	ix = u.w[1] & 0x7fffffff;
	if (ix >= 0x40910000) {			/* 1088 */
		if (_classify(x) == FP_NAN)
			return x;
		if (_signbit(x))
			return isfinite(x) ? _underflow(0) : 0.0;
		return isfinite(x) ? _overflow(0) : x;
	}
	if (ix < 0x3c900000)
		return 1.0;
	k = _nearest(x * 64);
	return power((x - k * 0.015625) * (LN2_64 * 64), k, 0, &u);
}

/*
 * x is 2^k * m with m from 45/64 to 45/32, and m is near i/32, which is f, so that ln x = k ln 2 + ln f + ln(m/f), and the last is
 * 2 atanh(s) with s = (m - f) / (m + f), a small number. The high word of x must be that of a normal positive number.
 */
#define REDUCE(high, m, f, k, i) do { \
	(k) = ((high) >> 20) - 1023; \
	(high) &= 0xfffff; \
	(f).w[0] = 0; \
	if ((high) < 0x68000) { \
		(i) = (high) + 0x4000 >> 15; \
		(f).w[1] = 0x3ff00000 + ((i) << 15); \
		(m).w[1] = (high) | 0x3ff00000; \
		(i) += 32; \
	} else { \
		(k)++; \
		(i) = (high) + 0x8000 >> 16; \
		(f).w[1] = 0x3fe00000 + ((i) << 16); \
		(m).w[1] = (high) | 0x3fe00000; \
		(i) += 16; \
	} \
} while (0)

/* What log and the others give for a number that isn't positive, or infinite; *done says that x was one */
static double notlog(double x, int *done)
{
	*done = 1;
	switch (_classify(x)) {
	case FP_ZERO:
		return _overflow(1);
	case FP_NAN:
		return x;
	}
	if (_signbit(x))
		return _invalid();
	if (!isfinite(x))
		return x;
	*done = 0;
	return 0;
}

double log(double x)
{
	union words m, f;
	double s, z, d, powers;
	const double *t;
	int high, k, i, lost = 0;

	m.d = x;
	high = m.w[1];
	if (high < 0x100000 || high >= 0x7ff00000) {
		s = notlog(x, &i);
		if (i)
			return s;
		m.d = frexp(x, &lost);		/* a denormal number */
		high = m.w[1];
	}
	REDUCE(high, m, f, k, i);
	k += lost;
	if (k == 0 && i >= 30 && i <= 34) {	/* near 1, where the result is small: d is exact, so s, which isn't, only corrects it */
		d = m.d - 1.0;
		s = d / (m.d + 1.0);
		z = s * s;
		return d - s * (d - z * (LOG_D1 + z * (LOG_D2 + z * (LOG_D3 + z * (LOG_D4 + z * LOG_D5)))));
	}
	s = (m.d - f.d) / (m.d + f.d);
	z = s * s;
	z = s * z * (LOG_C1 + z * (LOG_C2 + z * LOG_C3));
	t = &log_table[(i - LOG_FIRST) * 2];
	if (k == 0)
		return t[0] + ((s + s) + (z + t[1]));
	powers = k;
	return (powers * LN2_HIGH + t[0]) + ((s + s) + (z + t[1] + powers * LN2_LOW));
}

/*
 * The logarithm of a normal positive number, as a high part of 24 bits, which can be multiplied exactly, and the rest.
 *
 * This is written for four registers: only the unions are in memory, and every line changes a variable in place. A number is broken in
 * two by converting it to float and back, which is quicker than clearing half of it in memory.
 */
#define SHORT(x) ((double)(float)(x))
static double logparts(double x, double *rest)
{
	union words m, f, s, both;
	double d, g, h, z, low, high, sum;
	const double *t;
	int word, k, i;

	m.d = x;
	word = m.w[1];
	REDUCE(word, m, f, k, i);
	t = &log_table[(i - LOG_FIRST) * 2];
	d = m.d - f.d;
	g = m.d + f.d;
	both.d = g;
	s.d = d / g;
	/* s with twice the precision: h, and the d that is left */
	h = SHORT(s.d);
	g = SHORT(g);
	d = d - h * g;
	d = d + h * ((g - f.d) - m.d);
	d = d / both.d;
	z = s.d * s.d;
	low = (POW_C1 + z * (POW_C2 + z * (POW_C3 + z * POW_C4))) * z * s.d;
	low = low + (d + d);
	z = k;
	low = low + (z * LN2_LOW + t[1]);
	high = z * LN2_HIGH + t[0];
	h = h + h;
	sum = high + h;
	high = high - sum;			/* exactly what the sum lacks */
	high = high + h;
	low = low + high;
	h = SHORT(sum + low);
	sum = sum - h;
	*rest = low + sum;
	return h;
}

/*
 * The logarithm to a base, from its table. A number is 2^k m, and c is nearly 1/m, with 8 bits. So the first half of m times c is exact, and
 * so is the r that it is more than 1. Then the logarithm is k log 2 - log c + log (1 + r), where all that is large is exact but for one sum,
 * whose error is known. No quotient is needed. Powers of the base are exact.
 */
static double logto(double x, const double *table)
{
	union words m;
	double low, sum, z;
	int high, k = 0, i;

	m.d = x;
	high = m.w[1];
	if (high < 0x100000 || high >= 0x7ff00000) {
		sum = notlog(x, &i);
		if (i)
			return sum;
		m.d = frexp(x, &k);		/* a denormal number */
		high = m.w[1];
	}
	k += (high >> 20) - 1023;
	high &= 0xfffff;
	if (high < 0x68000) {
		m.w[1] = high | 0x3ff00000;
		i = (high + 0x4000 >> 15) + 32 - LOG_FIRST;
	} else {
		k++;
		m.w[1] = high | 0x3fe00000;
		i = (high + 0x8000 >> 16) + 16 - LOG_FIRST;
	}
	/* From here m is r, as only the other variables fit the registers */
	if (i == 32 - LOG_FIRST) {		/* c is 1, and r may be tiny */
		z = m.d - 1.0;
		low = SHORT(z);
		m.d = low;
		low = z - low;
	} else {
		z = SHORT(m.d);
		low = m.d - z;
		low = low * log_inverses[i];
		z = z * log_inverses[i];
		z = z - 1.0;
		m.d = z;
		z = z + low;
	}
	sum = LOGR_C2 + z * (LOGR_C3 + z * (LOGR_C4 + z * (LOGR_C5 + z * (LOGR_C6 + z * (LOGR_C7 + z * (LOGR_C8 + z * LOGR_C9))))));
	sum = sum * z * z;
	low = low + sum;
	z = z + sum;
	low = low * table[0];
	z = z * table[1];
	low = low + z;
	m.d = m.d * table[0];			/* exact */
	z = k;
	low = low + z * table[3];
	z = z * table[2];			/* exact */
	table += 4 + 2 * i;
	low = low + table[1];
	z = z + table[0];			/* exact */
	sum = z + m.d;
	z = z - sum;
	z = z + m.d;				/* what the sum lacks, as r is less than z or z is 0 */
	low = low + z;
	return sum + low;
}

double log2(double x)
{
	return logto(x, log2_table);
}

double log10(double x)
{
	return logto(x, log10_table);
}

/* 0 if a number that isn't denormal or infinite has a fraction, 1 if it is odd, or 2 if even */
static int parity(int high, unsigned int low)
{
	int k = (high >> 20 & 0x7ff) - 1023;
	unsigned int word = low;

	if (k > 52)
		return 2;
	if (k < 0)
		return 0;
	if (k <= 20) {
		if (low)
			return 0;
		word = (high & 0xfffff) | 0x100000;
		k += 32;
	}
	k = 52 - k;			/* this many bits of the word are the fraction */
	return word & ((1u << k) - 1) ? 0 : 2 - (word >> k & 1);
}

double pow(double x, double y)
{
	union words part;
	double high, low;
	int hx, hy, ix, iy, k, n = 0, whole = 0, negative = 0;
	unsigned int lx, ly;

	EXTRACT_WORDS(hx, lx, x);
	EXTRACT_WORDS(hy, ly, y);
	ix = hx & 0x7fffffff;
	iy = hy & 0x7fffffff;
	if ((iy | ly) == 0 || (hx == 0x3ff00000 && lx == 0))
		return 1.0;
	if (ix > 0x7ff00000 || (ix == 0x7ff00000 && lx) || iy > 0x7ff00000 || (iy == 0x7ff00000 && ly))
		return NAN;
	if (iy == 0x7ff00000) {
		if (ix == 0x3ff00000 && lx == 0)
			return 1.0;
		return (ix >= 0x3ff00000) == (hy >= 0) ? fabs(y) : 0.0;
	}
	if (ly == 0) {
		if (hy == 0x3ff00000)
			return x;
		if (hy == (int)0xbff00000 && ix > 0x00200000 && ix < 0x7fd00000)
			return 1.0 / x;
		if (hy == 0x40000000 && ix > 0x20100000 && ix < 0x5fe00000)
			return x * x;
		if (hy == 0x3fe00000 && hx >= 0)
			return sqrt(x);
	}
	if (hx < 0) {
		whole = parity(iy, ly);
		negative = whole == 1;
	}
	if ((ix | lx) == 0 || ix == 0x7ff00000) {
		if ((ix == 0) != (hy < 0))
			return negative ? -0.0 : 0.0;
		return ix == 0 ? _overflow(negative) : copysign(x, negative ? -1.0 : 1.0);
	}
	if (hx < 0 && whole == 0)
		return _invalid();
	part.d = x;
	part.w[1] = ix;
	if (ix < 0x100000) {
		part.d = frexp(part.d, &n);		/* denormal */
		ix = 0;
	}
	if (ix == 0x3ff00000 && lx == 0)
		return negative ? -1.0 : 1.0;
	if (iy < 0x3c000000)				/* 2^-63 */
		return 1.0;
	if (iy > 0x43f00000)				/* 2^64 */
		return (ix >= 0x3ff00000) == (hy >= 0) ? _overflow(negative) : _underflow(negative);

	high = logparts(part.d, &low);
	if (n) {
		x = high + n * LN2_HIGH;
		low += (high - (x - n * LN2_HIGH)) + n * LN2_LOW;
		high = SHORT(x);
		low += x - high;
	}
	x = SHORT(y);
	low = (y - x) * high + y * low;
	high *= x;					/* exact */
	part.d = high + low;
	if ((part.w[1] & 0x7fffffff) >= 0x40880000)	/* 768 */
		return part.w[1] & 0x80000000 ? _underflow(negative) : _overflow(negative);
	k = _nearest(part.d * EXP_STEPS);
	x = k;
	return power(((high - x * EXP_STEP_HIGH) - x * EXP_STEP_LOW) + low, k, negative, &part);
}

#define B1 715094163
static const double
	c_P0 = 1.87595182427177009643,
	c_P1 = -1.88497979543377169875,
	c_P2 = 1.621429720105354466140,
	c_P3 = -0.758397934778766047437,
	c_P4 = 0.145996192886612446982;
double cbrt(double x)
{
	int	hx;
	union words u;
	double r,s,t=0.0,w;
	unsigned int sign;
	unsigned int low;
	EXTRACT_WORDS(hx,low,x);
	sign=hx&0x80000000;
	hx  ^=sign;
	if(hx>=0x7ff00000) return(x);
	if(hx<0x00100000) {
	    int e;
	    if((hx|low)==0)
		return(x);
	    x=frexp(x,&e);
	    return ldexp(cbrt(ldexp(x,e%3)),e/3);
	}
	    INSERT_WORDS(t,sign|(hx/3+B1),0);
	r=(t*t)*(t/x);
	t=t*((c_P0+r*(c_P1+r*c_P2))+((r*r)*r)*(c_P3+r*c_P4));
	u.d=t;
	low=u.w[0]+0x80000000;		/* 23 bits, so that t*t is exact */
	u.w[1]+=low<u.w[0];
	u.w[0]=low&0xc0000000;
	t=u.d;
	s=t*t;
	r=x/s;
	w=t+t;
	r=(r-t)/(w+r);
	t=t+t*r;
	return(t);
}


double hypot(double x, double y)
{
	double a,b,t1,t2,y1,y2,w;
	int j,k,ha,hb;
	GET_HIGH_WORD(ha,x);
	ha &= 0x7fffffff;
	GET_HIGH_WORD(hb,y);
	hb &= 0x7fffffff;
	if(hb > ha) {a=y;b=x;j=ha; ha=hb;hb=j;} else {a=x;b=y;}
	a = fabs(a);
	b = fabs(b);
	if((ha-hb)>0x3c00000) {return a;}
	k=0;
	if(ha > 0x5f300000) {
	   if(ha >= 0x7ff00000) {
	       unsigned int low;
	       w = NAN;
	       GET_LOW_WORD(low,a);
	       if(((ha&0xfffff)|low)==0) w = a;
	       GET_LOW_WORD(low,b);
	       if(((hb^0x7ff00000)|low)==0) w = b;
	       return w;
	   }
	   ha -= 0x25800000; hb -= 0x25800000;	k += 600;
	   SET_HIGH_WORD(a,ha);
	   SET_HIGH_WORD(b,hb);
	}
	if(hb < 0x20b00000) {
	    unsigned int low;
	    GET_LOW_WORD(low,b);
	    if((hb|low)==0) return a;
	    {
	        ha += 0x25800000;
		hb += 0x25800000;
		k -= 600;
		SET_HIGH_WORD(a,ha);
		SET_HIGH_WORD(b,hb);
	    }
	}
	w = a-b;
	if (w>b) {
	    t1 = 0;
	    SET_HIGH_WORD(t1,ha);
	    t2 = a-t1;
	    w  = sqrt(t1*t1-(b*(-b)-t2*(a+t1)));
	} else {
	    a  = a+a;
	    y1 = 0;
	    SET_HIGH_WORD(y1,hb);
	    y2 = b - y1;
	    t1 = 0;
	    SET_HIGH_WORD(t1,ha+0x00100000);
	    t2 = a - t1;
	    w  = sqrt(t1*y1-(w*(-w)-(t1*y2+t2*b)));
	}
	return k ? ldexp(w,k) : w;
}

/* The same for float */
float expf(float x) { return _narrow(exp(_widen(x))); }
float exp2f(float x) { return _narrow(exp2(_widen(x))); }
float logf(float x) { return _narrow(log(_widen(x))); }
float log2f(float x) { return _narrow(log2(_widen(x))); }
float log10f(float x) { return _narrow(log10(_widen(x))); }
float cbrtf(float x) { return _narrow(cbrt(_widen(x))); }
float powf(float x, float y) { return _narrow(pow(_widen(x), _widen(y))); }
float hypotf(float x, float y) { return _narrow(hypot(_widen(x), _widen(y))); }
