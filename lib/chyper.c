/*
 * Hyperbolic functions, and exponentials and logarithms of numbers near 0 and 1
 *
 * From FreeBSD's msun, release 13.2, changed for the NS32081: no result is infinite, as that would trap, and neither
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
#define WANT_SINH
#include "maths_tables.h"

static const double
	e_o_threshold = 7.09782712893383973096e+02,
	e_ln2_hi = 6.93147180369123816490e-01,
	e_ln2_lo = 1.90821492927058770002e-10,
	e_invln2 = 1.44269504088896338700e+00,
	e_Q1 = -3.33333333333331316428e-02,
	e_Q2 = 1.58730158725481460165e-03,
	e_Q3 = -7.93650757867487942473e-05,
	e_Q4 = 4.00821782732936239552e-06,
	e_Q5 = -2.01099218183624371326e-07;
double expm1(double x)
{
	double y,hi,lo,c,t,e,hxs,hfx,r1,twopk;
	int k,xsb;
	unsigned int hx;
	GET_HIGH_WORD(hx,x);
	xsb = hx&0x80000000;
	hx &= 0x7fffffff;
	if(hx >= 0x4043687A) {
	    if(hx >= 0x40862E42) {
                if(hx>=0x7ff00000) {
		    unsigned int low;
		    GET_LOW_WORD(low,x);
		    if(((hx&0xfffff)|low)!=0)
		         return x;
		    else return (xsb==0)? x:-1.0;
	        }
	        if(x > e_o_threshold) return _overflow(0);
	    }
	    if(xsb!=0) {
		return -1.0;
	    }
	}
	if(hx > 0x3fd62e42) {
	    if(hx < 0x3FF0A2B2) {
		if(xsb==0)
		    {hi = x - e_ln2_hi; lo =  e_ln2_lo;  k =  1;}
		else
		    {hi = x + e_ln2_hi; lo = -e_ln2_lo;  k = -1;}
	    } else {
		k  = e_invln2*x+((xsb==0)?0.5:-0.5);
		t  = k;
		hi = x - t*e_ln2_hi;
		lo = t*e_ln2_lo;
	    }
	    x = hi - lo;
	    c  = (hi-x)-lo;
	}
	else if(hx < 0x3c900000) return x;
	else k = 0;
	hfx = 0.5*x;
	hxs = x*hfx;
	r1 = 1.0+hxs*(e_Q1+hxs*(e_Q2+hxs*(e_Q3+hxs*(e_Q4+hxs*e_Q5))));
	t  = 3.0-r1*hfx;
	e  = hxs*((r1-t)/(6.0 - x*t));
	if(k==0) return x - (x*e-hxs);
	else {
	    INSERT_WORDS(twopk,((unsigned int)(0x3ff+k))<<20,0);
	    e  = (x*(e-c)-c);
	    e -= hxs;
	    if(k== -1) return 0.5*(x-e)-0.5;
	    if(k==1) {
	       	if(x < -0.25) return -2.0*(e-(x+0.5));
	       	else 	      return  1.0+2.0*(x-e);
	    }
	    if (k <= -2 || k>56) {
	        y = 1.0-(e-x);
		if (k == 1024) y = ldexp(y,k);
		else y = y*twopk;
	        return y-1.0;
	    }
	    t = 1.0;
	    if(k<20) {
	        SET_HIGH_WORD(t,0x3ff00000 - (0x200000>>k));
	       	y = t-(e-x);
		y = y*twopk;
	   } else {
		SET_HIGH_WORD(t,((0x3ff-k)<<20));
	       	y = x-(e+t);
	       	y += 1.0;
		y = y*twopk;
	    }
	}
	return y;
}

static const double
	l_ln2_hi = 6.93147180369123816490e-01,
	l_ln2_lo = 1.90821492927058770002e-10,
	l_Lp1 = 6.666666666666735130e-01,
	l_Lp2 = 3.999999999940941908e-01,
	l_Lp3 = 2.857142874366239149e-01,
	l_Lp4 = 2.222219843214978396e-01,
	l_Lp5 = 1.818357216161805012e-01,
	l_Lp6 = 1.531383769920937332e-01,
	l_Lp7 = 1.479819860511658591e-01;
double log1p(double x)
{
	double hfsq,f,c,s,z,R,u;
	int k,hx,hu,ax;
	GET_HIGH_WORD(hx,x);
	ax = hx&0x7fffffff;
	k = 1;
	if (hx < 0x3FDA827A) {
	    if(ax>=0x3ff00000) {
		if(ax<0x7ff00000&&x==-1.0) return _overflow(1);
		else return _classify(x)==FP_NAN ? x : _invalid();
	    }
	    if(ax<0x3e200000) {
		if(ax<0x3c900000)
		    return x;
		else
		    return x - x*x*0.5;
	    }
	    if(hx>0||hx<=((int)0xbfd2bec4)) {
		k=0;f=x;hu=1;}
	}
	if (hx >= 0x7ff00000) return x;
	if(k!=0) {
	    if(hx<0x43400000) {
		u = 1.0+x;
		GET_HIGH_WORD(hu,u);
	        k  = (hu>>20)-1023;
	        c  = (k>0)? 1.0-(u-x):x-(u-1.0);
		c /= u;
	    } else {
		u  = x;
		GET_HIGH_WORD(hu,u);
	        k  = (hu>>20)-1023;
		c  = 0;
	    }
	    hu &= 0x000fffff;
	    if(hu<0x6a09e) {
	        SET_HIGH_WORD(u,hu|0x3ff00000);
	    } else {
	        k += 1;
		SET_HIGH_WORD(u,hu|0x3fe00000);
	        hu = (0x00100000-hu)>>2;
	    }
	    f = u-1.0;
	}
	hfsq=0.5*f*f;
	if(hu==0) {
	    if(f==0.0) {
		if(k==0) {
		    return 0.0;
		} else {
		    c += k*l_ln2_lo;
		    return k*l_ln2_hi+c;
		}
	    }
	    R = hfsq*(1.0-0.66666666666666666*f);
	    if(k==0) return f-R; else
	    	     return k*l_ln2_hi-((R-(k*l_ln2_lo+c))-f);
	}
 	s = f/(2.0+f);
	z = s*s;
	R = z*(l_Lp1+z*(l_Lp2+z*(l_Lp3+z*(l_Lp4+z*(l_Lp5+z*(l_Lp6+z*l_Lp7))))));
	if(k==0) return f-(hfsq-s*(hfsq+R)); else
		 return k*l_ln2_hi-((hfsq-(s*(hfsq+R)+(k*l_ln2_lo+c)))-f);
}


/*
 * sinh, cosh and tanh aren't from msun. For small arguments there is a polynomial or a quotient. For the others e^x comes in two parts
 * from cexp.c, so that only the last sum of the result is rounded at its full size.
 */

/* e^x / 2, or minus that, for an x of 22 or more, where e^-x is too small to matter. An infinity can't be negated: that would trap. */
static double large(double x, int negative)
{
	double low, high;

	if (x < 700)
		return (negative ? -0.5 : 0.5) * exp(x);
	if (x > 710.4758600739439)
		return _overflow(negative);
	/* 2^512 is e to 512 times the high part of ln 2, which is exact, and a little more, for which the constant is */
	high = _expparts(x - 512 * 6.93147180369123816490e-01, &low);
	high = high + (low - (high + low) * 9.77005996059502e-08);
	return ldexp(negative ? -high : high, 511);
}

double sinh(double x)
{
	double z;
	int ix, negative;

	GET_HIGH_WORD(ix, x);
	negative = ix < 0;
	ix &= 0x7fffffff;
	if (ix < 0x3ff00000) {
		if (ix < 0x3e300000)
			return x;
		z = x * x;
		return x + x * z * (SINH_C1 + z * (SINH_C2 + z * (SINH_C3 + z * (SINH_C4 + z * (SINH_C5 + z * (SINH_C6 + z * SINH_C7))))));
	}
	if (ix >= 0x7ff00000)
		return x;
	z = negative ? -x : x;			/* fabs would be a call */
	if (ix >= 0x40360000)
		return large(z, negative);
	z = _exphalves(z, -0.5);
	return negative ? -z : z;
}

double cosh(double x)
{
	double z;
	int ix, negative;

	GET_HIGH_WORD(ix, x);
	negative = ix < 0;
	ix &= 0x7fffffff;
	if (ix >= 0x7ff00000)
		return fabs(x);
	z = negative ? -x : x;
	if (ix < 0x3fe00000) {			/* 1 + 2 sinh(x/2)^2 */
		if (ix < 0x3e300000)
			return 1.0;
		z = sinh(0.5 * z);
		return 1.0 + 2.0 * z * z;
	}
	return ix < 0x40360000 ? _exphalves(z, 0.5) : large(z, 0);
}

double tanh(double x)
{
	double z, high, low, d;
	int ix, negative;

	GET_HIGH_WORD(ix, x);
	negative = ix < 0;
	ix &= 0x7fffffff;
	if (ix < 0x3fe66666) {			/* 0.7 */
		if (ix < 0x3e300000)
			return x;
		z = x * x;
		d = 1.0 + z * (TANH_Q1 + z * (TANH_Q2 + z * TANH_Q3));
		return x + x * z * (TANH_P0 + z * (TANH_P1 + z * TANH_P2)) / d;
	}
	if (ix >= 0x7ff00000 && _classify(x) == FP_NAN)
		return x;
	z = 1.0;
	if (ix < 0x40360000) {			/* 1 - 2 / (e^2x + 1), with what the sums lack */
		z = x + x;
		high = _expparts(negative ? -z : z, &low);
		z = 1.0 + high;
		d = 1.0 - (z - high);
		d = d + low;
		high = z + d;
		z = high - z;
		d = d - z;			/* high + d is e^2x + 1 */
		z = 2.0 / high;
		d = d * z;
		d = d * z * 0.5;
		high = 1.0 - z;
		z = (1.0 - high) - z;
		d = d + z;
		z = high + d;
	}
	return negative ? -z : z;
}

static const double
	as_ln2 = 6.93147180559945286227e-01;
double asinh(double x)
{
	double t,w;
	int hx,ix;
	GET_HIGH_WORD(hx,x);
	ix = hx&0x7fffffff;
	if(ix>=0x7ff00000) return x;
	if(ix< 0x3e300000) {
	    return x;
	}
	if(ix>0x41b00000) {
	    w = log(fabs(x))+as_ln2;
	} else if (ix>0x40000000) {
	    t = fabs(x);
	    w = log(2.0*t+1.0/(sqrt(x*x+1.0)+t));
	} else {
	    t = x*x;
	    w =log1p(fabs(x)+t/(1.0+sqrt(1.0+t)));
	}
	if(hx>0) return w; else return -w;
}

double acosh(double x)
{
	double t;
	int hx;
	unsigned int lx;
	EXTRACT_WORDS(hx,lx,x);
	if(hx<0x3ff00000) {
	    return _classify(x)==FP_NAN ? x : _invalid();
	} else if(hx >=0x41b00000) {
	    if(hx >=0x7ff00000) {
	        return x;
	    } else
		return log(x)+as_ln2;
	} else if(((hx-0x3ff00000)|lx)==0) {
	    return 0.0;
	} else if (hx > 0x40000000) {
	    t=x*x;
	    return log(2.0*x-1.0/(x+sqrt(t-1.0)));
	} else {
	    t = x-1.0;
	    return log1p(t+sqrt(2.0*t+t*t));
	}
}


double atanh(double x)
{
	double t;
	int hx,ix;
	unsigned int lx;
	EXTRACT_WORDS(hx,lx,x);
	ix = hx&0x7fffffff;
	if ((ix|((lx|(-lx))>>31))>0x3ff00000)
	    return _classify(x)==FP_NAN ? x : _invalid();
	if(ix==0x3ff00000)
	    return _overflow(hx<0);
	if(ix<0x3e300000) return x;
	SET_HIGH_WORD(x,ix);
	if(ix<0x3fe00000) {
	    t = x+x;
	    t = 0.5*log1p(t+t*x/(1.0-x));
	} else
	    t = 0.5*log1p((x+x)/(1.0-x));
	if(hx>=0) return t; else return -t;
}

/* The same for float */
float expm1f(float x) { return _narrow(expm1(_widen(x))); }
float log1pf(float x) { return _narrow(log1p(_widen(x))); }
float sinhf(float x) { return _narrow(sinh(_widen(x))); }
float coshf(float x) { return _narrow(cosh(_widen(x))); }
float tanhf(float x) { return _narrow(tanh(_widen(x))); }
float asinhf(float x) { return _narrow(asinh(_widen(x))); }
float acoshf(float x) { return _narrow(acosh(_widen(x))); }
float atanhf(float x) { return _narrow(atanh(_widen(x))); }
