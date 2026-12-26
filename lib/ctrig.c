/*
 * Trigonometric functions and their inverses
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
	ks_S1 = -1.66666666666666324348e-01,
	ks_S2 = 8.33333333332248946124e-03,
	ks_S3 = -1.98412698298579493134e-04,
	ks_S4 = 2.75573137070700676789e-06,
	ks_S5 = -2.50507602534068634195e-08,
	ks_S6 = 1.58969099521155010221e-10;
double _ksin(double x, double y, int iy)
{
	double z,r,v,w;
	z	=  x*x;
	w	=  z*z;
	r	=  ks_S2+z*(ks_S3+z*ks_S4) + z*w*(ks_S5+z*ks_S6);
	v	=  z*x;
	if(iy==0) return x+v*(ks_S1+z*r);
	else      return x-((z*(0.5*y-v*r)-y)-v*ks_S1);
}

static const double
	kc_C1 = 4.16666666666666019037e-02,
	kc_C2 = -1.38888888888741095749e-03,
	kc_C3 = 2.48015872894767294178e-05,
	kc_C4 = -2.75573143513906633035e-07,
	kc_C5 = 2.08757232129817482790e-09,
	kc_C6 = -1.13596475577881948265e-11;
double _kcos(double x, double y)
{
	double hz,z,r,w;
	z  = x*x;
	w  = z*z;
	r  = z*(kc_C1+z*(kc_C2+z*kc_C3)) + w*w*(kc_C4+z*(kc_C5+z*kc_C6));
	hz = 0.5*z;
	w  = 1.0-hz;
	return w + (((1.0-w)-hz) + (z*r-x*y));
}

static const double
	T[] = { 3.33333333333334091986e-01, 1.33333333333201242699e-01, 5.39682539762260521377e-02, 2.18694882948595424599e-02, 8.86323982359930005737e-03, 3.59207910759131235356e-03, 1.45620945432529025516e-03, 5.88041240820264096874e-04, 2.46463134818469906812e-04, 7.81794442939557092300e-05, 7.14072491382608190305e-05, -1.85586374855275456654e-05, 2.59073051863633712884e-05, };
#define pio4 7.85398163397448278999e-01
#define pio4lo 3.06161699786838301793e-17
static double ktan(double x, double y, int iy)
{
	double z, r, v, w, s;
	int ix, hx;
	GET_HIGH_WORD(hx,x);
	ix = hx & 0x7fffffff;
	if (ix >= 0x3FE59428) {
		if (hx < 0) {
			x = -x;
			y = -y;
		}
		z = pio4 - x;
		w = pio4lo - y;
		x = z + w;
		y = 0.0;
	}
	z = x * x;
	w = z * z;
	r = T[1] + w * (T[3] + w * (T[5] + w * (T[7] + w * (T[9] +
		w * T[11]))));
	v = z * (T[2] + w * (T[4] + w * (T[6] + w * (T[8] + w * (T[10] +
		w * T[12])))));
	s = z * x;
	r = y + z * (s * (r + v) + y);
	r += T[0] * s;
	w = x + r;
	if (ix >= 0x3FE59428) {
		v = (double) iy;
		return (double) (1 - ((hx >> 30) & 2)) *
			(v - 2.0 * (x - (w * w / (w + v) - r)));
	}
	if (iy == 1)
		return w;
	else {
		double a, t;
		z = w;
		SET_LOW_WORD(z,0);
		v = r - (z - x);
		t = a = -1.0 / w;
		SET_LOW_WORD(t,0);
		s = 1.0 + t * z;
		return t + a * (s + t * v);
	}
}

static const int ipio2[] = {
0xA2F983, 0x6E4E44, 0x1529FC, 0x2757D1, 0xF534DD, 0xC0DB62,
0x95993C, 0x439041, 0xFE5163, 0xABDEBB, 0xC561B7, 0x246E3A,
0x424DD2, 0xE00649, 0x2EEA09, 0xD1921C, 0xFE1DEB, 0x1CB129,
0xA73EE8, 0x8235F5, 0x2EBB44, 0x84E99C, 0x7026B4, 0x5F7E41,
0x3991D6, 0x398353, 0x39F49C, 0x845F8B, 0xBDF928, 0x3B1FF8,
0x97FFDE, 0x05980F, 0xEF2F11, 0x8B5A0A, 0x6D1F6D, 0x367ECF,
0x27CB09, 0xB74F46, 0x3F669E, 0x5FEA2D, 0x7527BA, 0xC7EBE5,
0xF17B3D, 0x0739F7, 0x8A5292, 0xEA6BFB, 0x5FB11F, 0x8D5D08,
0x560330, 0x46FC7B, 0x6BABF0, 0xCFBC20, 0x9AF436, 0x1DA9E3,
0x91615E, 0xE61B08, 0x659985, 0x5F14A0, 0x68408D, 0xFFD880,
0x4D7327, 0x310606, 0x1556CA, 0x73A8C9, 0x60E27B, 0xC08C6B,
};
static const double
	PIo2[] = { 1.57079625129699707031e+00, 7.54978941586159635335e-08, 5.39030252995776476554e-15, 3.28200341580791294123e-22, 1.27065575308067607349e-29, 1.22933308981111328932e-36, 2.73370053816464559624e-44, 2.16741683877804819444e-51, },
	two24 = 1.67772160000000000000e+07,
	twon24 = 5.96046447753906250000e-08;
static int reduce_large(double *x, double *y, int e0, int nx)
{
	int jz,jx,jv,jp,jk,carry,n,iq[20],i,j,k,m,q0,ih;
	double z,fw,f[20],fq[20],q[20];
	jk = 4;
	jp = jk;
	jx =  nx-1;
	jv = (e0-3)/24; if(jv<0) jv=0;
	q0 =  e0-24*(jv+1);
	j = jv-jx; m = jx+jk;
	for(i=0;i<=m;i++,j++) f[i] = (j<0)? 0.0 : (double) ipio2[j];
	for (i=0;i<=jk;i++) {
	    for(j=0,fw=0.0;j<=jx;j++) fw += x[j]*f[jx+i-j]; q[i] = fw;
	}
	jz = jk;
recompute:
	for(i=0,j=jz,z=q[jz];j>0;i++,j--) {
	    fw    =  (double)((int)(twon24* z));
	    iq[i] =  (int)(z-two24*fw);
	    z     =  q[j-1]+fw;
	}
	z  = scalbn(z,q0);
	z -= 8.0*floor(z*0.125);
	n  = (int) z;
	z -= (double)n;
	ih = 0;
	if(q0>0) {
	    i  = (iq[jz-1]>>(24-q0)); n += i;
	    iq[jz-1] -= i<<(24-q0);
	    ih = iq[jz-1]>>(23-q0);
	}
	else if(q0==0) ih = iq[jz-1]>>23;
	else if(z>=0.5) ih=2;
	if(ih>0) {
	    n += 1; carry = 0;
	    for(i=0;i<jz ;i++) {
		j = iq[i];
		if(carry==0) {
		    if(j!=0) {
			carry = 1; iq[i] = 0x1000000- j;
		    }
		} else  iq[i] = 0xffffff - j;
	    }
	    if(q0>0) {
	        switch(q0) {
	        case 1:
	    	   iq[jz-1] &= 0x7fffff; break;
	    	case 2:
	    	   iq[jz-1] &= 0x3fffff; break;
	        }
	    }
	    if(ih==2) {
		z = 1.0 - z;
		if(carry!=0) z -= scalbn(1.0,q0);
	    }
	}
	if(z==0.0) {
	    j = 0;
	    for (i=jz-1;i>=jk;i--) j |= iq[i];
	    if(j==0) {
		for(k=1;iq[jk-k]==0;k++);
		for(i=jz+1;i<=jz+k;i++) {
		    f[jx+i] = (double) ipio2[jv+i];
		    for(j=0,fw=0.0;j<=jx;j++) fw += x[j]*f[jx+i-j];
		    q[i] = fw;
		}
		jz += k;
		goto recompute;
	    }
	}
	if(z==0.0) {
	    jz -= 1; q0 -= 24;
	    while(iq[jz]==0) { jz--; q0-=24;}
	} else {
	    z = scalbn(z,-q0);
	    if(z>=two24) {
		fw = (double)((int)(twon24*z));
		iq[jz] = (int)(z-two24*fw);
		jz += 1; q0 += 24;
		iq[jz] = (int) fw;
	    } else iq[jz] = (int) z ;
	}
	fw = scalbn(1.0,q0);
	for(i=jz;i>=0;i--) {
	    q[i] = fw*(double)iq[i]; fw*=twon24;
	}
	for(i=jz;i>=0;i--) {
	    for(fw=0.0,k=0;k<=jp&&k<=jz-i;k++) fw += PIo2[k]*q[i+k];
	    fq[jz-i] = fw;
	}
	fw = 0.0;
	for (i=jz;i>=0;i--) fw += fq[i];
	y[0] = (ih==0)? fw: -fw;
	fw = fq[0]-fw;
	for (i=1;i<=jz;i++) fw += fq[i];
	y[1] = (ih==0)? fw: -fw;
	return n&7;
}

static const double
	r_two24 = 1.67772160000000000000e+07,
	r_invpio2 = 6.36619772367581382433e-01,
	r_pio2_1 = 1.57079632673412561417e+00,
	r_pio2_1t = 6.07710050650619224932e-11,
	r_pio2_2 = 6.07710050630396597660e-11,
	r_pio2_2t = 2.02226624879595063154e-21,
	r_pio2_3 = 2.02226624871116645580e-21,
	r_pio2_3t = 8.47842766036889956997e-32;
static int reduce(double x, double *y)
{
	double z,w,t,r,fn;
	double tx[3],ty[2];
	int e0,i,j,nx,n,ix,hx;
	unsigned int low;
	GET_HIGH_WORD(hx,x);
	ix = hx&0x7fffffff;
	if (ix <= 0x400f6a7a) {
	    if ((ix & 0xfffff) == 0x921fb)
		goto medium;
	    if (ix <= 0x4002d97c) {
		if (hx > 0) {
		    z = x - r_pio2_1;
		    y[0] = z - r_pio2_1t;
		    y[1] = (z-y[0])-r_pio2_1t;
		    return 1;
		} else {
		    z = x + r_pio2_1;
		    y[0] = z + r_pio2_1t;
		    y[1] = (z-y[0])+r_pio2_1t;
		    return -1;
		}
	    } else {
		if (hx > 0) {
		    z = x - 2*r_pio2_1;
		    y[0] = z - 2*r_pio2_1t;
		    y[1] = (z-y[0])-2*r_pio2_1t;
		    return 2;
		} else {
		    z = x + 2*r_pio2_1;
		    y[0] = z + 2*r_pio2_1t;
		    y[1] = (z-y[0])+2*r_pio2_1t;
		    return -2;
		}
	    }
	}
	if (ix <= 0x401c463b) {
	    if (ix <= 0x4015fdbc) {
		if (ix == 0x4012d97c)
		    goto medium;
		if (hx > 0) {
		    z = x - 3*r_pio2_1;
		    y[0] = z - 3*r_pio2_1t;
		    y[1] = (z-y[0])-3*r_pio2_1t;
		    return 3;
		} else {
		    z = x + 3*r_pio2_1;
		    y[0] = z + 3*r_pio2_1t;
		    y[1] = (z-y[0])+3*r_pio2_1t;
		    return -3;
		}
	    } else {
		if (ix == 0x401921fb)
		    goto medium;
		if (hx > 0) {
		    z = x - 4*r_pio2_1;
		    y[0] = z - 4*r_pio2_1t;
		    y[1] = (z-y[0])-4*r_pio2_1t;
		    return 4;
		} else {
		    z = x + 4*r_pio2_1;
		    y[0] = z + 4*r_pio2_1t;
		    y[1] = (z-y[0])+4*r_pio2_1t;
		    return -4;
		}
	    }
	}
	if(ix<0x413921fb) {
medium:
	    fn = rint(x*r_invpio2);
	    n  = (int)fn;
	    r  = x-fn*r_pio2_1;
	    w  = fn*r_pio2_1t;
	    {
	        unsigned int high;
	        j  = ix>>20;
	        y[0] = r-w;
		GET_HIGH_WORD(high,y[0]);
	        i = j-((high>>20)&0x7ff);
	        if(i>16) {
		    t  = r;
		    w  = fn*r_pio2_2;
		    r  = t-w;
		    w  = fn*r_pio2_2t-((t-r)-w);
		    y[0] = r-w;
		    GET_HIGH_WORD(high,y[0]);
		    i = j-((high>>20)&0x7ff);
		    if(i>49)  {
		    	t  = r;
		    	w  = fn*r_pio2_3;
		    	r  = t-w;
		    	w  = fn*r_pio2_3t-((t-r)-w);
		    	y[0] = r-w;
		    }
		}
	    }
	    y[1] = (r-y[0])-w;
	    return n;
	}
	GET_LOW_WORD(low,x);
	e0 	= (ix>>20)-1046;
	INSERT_WORDS(z, ix - ((int)(e0<<20)), low);
	for(i=0;i<2;i++) {
		tx[i] = (double)((int)(z));
		z     = (z-tx[i])*r_two24;
	}
	tx[2] = z;
	nx = 3;
	while(tx[nx-1]==0.0) nx--;
	n  =  reduce_large(tx,ty,e0,nx);
	if(hx<0) {y[0] = -ty[0]; y[1] = -ty[1]; return -n;}
	y[0] = ty[0]; y[1] = ty[1]; return n;
}


double sin(double x)
{
	double y[2],z=0.0;
	int n, ix;
	GET_HIGH_WORD(ix,x);
	ix &= 0x7fffffff;
	if(ix <= 0x3fe921fb) {
	    if(ix<0x3e500000)
	       {if((int)x==0) return x;}
	    return _ksin(x,z,0);
	}
	else if (ix>=0x7ff00000) return _classify(x)==FP_NAN ? x : _invalid();
	else {
	    n = reduce(x,y);
	    switch(n&3) {
		case 0: return  _ksin(y[0],y[1],1);
		case 1: return  _kcos(y[0],y[1]);
		case 2: return -_ksin(y[0],y[1],1);
		default:
			return -_kcos(y[0],y[1]);
	    }
	}
}


double cos(double x)
{
	double y[2],z=0.0;
	int n, ix;
	GET_HIGH_WORD(ix,x);
	ix &= 0x7fffffff;
	if(ix <= 0x3fe921fb) {
	    if(ix<0x3e46a09e)
		if(((int)x)==0) return 1.0;
	    return _kcos(x,z);
	}
	else if (ix>=0x7ff00000) return _classify(x)==FP_NAN ? x : _invalid();
	else {
	    n = reduce(x,y);
	    switch(n&3) {
		case 0: return  _kcos(y[0],y[1]);
		case 1: return -_ksin(y[0],y[1],1);
		case 2: return -_kcos(y[0],y[1]);
		default:
		        return  _ksin(y[0],y[1],1);
	    }
	}
}


double tan(double x)
{
	double y[2],z=0.0;
	int n, ix;
	GET_HIGH_WORD(ix,x);
	ix &= 0x7fffffff;
	if(ix <= 0x3fe921fb) {
	    if(ix<0x3e400000)
		if((int)x==0) return x;
	    return ktan(x,z,1);
	}
	else if (ix>=0x7ff00000) return _classify(x)==FP_NAN ? x : _invalid();
	else {
	    n = reduce(x,y);
	    return ktan(y[0],y[1],1-((n&1)<<1));
	}
}

static const double
	atanhi[] = { 4.63647609000806093515e-01, 7.85398163397448278999e-01, 9.82793723247329054082e-01, 1.57079632679489655800e+00, },
	atanlo[] = { 2.26987774529616870924e-17, 3.06161699786838301793e-17, 1.39033110312309984516e-17, 6.12323399573676603587e-17, },
	aT[] = { 3.33333333333329318027e-01, -1.99999999998764832476e-01, 1.42857142725034663711e-01, -1.11111104054623557880e-01, 9.09088713343650656196e-02, -7.69187620504482999495e-02, 6.66107313738753120669e-02, -5.83357013379057348645e-02, 4.97687799461593236017e-02, -3.65315727442169155270e-02, 1.62858201153657823623e-02, };
double atan(double x)
{
	double w,s1,s2,z;
	int ix,hx,id;
	GET_HIGH_WORD(hx,x);
	ix = hx&0x7fffffff;
	if(ix>=0x44100000) {
	    if(_classify(x)==FP_NAN) return x;
	    if(hx>0) return  atanhi[3]+atanlo[3];
	    else     return -atanhi[3]-atanlo[3];
	} if (ix < 0x3fdc0000) {
	    if (ix < 0x3e400000) {
		return x;
	    }
	    id = -1;
	} else {
	x = fabs(x);
	if (ix < 0x3ff30000) {
	    if (ix < 0x3fe60000) {
		id = 0; x = (2.0*x-1.0)/(2.0+x);
	    } else {
		id = 1; x  = (x-1.0)/(x+1.0);
	    }
	} else {
	    if (ix < 0x40038000) {
		id = 2; x  = (x-1.5)/(1.0+1.5*x);
	    } else {
		id = 3; x  = -1.0/x;
	    }
	}}
	z = x*x;
	w = z*z;
	s1 = z*(aT[0]+w*(aT[2]+w*(aT[4]+w*(aT[6]+w*(aT[8]+w*aT[10])))));
	s2 = w*(aT[1]+w*(aT[3]+w*(aT[5]+w*(aT[7]+w*aT[9]))));
	if (id<0) return x - x*(s1+s2);
	else {
	    z = atanhi[id] - ((x*(s1+s2) - atanlo[id]) - x);
	    return (hx<0)? -z:z;
	}
}

static const double
	pi_o_4 = 7.8539816339744827900E-01,
	pi_o_2 = 1.5707963267948965580E+00,
	pi = 3.1415926535897931160E+00,
	pi_lo = 1.2246467991473531772E-16;
double atan2(double y, double x)
{
	double z;
	int k,m,hx,hy,ix,iy;
	unsigned int lx,ly;
	EXTRACT_WORDS(hx,lx,x);
	ix = hx&0x7fffffff;
	EXTRACT_WORDS(hy,ly,y);
	iy = hy&0x7fffffff;
	if(((ix|((lx|-lx)>>31))>0x7ff00000)||
	   ((iy|((ly|-ly)>>31))>0x7ff00000))
	    return NAN;
	if(hx==0x3ff00000&&lx==0) return atan(y);
	m = ((hy>>31)&1)|((hx>>30)&2);
	if((iy|ly)==0) {
	    switch(m) {
		case 0:
		case 1: return y;
		case 2: return  pi;
		case 3: return -pi;
	    }
	}
	if((ix|lx)==0) return (hy<0)?  -pi_o_2: pi_o_2;
	if(ix==0x7ff00000) {
	    if(iy==0x7ff00000) {
		switch(m) {
		    case 0: return  pi_o_4;
		    case 1: return -pi_o_4;
		    case 2: return  3.0*pi_o_4;
		    case 3: return -3.0*pi_o_4;
		}
	    } else {
		switch(m) {
		    case 0: return  0.0  ;
		    case 1: return -0.0  ;
		    case 2: return  pi  ;
		    case 3: return -pi  ;
		}
	    }
	}
	if(iy==0x7ff00000) return (hy<0)? -pi_o_2: pi_o_2;
	k = (iy-ix)>>20;
	if(k > 60) {
	    z=pi_o_2+0.5*pi_lo;
	    m&=1;
	}
	else if(hx<0&&k<-60) z=0.0;
	else z=atan(fabs(y/x));
	switch (m) {
	    case 0: return       z  ;
	    case 1: return      -z  ;
	    case 2: return  pi-(z-pi_lo);
	    default:
	    	    return  (z-pi_lo)-pi;
	}
}

static const double
	a_pio2_hi = 1.57079632679489655800e+00,
	a_pio2_lo = 6.12323399573676603587e-17,
	a_pio4_hi = 7.85398163397448278999e-01,
	a_pS0 = 1.66666666666666657415e-01,
	a_pS1 = -3.25565818622400915405e-01,
	a_pS2 = 2.01212532134862925881e-01,
	a_pS3 = -4.00555345006794114027e-02,
	a_pS4 = 7.91534994289814532176e-04,
	a_pS5 = 3.47933107596021167570e-05,
	a_qS1 = -2.40339491173441421878e+00,
	a_qS2 = 2.02094576023350569471e+00,
	a_qS3 = -6.88283971605453293030e-01,
	a_qS4 = 7.70381505559019352791e-02;
double asin(double x)
{
	double t=0.0,w,p,q,c,r,s;
	int hx,ix;
	GET_HIGH_WORD(hx,x);
	ix = hx&0x7fffffff;
	if(ix>= 0x3ff00000) {
	    unsigned int lx;
	    GET_LOW_WORD(lx,x);
	    if(((ix-0x3ff00000)|lx)==0)
		return x*a_pio2_hi+x*a_pio2_lo;
	    return _classify(x)==FP_NAN ? x : _invalid();
	} else if (ix<0x3fe00000) {
	    if(ix<0x3e500000) {
		return x;
	    }
	    t = x*x;
	    p = t*(a_pS0+t*(a_pS1+t*(a_pS2+t*(a_pS3+t*(a_pS4+t*a_pS5)))));
	    q = 1.0+t*(a_qS1+t*(a_qS2+t*(a_qS3+t*a_qS4)));
	    w = p/q;
	    return x+x*w;
	}
	w = 1.0-fabs(x);
	t = w*0.5;
	p = t*(a_pS0+t*(a_pS1+t*(a_pS2+t*(a_pS3+t*(a_pS4+t*a_pS5)))));
	q = 1.0+t*(a_qS1+t*(a_qS2+t*(a_qS3+t*a_qS4)));
	s = sqrt(t);
	if(ix>=0x3FEF3333) {
	    w = p/q;
	    t = a_pio2_hi-(2.0*(s+s*w)-a_pio2_lo);
	} else {
	    w  = s;
	    SET_LOW_WORD(w,0);
	    c  = (t-w*w)/(s+w);
	    r  = p/q;
	    p  = 2.0*s*r-(a_pio2_lo-2.0*c);
	    q  = a_pio4_hi-2.0*w;
	    t  = a_pio4_hi-(p-q);
	}
	if(hx>0) return t; else return -t;
}

static const double a_pi = 3.14159265358979311600e+00;

double acos(double x)
{
	double z,p,q,r,w,s,c,df;
	int hx,ix;
	GET_HIGH_WORD(hx,x);
	ix = hx&0x7fffffff;
	if(ix>=0x3ff00000) {
	    unsigned int lx;
	    GET_LOW_WORD(lx,x);
	    if(((ix-0x3ff00000)|lx)==0) {
		if(hx>0) return 0.0;
		else return a_pi+2.0*a_pio2_lo;
	    }
	    return _classify(x)==FP_NAN ? x : _invalid();
	}
	if(ix<0x3fe00000) {
	    if(ix<=0x3c600000) return a_pio2_hi+a_pio2_lo;
	    z = x*x;
	    p = z*(a_pS0+z*(a_pS1+z*(a_pS2+z*(a_pS3+z*(a_pS4+z*a_pS5)))));
	    q = 1.0+z*(a_qS1+z*(a_qS2+z*(a_qS3+z*a_qS4)));
	    r = p/q;
	    return a_pio2_hi - (x - (a_pio2_lo-x*r));
	} else  if (hx<0) {
	    z = (1.0+x)*0.5;
	    p = z*(a_pS0+z*(a_pS1+z*(a_pS2+z*(a_pS3+z*(a_pS4+z*a_pS5)))));
	    q = 1.0+z*(a_qS1+z*(a_qS2+z*(a_qS3+z*a_qS4)));
	    s = sqrt(z);
	    r = p/q;
	    w = r*s-a_pio2_lo;
	    return a_pi - 2.0*(s+w);
	} else {
	    z = (1.0-x)*0.5;
	    s = sqrt(z);
	    df = s;
	    SET_LOW_WORD(df,0);
	    c  = (z-df*df)/(s+df);
	    p = z*(a_pS0+z*(a_pS1+z*(a_pS2+z*(a_pS3+z*(a_pS4+z*a_pS5)))));
	    q = 1.0+z*(a_qS1+z*(a_qS2+z*(a_qS3+z*a_qS4)));
	    r = p/q;
	    w = r*s+c;
	    return 2.0*(df+w);
	}
}

/* The same for float */
float sinf(float x) { return _narrow(sin(_widen(x))); }
float cosf(float x) { return _narrow(cos(_widen(x))); }
float tanf(float x) { return _narrow(tan(_widen(x))); }
float asinf(float x) { return _narrow(asin(_widen(x))); }
float acosf(float x) { return _narrow(acos(_widen(x))); }
float atanf(float x) { return _narrow(atan(_widen(x))); }
float atan2f(float x, float y) { return _narrow(atan2(_widen(x), _widen(y))); }
