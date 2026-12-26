/*
 * Exponentials, logarithms, powers, cube roots and hypot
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
	e_halF[2] = {0.5,-0.5,},
	e_o_threshold = 7.09782712893383973096e+02,
	e_u_threshold = -7.45133219101941108420e+02,
	e_ln2HI[2] = { 6.93147180369123816490e-01, -6.93147180369123816490e-01,},
	e_ln2LO[2] = { 1.90821492927058770002e-10, -1.90821492927058770002e-10,},
	e_invln2 = 1.44269504088896338700e+00,
	e_P1 = 1.66666666666666019037e-01,
	e_P2 = -2.77777777770155933842e-03,
	e_P3 = 6.61375632143793436117e-05,
	e_P4 = -1.65339022054652515390e-06,
	e_P5 = 4.13813679705723846039e-08;
double exp(double x)
{
	double y,hi=0.0,lo=0.0,c,t;
	int k=0,xsb;
	unsigned int hx;
	GET_HIGH_WORD(hx,x);
	xsb = (hx>>31)&1;
	hx &= 0x7fffffff;
	if(hx >= 0x40862E42) {
            if(hx>=0x7ff00000) {
	        unsigned int lx;
		GET_LOW_WORD(lx,x);
		if(((hx&0xfffff)|lx)!=0)
		     return x;
		else return (xsb==0)? x:0.0;
	    }
	    if(x > e_o_threshold) return _overflow(0);
	    if(x < e_u_threshold) return _underflow(0);
	}
	if(hx > 0x3fd62e42) {
	    if(hx < 0x3FF0A2B2) {
		hi = x-e_ln2HI[xsb]; lo=e_ln2LO[xsb]; k = 1-xsb-xsb;
	    } else {
		k  = (int)(e_invln2*x+e_halF[xsb]);
		t  = k;
		hi = x - t*e_ln2HI[0];
		lo = t*e_ln2LO[0];
	    }
	    x = hi - lo;
	}
	else if(hx < 0x3e300000) return 1.0+x;
	else k = 0;
	t  = x*x;
	c  = x - t*(e_P1+t*(e_P2+t*(e_P3+t*(e_P4+t*e_P5))));
	if(k==0) 	return 1.0-((x*c)/(c-2.0)-x);
	else 		y = 1.0-((lo-(x*c)/(2.0-c))-hi);
	return ldexp(y,k);
}

static const double
	l_ln2_hi = 6.93147180369123816490e-01,
	l_ln2_lo = 1.90821492927058770002e-10,
	l_Lg1 = 6.666666666666735130e-01,
	l_Lg2 = 3.999999999940941908e-01,
	l_Lg3 = 2.857142874366239149e-01,
	l_Lg4 = 2.222219843214978396e-01,
	l_Lg5 = 1.818357216161805012e-01,
	l_Lg6 = 1.531383769920937332e-01,
	l_Lg7 = 1.479819860511658591e-01;
double log(double x)
{
	double hfsq,f,s,z,R,w,t1,t2,dk;
	int k,hx,i,j;
	unsigned int lx;
	EXTRACT_WORDS(hx,lx,x);
	k=0;
	if (hx < 0x00100000) {
	    if (((hx&0x7fffffff)|lx)==0)
		return _overflow(1);
	    if (hx<0) return hx < (int)0xfff00000 || (hx == (int)0xfff00000 && lx == 0) ? _invalid() : x;
	    x = frexp(x,&k);		/* a denormal number, which it makes a normal one */
	    GET_HIGH_WORD(hx,x);
	}
	if (hx >= 0x7ff00000) return x;
	k += (hx>>20)-1023;
	hx &= 0x000fffff;
	i = (hx+0x95f64)&0x100000;
	SET_HIGH_WORD(x,hx|(i^0x3ff00000));
	k += (i>>20);
	f = x-1.0;
	if((0x000fffff&(2+hx))<3) {
	    if(f==0.0) {
		if(k==0) {
		    return 0.0;
		} else {
		    dk=(double)k;
		    return dk*l_ln2_hi+dk*l_ln2_lo;
		}
	    }
	    R = f*f*(0.5-0.33333333333333333*f);
	    if(k==0) return f-R; else {dk=(double)k;
	    	     return dk*l_ln2_hi-((R-dk*l_ln2_lo)-f);}
	}
 	s = f/(2.0+f);
	dk = (double)k;
	z = s*s;
	i = hx-0x6147a;
	w = z*z;
	j = 0x6b851-hx;
	t1= w*(l_Lg2+w*(l_Lg4+w*l_Lg6));
	t2= z*(l_Lg1+w*(l_Lg3+w*(l_Lg5+w*l_Lg7)));
	i |= j;
	R = t2+t1;
	if(i>0) {
	    hfsq=0.5*f*f;
	    if(k==0) return f-(hfsq-s*(hfsq+R)); else
		     return dk*l_ln2_hi-((hfsq-(s*(hfsq+R)+dk*l_ln2_lo))-f);
	} else {
	    if(k==0) return f-s*(f-R); else
		     return dk*l_ln2_hi-((s*(f-R)-dk*l_ln2_lo)-f);
	}
}

static double k_log1p(double f)
{
	double hfsq,s,z,R,w,t1,t2;
 	s = f/(2.0+f);
	z = s*s;
	w = z*z;
	t1= w*(l_Lg2+w*(l_Lg4+w*l_Lg6));
	t2= z*(l_Lg1+w*(l_Lg3+w*(l_Lg5+w*l_Lg7)));
	R = t2+t1;
	hfsq=0.5*f*f;
	return s*(hfsq+R);
}

static const double
	l2_ivln2hi = 1.44269504072144627571e+00,
	l2_ivln2lo = 1.67517131648865118353e-10;
double log2(double x)
{
	double f,hfsq,hi,lo,r,val_hi,val_lo,w,y;
	int i,k,hx;
	unsigned int lx;
	EXTRACT_WORDS(hx,lx,x);
	k=0;
	if (hx < 0x00100000) {
	    if (((hx&0x7fffffff)|lx)==0)
		return _overflow(1);
	    if (hx<0) return hx < (int)0xfff00000 || (hx == (int)0xfff00000 && lx == 0) ? _invalid() : x;
	    x = frexp(x,&k);		/* a denormal number, which it makes a normal one */
	    GET_HIGH_WORD(hx,x);
	}
	if (hx >= 0x7ff00000) return x;
	if (hx == 0x3ff00000 && lx == 0)
	    return 0.0;
	k += (hx>>20)-1023;
	hx &= 0x000fffff;
	i = (hx+0x95f64)&0x100000;
	SET_HIGH_WORD(x,hx|(i^0x3ff00000));
	k += (i>>20);
	y = (double)k;
	f = x - 1.0;
	hfsq = 0.5*f*f;
	r = k_log1p(f);
	hi = f - hfsq;
	SET_LOW_WORD(hi,0);
	lo = (f - hi) - hfsq + r;
	val_hi = hi*l2_ivln2hi;
	val_lo = (lo+hi)*l2_ivln2lo + lo*l2_ivln2hi;
	w = y + val_hi;
	val_lo += (y - w) + val_hi;
	val_hi = w;
	return val_lo + val_hi;
}

static const double
	l10_ivln10hi = 4.34294481878168880939e-01,
	l10_ivln10lo = 2.50829467116452752298e-11,
	l10_log10_2hi = 3.01029995663611771306e-01,
	l10_log10_2lo = 3.69423907715893078616e-13;
double log10(double x)
{
	double f,hfsq,hi,lo,r,val_hi,val_lo,w,y,y2;
	int i,k,hx;
	unsigned int lx;
	EXTRACT_WORDS(hx,lx,x);
	k=0;
	if (hx < 0x00100000) {
	    if (((hx&0x7fffffff)|lx)==0)
		return _overflow(1);
	    if (hx<0) return hx < (int)0xfff00000 || (hx == (int)0xfff00000 && lx == 0) ? _invalid() : x;
	    x = frexp(x,&k);		/* a denormal number, which it makes a normal one */
	    GET_HIGH_WORD(hx,x);
	}
	if (hx >= 0x7ff00000) return x;
	if (hx == 0x3ff00000 && lx == 0)
	    return 0.0;
	k += (hx>>20)-1023;
	hx &= 0x000fffff;
	i = (hx+0x95f64)&0x100000;
	SET_HIGH_WORD(x,hx|(i^0x3ff00000));
	k += (i>>20);
	y = (double)k;
	f = x - 1.0;
	hfsq = 0.5*f*f;
	r = k_log1p(f);
	hi = f - hfsq;
	SET_LOW_WORD(hi,0);
	lo = (f - hi) - hfsq + r;
	val_hi = hi*l10_ivln10hi;
	y2 = y*l10_log10_2hi;
	val_lo = y*l10_log10_2lo + (lo+hi)*l10_ivln10lo + lo*l10_ivln10hi;
	w = y2 + val_hi;
	val_lo += (y2 - w) + val_hi;
	val_hi = w;
	return val_lo + val_hi;
}

static const double
	p_bp[] = {1.0, 1.5,},
	p_dp_h[] = { 0.0, 5.84962487220764160156e-01,},
	p_dp_l[] = { 0.0, 1.35003920212974897128e-08,},
	p_qrtr = 0.25,
	p_thrd = 3.3333333333333331e-01,
	p_L1 = 5.99999999999994648725e-01,
	p_L2 = 4.28571428578550184252e-01,
	p_L3 = 3.33333329818377432918e-01,
	p_L4 = 2.72728123808534006489e-01,
	p_L5 = 2.30660745775561754067e-01,
	p_L6 = 2.06975017800338417784e-01,
	p_P1 = 1.66666666666666019037e-01,
	p_P2 = -2.77777777770155933842e-03,
	p_P3 = 6.61375632143793436117e-05,
	p_P4 = -1.65339022054652515390e-06,
	p_P5 = 4.13813679705723846039e-08,
	p_lg2 = 6.93147180559945286227e-01,
	p_lg2_h = 6.93147182464599609375e-01,
	p_lg2_l = -1.90465429995776804525e-09,
	p_ovt = 8.0085662595372944372e-0017,
	p_cp = 9.61796693925975554329e-01,
	p_cp_h = 9.61796700954437255859e-01,
	p_cp_l = -7.02846165095275826516e-09,
	p_ivln2 = 1.44269504088896338700e+00,
	p_ivln2_h = 1.44269502162933349609e+00,
	p_ivln2_l = 1.92596299112661746887e-08;
double pow(double x, double y)
{
	double z,ax,z_h,z_l,p_h,p_l;
	double y1,t1,t2,r,s,t,u,v,w;
	int i,j,k,yisint,n;
	int hx,hy,ix,iy;
	unsigned int lx,ly;
	EXTRACT_WORDS(hx,lx,x);
	EXTRACT_WORDS(hy,ly,y);
	ix = hx&0x7fffffff;  iy = hy&0x7fffffff;
	if((iy|ly)==0) return 1.0;
	if (hx==0x3ff00000 && lx == 0) return 1.0;
	if(ix > 0x7ff00000 || ((ix==0x7ff00000)&&(lx!=0)) ||
	   iy > 0x7ff00000 || ((iy==0x7ff00000)&&(ly!=0)))
	    return NAN;
	yisint  = 0;
	if(hx<0) {
	    if(iy>=0x43400000) yisint = 2;
	    else if(iy>=0x3ff00000) {
		k = (iy>>20)-0x3ff;
		if(k>20) {
		    j = ly>>(52-k);
		    if(((unsigned int)j<<(52-k))==ly) yisint = 2-(j&1);
		} else if(ly==0) {
		    j = iy>>(20-k);
		    if((j<<(20-k))==iy) yisint = 2-(j&1);
		}
	    }
	}
	if(ly==0) {
	    if (iy==0x7ff00000) {
	        if(((ix-0x3ff00000)|lx)==0)
		    return  1.0;
	        else if (ix >= 0x3ff00000)
		    return (hy>=0)? y: 0.0;
	        else
		    return (hy<0)?fabs(y): 0.0;
	    }
	    if(iy==0x3ff00000) {
		if(hy>=0) return x;
		if(ix>0x00100000 && ix<0x7fd00000) return 1.0/x;
	    }
	    if(hy==0x40000000 && ix>0x20100000 && ix<0x5fe00000) return x*x;
	    if(hy==0x3fe00000) {
		if(hx>=0)
		return sqrt(x);
	    }
	}
	ax   = fabs(x);
	if(lx==0) {
	    if(ix==0x7ff00000||ix==0||ix==0x3ff00000){
		z = ax;
		if(hy<0) {
		    if(ix==0) return _overflow(hx<0 && yisint==1);
		    if(ix==0x7ff00000) z = 0.0;
		}
		if(hx<0) {
		    if(((ix-0x3ff00000)|yisint)==0) {
			return _invalid();
		    } else if(yisint==1)
			z = -z;
		}
		return z;
	    }
	}
	n = ((unsigned int)hx>>31)-1;
	if((n|yisint)==0) return _invalid();
	s = 1.0;
	if((n|(yisint-1))==0) s = -1.0;
	if(iy>0x41e00000) {
	    if(iy>0x43f00000){
		if(ix<=0x3fefffff) return (hy<0)? _overflow(0):_underflow(0);
		if(ix>=0x3ff00000) return (hy>0)? _overflow(0):_underflow(0);
	    }
	    if(ix<0x3fefffff) return (hy<0)? _overflow(s<0):_underflow(s<0);
	    if(ix>0x3ff00000) return (hy>0)? _overflow(s<0):_underflow(s<0);
	    t = ax-1.0;
	    w = (t*t)*(0.5-t*(p_thrd-t*p_qrtr));
	    u = p_ivln2_h*t;
	    v = t*p_ivln2_l-w*p_ivln2;
	    t1 = u+v;
	    SET_LOW_WORD(t1,0);
	    t2 = v-(t1-u);
	} else {
	    double ss,s2,s_h,s_l,t_h,t_l;
	    n = 0;
	    if(ix<0x00100000)
		{ax = frexp(ax,&n); GET_HIGH_WORD(ix,ax); }
	    n  += ((ix)>>20)-0x3ff;
	    j  = ix&0x000fffff;
	    ix = j|0x3ff00000;
	    if(j<=0x3988E) k=0;
	    else if(j<0xBB67A) k=1;
	    else {k=0;n+=1;ix -= 0x00100000;}
	    SET_HIGH_WORD(ax,ix);
	    u = ax-p_bp[k];
	    v = 1.0/(ax+p_bp[k]);
	    ss = u*v;
	    s_h = ss;
	    SET_LOW_WORD(s_h,0);
	    t_h = 0.0;
	    SET_HIGH_WORD(t_h,((ix>>1)|0x20000000)+0x00080000+(k<<18));
	    t_l = ax - (t_h-p_bp[k]);
	    s_l = v*((u-s_h*t_h)-s_h*t_l);
	    s2 = ss*ss;
	    r = s2*s2*(p_L1+s2*(p_L2+s2*(p_L3+s2*(p_L4+s2*(p_L5+s2*p_L6)))));
	    r += s_l*(s_h+ss);
	    s2  = s_h*s_h;
	    t_h = 3+s2+r;
	    SET_LOW_WORD(t_h,0);
	    t_l = r-((t_h-3)-s2);
	    u = s_h*t_h;
	    v = s_l*t_h+t_l*ss;
	    p_h = u+v;
	    SET_LOW_WORD(p_h,0);
	    p_l = v-(p_h-u);
	    z_h = p_cp_h*p_h;
	    z_l = p_cp_l*p_h+p_l*p_cp+p_dp_l[k];
	    t = n;
	    t1 = (((z_h+z_l)+p_dp_h[k])+t);
	    SET_LOW_WORD(t1,0);
	    t2 = z_l-(((t1-t)-p_dp_h[k])-z_h);
	}
	y1  = y;
	SET_LOW_WORD(y1,0);
	p_l = (y-y1)*t1+y*t2;
	p_h = y1*t1;
	z = p_l+p_h;
	EXTRACT_WORDS(j,i,z);
	if (j>=0x40900000) {
	    if(((j-0x40900000)|i)!=0)
		return _overflow(s<0);
	    else {
		if(p_l+p_ovt>z-p_h) return _overflow(s<0);
	    }
	} else if((j&0x7fffffff)>=0x4090cc00 ) {
	    if(((j-0xc090cc00)|i)!=0)
		return _underflow(s<0);
	    else {
		if(p_l<=z-p_h) return _underflow(s<0);
	    }
	}
	i = j&0x7fffffff;
	k = (i>>20)-0x3ff;
	n = 0;
	if(i>0x3fe00000) {
	    n = j+(0x00100000>>(k+1));
	    k = ((n&0x7fffffff)>>20)-0x3ff;
	    t = 0.0;
	    SET_HIGH_WORD(t,n&~(0x000fffff>>k));
	    n = ((n&0x000fffff)|0x00100000)>>(20-k);
	    if(j<0) n = -n;
	    p_h -= t;
	}
	t = p_l+p_h;
	SET_LOW_WORD(t,0);
	u = t*p_lg2_h;
	v = (p_l-(t-p_h))*p_lg2+t*p_lg2_l;
	z = u+v;
	w = v-(z-u);
	t  = z*z;
	t1  = z - t*(p_P1+t*(p_P2+t*(p_P3+t*(p_P4+t*p_P5))));
	r  = (z*t1)/(t1-2.0)-(w+z*w);
	z  = 1.0-(r-z);
	return s*ldexp(z,n);
}

/* pow is exact here when it can be */
double exp2(double x)
{
	return pow(2.0, x);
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
	return ldexp(w,k);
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
