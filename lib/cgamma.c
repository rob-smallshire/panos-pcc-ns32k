/*
 * The error and gamma functions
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

static const double
	erx = 8.45062911510467529297e-01,
	efx = 1.28379167095512586316e-01,
	pp0 = 1.28379167095512558561e-01,
	pp1 = -3.25042107247001499370e-01,
	pp2 = -2.84817495755985104766e-02,
	pp3 = -5.77027029648944159157e-03,
	pp4 = -2.37630166566501626084e-05,
	qq1 = 3.97917223959155352819e-01,
	qq2 = 6.50222499887672944485e-02,
	qq3 = 5.08130628187576562776e-03,
	qq4 = 1.32494738004321644526e-04,
	qq5 = -3.96022827877536812320e-06,
	pa0 = -2.36211856075265944077e-03,
	pa1 = 4.14856118683748331666e-01,
	pa2 = -3.72207876035701323847e-01,
	pa3 = 3.18346619901161753674e-01,
	pa4 = -1.10894694282396677476e-01,
	pa5 = 3.54783043256182359371e-02,
	pa6 = -2.16637559486879084300e-03,
	qa1 = 1.06420880400844228286e-01,
	qa2 = 5.40397917702171048937e-01,
	qa3 = 7.18286544141962662868e-02,
	qa4 = 1.26171219808761642112e-01,
	qa5 = 1.36370839120290507362e-02,
	qa6 = 1.19844998467991074170e-02,
	ra0 = -9.86494403484714822705e-03,
	ra1 = -6.93858572707181764372e-01,
	ra2 = -1.05586262253232909814e+01,
	ra3 = -6.23753324503260060396e+01,
	ra4 = -1.62396669462573470355e+02,
	ra5 = -1.84605092906711035994e+02,
	ra6 = -8.12874355063065934246e+01,
	ra7 = -9.81432934416914548592e+00,
	sa1 = 1.96512716674392571292e+01,
	sa2 = 1.37657754143519042600e+02,
	sa3 = 4.34565877475229228821e+02,
	sa4 = 6.45387271733267880336e+02,
	sa5 = 4.29008140027567833386e+02,
	sa6 = 1.08635005541779435134e+02,
	sa7 = 6.57024977031928170135e+00,
	sa8 = -6.04244152148580987438e-02,
	rb0 = -9.86494292470009928597e-03,
	rb1 = -7.99283237680523006574e-01,
	rb2 = -1.77579549177547519889e+01,
	rb3 = -1.60636384855821916062e+02,
	rb4 = -6.37566443368389627722e+02,
	rb5 = -1.02509513161107724954e+03,
	rb6 = -4.83519191608651397019e+02,
	sb1 = 3.03380607434824582924e+01,
	sb2 = 3.25792512996573918826e+02,
	sb3 = 1.53672958608443695994e+03,
	sb4 = 3.19985821950859553908e+03,
	sb5 = 2.55305040643316442583e+03,
	sb6 = 4.74528541206955367215e+02,
	sb7 = -2.24409524465858183362e+01;
double erf(double x)
{
	int hx,ix;
	double R,S,P,Q,s,y,z,r;
	GET_HIGH_WORD(hx,x);
	ix = hx&0x7fffffff;
	if(ix>=0x7ff00000) {
	    return _classify(x)==FP_NAN ? x : copysign(1, x);
	}
	if(ix < 0x3feb0000) {
	    if(ix < 0x3e300000) {
		return x + efx*x;
	    }
	    z = x*x;
	    r = pp0+z*(pp1+z*(pp2+z*(pp3+z*pp4)));
	    s = 1.0+z*(qq1+z*(qq2+z*(qq3+z*(qq4+z*qq5))));
	    y = r/s;
	    return x + x*y;
	}
	if(ix < 0x3ff40000) {
	    s = fabs(x)-1.0;
	    P = pa0+s*(pa1+s*(pa2+s*(pa3+s*(pa4+s*(pa5+s*pa6)))));
	    Q = 1.0+s*(qa1+s*(qa2+s*(qa3+s*(qa4+s*(qa5+s*qa6)))));
	    if(hx>=0) return erx + P/Q; else return -erx - P/Q;
	}
	if (ix >= 0x40180000) {
	    if(hx>=0) return 1.0; else return -1.0;
	}
	x = fabs(x);
 	s = 1.0/(x*x);
	if(ix< 0x4006DB6E) {
	    R=ra0+s*(ra1+s*(ra2+s*(ra3+s*(ra4+s*(ra5+s*(ra6+s*ra7))))));
	    S=1.0+s*(sa1+s*(sa2+s*(sa3+s*(sa4+s*(sa5+s*(sa6+s*(sa7+
		s*sa8)))))));
	} else {
	    R=rb0+s*(rb1+s*(rb2+s*(rb3+s*(rb4+s*(rb5+s*rb6)))));
	    S=1.0+s*(sb1+s*(sb2+s*(sb3+s*(sb4+s*(sb5+s*(sb6+s*sb7))))));
	}
	z  = x;
	SET_LOW_WORD(z,0);
	r  =  exp(-z*z-0.5625)*exp((z-x)*(z+x)+R/S);
	if(hx>=0) return 1.0-r/x; else return  r/x-1.0;
}

double erfc(double x)
{
	int hx,ix;
	double R,S,P,Q,s,y,z,r;
	GET_HIGH_WORD(hx,x);
	ix = hx&0x7fffffff;
	if(ix>=0x7ff00000) {
	    return _classify(x)==FP_NAN ? x : hx<0 ? 2 : 0;
	}
	if(ix < 0x3feb0000) {
	    if(ix < 0x3c700000)
		return 1.0-x;
	    z = x*x;
	    r = pp0+z*(pp1+z*(pp2+z*(pp3+z*pp4)));
	    s = 1.0+z*(qq1+z*(qq2+z*(qq3+z*(qq4+z*qq5))));
	    y = r/s;
	    if(hx < 0x3fd00000) {
		return 1.0-(x+x*y);
	    } else {
		r = x*y;
		r += (x-0.5);
	        return 0.5 - r ;
	    }
	}
	if(ix < 0x3ff40000) {
	    s = fabs(x)-1.0;
	    P = pa0+s*(pa1+s*(pa2+s*(pa3+s*(pa4+s*(pa5+s*pa6)))));
	    Q = 1.0+s*(qa1+s*(qa2+s*(qa3+s*(qa4+s*(qa5+s*qa6)))));
	    if(hx>=0) {
	        z  = 1.0-erx; return z - P/Q;
	    } else {
		z = erx+P/Q; return 1.0+z;
	    }
	}
	if (ix < 0x403c0000) {
	    x = fabs(x);
 	    s = 1.0/(x*x);
	    if(ix< 0x4006DB6D) {
		R=ra0+s*(ra1+s*(ra2+s*(ra3+s*(ra4+s*(ra5+s*(ra6+s*ra7))))));
		S=1.0+s*(sa1+s*(sa2+s*(sa3+s*(sa4+s*(sa5+s*(sa6+s*(sa7+
		    s*sa8)))))));
	    } else {
		if(hx<0&&ix>=0x40180000) return 2.0;
		R=rb0+s*(rb1+s*(rb2+s*(rb3+s*(rb4+s*(rb5+s*rb6)))));
		S=1.0+s*(sb1+s*(sb2+s*(sb3+s*(sb4+s*(sb5+s*(sb6+s*sb7))))));
	    }
	    z  = x;
	    SET_LOW_WORD(z,0);
	    r  =  exp(-z*z-0.5625)*exp((z-x)*(z+x)+R/S);
	    if(hx>0) return r/x; else return 2.0-r/x;
	} else {
	    if(hx>0) return _underflow(0); else return 2.0;
	}
}

static const double
	pi = 3.14159265358979311600e+00,
	a0 = 7.72156649015328655494e-02,
	a1 = 3.22467033424113591611e-01,
	a2 = 6.73523010531292681824e-02,
	a3 = 2.05808084325167332806e-02,
	a4 = 7.38555086081402883957e-03,
	a5 = 2.89051383673415629091e-03,
	a6 = 1.19270763183362067845e-03,
	a7 = 5.10069792153511336608e-04,
	a8 = 2.20862790713908385557e-04,
	a9 = 1.08011567247583939954e-04,
	a10 = 2.52144565451257326939e-05,
	a11 = 4.48640949618915160150e-05,
	tc = 1.46163214496836224576e+00,
	tf = -1.21486290535849611461e-01,
	tt = -3.63867699703950536541e-18,
	t0 = 4.83836122723810047042e-01,
	t1 = -1.47587722994593911752e-01,
	t2 = 6.46249402391333854778e-02,
	t3 = -3.27885410759859649565e-02,
	t4 = 1.79706750811820387126e-02,
	t5 = -1.03142241298341437450e-02,
	t6 = 6.10053870246291332635e-03,
	t7 = -3.68452016781138256760e-03,
	t8 = 2.25964780900612472250e-03,
	t9 = -1.40346469989232843813e-03,
	t10 = 8.81081882437654011382e-04,
	t11 = -5.38595305356740546715e-04,
	t12 = 3.15632070903625950361e-04,
	t13 = -3.12754168375120860518e-04,
	t14 = 3.35529192635519073543e-04,
	u0 = -7.72156649015328655494e-02,
	u1 = 6.32827064025093366517e-01,
	u2 = 1.45492250137234768737e+00,
	u3 = 9.77717527963372745603e-01,
	u4 = 2.28963728064692451092e-01,
	u5 = 1.33810918536787660377e-02,
	v1 = 2.45597793713041134822e+00,
	v2 = 2.12848976379893395361e+00,
	v3 = 7.69285150456672783825e-01,
	v4 = 1.04222645593369134254e-01,
	v5 = 3.21709242282423911810e-03,
	s0 = -7.72156649015328655494e-02,
	s1 = 2.14982415960608852501e-01,
	s2 = 3.25778796408930981787e-01,
	s3 = 1.46350472652464452805e-01,
	s4 = 2.66422703033638609560e-02,
	s5 = 1.84028451407337715652e-03,
	s6 = 3.19475326584100867617e-05,
	r1 = 1.39200533467621045958e+00,
	r2 = 7.21935547567138069525e-01,
	r3 = 1.71933865632803078993e-01,
	r4 = 1.86459191715652901344e-02,
	r5 = 7.77942496381893596434e-04,
	r6 = 7.32668430744625636189e-06,
	w0 = 4.18938533204672725052e-01,
	w1 = 8.33333333333329678849e-02,
	w2 = -2.77777777728775536470e-03,
	w3 = 7.93650558643019558500e-04,
	w4 = -5.95187557450339963135e-04,
	w5 = 8.36339918996282139126e-04,
	w6 = -1.63092934096575273989e-03;
static double sin_pi(double x)
{
	double vz;
	double y,z;
	int n;
	y = -x;
	vz = y+0x1p52;
	z = vz-0x1p52;
	if (z == y)
	    return 0.0;
	vz = y+0x1p50;
	GET_LOW_WORD(n,vz);
	z = vz-0x1p50;
	if (z > y) {
	    z -= 0.25;
	    n--;
	}
	n &= 7;
	y = y - z + n * 0.25;
	switch (n) {
	    case 0:   y =  _ksin(pi*y,0.0,0); break;
	    case 1:
	    case 2:   y =  _kcos(pi*(0.5-y),0.0); break;
	    case 3:
	    case 4:   y =  _ksin(pi*(1.0-y),0.0,0); break;
	    case 5:
	    case 6:   y = -_kcos(pi*(y-1.5),0.0); break;
	    default:  y =  _ksin(pi*(y-2.0),0.0,0); break;
	    }
	return -y;
}

static double lgamma_r(double x, int *signgamp)
{
	double nadj,p,p1,p2,p3,q,r,t,w,y,z;
	int hx;
	int i,ix,lx;
	EXTRACT_WORDS(hx,lx,x);
	*signgamp = 1;
	ix = hx&0x7fffffff;
	if(ix>=0x7ff00000) return fabs(x);
	*signgamp = 1-2*((unsigned int)hx>>31);
	if(ix<0x3c700000) {
	    if((ix|lx)==0)
	        return _overflow(0);
	    return -log(fabs(x));
	}
	if(hx<0) {
	    *signgamp = 1;
	    if(ix>=0x43300000)
		return _overflow(0);
	    t = sin_pi(x);
	    if(t==0.0) return _overflow(0);
	    nadj = log(pi/fabs(t*x));
	    if(t<0.0) *signgamp = -1;
	    x = -x;
	}
	if((((ix-0x3ff00000)|lx)==0)||(((ix-0x40000000)|lx)==0)) r = 0;
	else if(ix<0x40000000) {
	    if(ix<=0x3feccccc) {
		r = -log(x);
		if(ix>=0x3FE76944) {y = 1.0-x; i= 0;}
		else if(ix>=0x3FCDA661) {y= x-(tc-1.0); i=1;}
	  	else {y = x; i=2;}
	    } else {
	  	r = 0.0;
	        if(ix>=0x3FFBB4C3) {y=2.0-x;i=0;}
	        else if(ix>=0x3FF3B4C4) {y=x-tc;i=1;}
		else {y=x-1.0;i=2;}
	    }
	    switch(i) {
	      case 0:
		z = y*y;
		p1 = a0+z*(a2+z*(a4+z*(a6+z*(a8+z*a10))));
		p2 = z*(a1+z*(a3+z*(a5+z*(a7+z*(a9+z*a11)))));
		p  = y*p1+p2;
		r  += p-y/2; break;
	      case 1:
		z = y*y;
		w = z*y;
		p1 = t0+w*(t3+w*(t6+w*(t9 +w*t12)));
		p2 = t1+w*(t4+w*(t7+w*(t10+w*t13)));
		p3 = t2+w*(t5+w*(t8+w*(t11+w*t14)));
		p  = z*p1-(tt-w*(p2+y*p3));
		r += tf + p; break;
	      case 2:
		p1 = y*(u0+y*(u1+y*(u2+y*(u3+y*(u4+y*u5)))));
		p2 = 1.0+y*(v1+y*(v2+y*(v3+y*(v4+y*v5))));
		r += p1/p2-y/2;
	    }
	}
	else if(ix<0x40200000) {
	    i = x;
	    y = x-i;
	    p = y*(s0+y*(s1+y*(s2+y*(s3+y*(s4+y*(s5+y*s6))))));
	    q = 1.0+y*(r1+y*(r2+y*(r3+y*(r4+y*(r5+y*r6)))));
	    r = y/2+p/q;
	    z = 1.0;
	    switch(i) {
	    case 7: z *= (y+6);
	    case 6: z *= (y+5);
	    case 5: z *= (y+4);
	    case 4: z *= (y+3);
	    case 3: z *= (y+2);
		    r += log(z); break;
	    }
	} else if (ix < 0x43700000) {
	    t = log(x);
	    z = 1.0/x;
	    y = z*z;
	    w = w0+z*(w1+y*(w2+y*(w3+y*(w4+y*(w5+y*w6)))));
	    r = (x-0.5)*(t-1.0)+w;
	} else
	    r =  x>2.5563481638716906e+305 ? _overflow(0) : x*(log(x)-1.0);
	if(hx<0) r = nadj - r;
	return r;
}

int signgam;

double lgamma(double x)
{
	return lgamma_r(x, &signgam);
}

/* The gamma function is musl's, with the coefficients of Lanczos's approximation from Boost: see LICENSE-maths.txt */
#define N 12

static const double gmhalf = 5.524680040776729583740234375;
static const double Snum[N+1] = {
	23531376880.410759688572007674451636754734846804940,
	42919803642.649098768957899047001988850926355848959,
	35711959237.355668049440185451547166705960488635843,
	17921034426.037209699919755754458931112671403265390,
	6039542586.3520280050642916443072979210699388420708,
	1439720407.3117216736632230727949123939715485786772,
	248874557.86205415651146038641322942321632125127801,
	31426415.585400194380614231628318205362874684987640,
	2876370.6289353724412254090516208496135991145378768,
	186056.26539522349504029498971604569928220784236328,
	8071.6720023658162106380029022722506138218516325024,
	210.82427775157934587250973392071336271166969580291,
	2.5066282746310002701649081771338373386264310793408,
};
static const double Sden[N+1] = {
	0, 39916800, 120543840, 150917976, 105258076, 45995730, 13339535,
	2637558, 357423, 32670, 1925, 66, 1,
};

static const double fact[] = {
	1, 1, 2, 6, 24, 120, 720, 5040.0, 40320.0, 362880.0, 3628800.0, 39916800.0,
	479001600.0, 6227020800.0, 87178291200.0, 1307674368000.0, 20922789888000.0,
	355687428096000.0, 6402373705728000.0, 121645100408832000.0,
	2432902008176640000.0, 51090942171709440000.0, 1124000727777607680000.0,
};

static double S(double x)
{
	double num = 0, den = 0;
	int i;

	if (x < 8)
		for (i = N; i >= 0; i--) {
			num = num * x + Snum[i];
			den = den * x + Sden[i];
		}
	else
		for (i = 0; i <= N; i++) {
			num = num / x + Snum[i];
			den = den / x + Sden[i];
		}
	return num/den;
}

double tgamma(double x)
{
	union words u;
	double absx, y;
	double dy, z, r;
	unsigned int ix;
	int sign;

	u.d = x;
	ix = u.w[1] & 0x7fffffff;
	sign = u.w[1] >> 31;

	if (ix >= 0x7ff00000)
		return _classify(x) == FP_NAN || !sign ? x : _invalid();
	if (ix < (0x3ff-54)<<20)
		return ix < 0x40000 ? _overflow(sign) : ldexp(1/ldexp(x, 64), 64);

	if (x == floor(x)) {
		if (sign)
			return _invalid();
		if (x <= sizeof fact/sizeof *fact)
			return fact[(int)x - 1];
	}

	if (ix >= 0x40670000) {
		if (sign) {
			if (floor(x) * 0.5 == floor(x * 0.5))
				return _underflow(0);
			return _underflow(1);
		}
		return _overflow(0);
	}

	if (x > 171.62437695630271)
		return _overflow(0);

	absx = sign ? -x : x;

	y = absx + gmhalf;
	if (absx > gmhalf) {
		dy = y - absx;
		dy -= gmhalf;
	} else {
		dy = y - gmhalf;
		dy -= absx;
	}

	z = absx - 0.5;
	r = S(absx) * exp(-y);
	if (x < 0) {

		r = pi / (sin_pi(x) * absx * r);
		dy = -dy;
		z = -z;
	}
	r += dy * (gmhalf+0.5) * r / y;
	z = pow(y, 0.5*z);
	y = r * z * z;
	return y;
}

/* The same for float */
float erff(float x) { return _narrow(erf(_widen(x))); }
float erfcf(float x) { return _narrow(erfc(_widen(x))); }
float lgammaf(float x) { return _narrow(lgamma(_widen(x))); }
float tgammaf(float x) { return _narrow(tgamma(_widen(x))); }
