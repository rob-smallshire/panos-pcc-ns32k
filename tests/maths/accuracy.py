import sys,struct,collections
from mpmath import mp,mpf
import mpmath as m
mp.prec=1200
def d(h): return struct.unpack(">d",bytes.fromhex(h))[0]
def ulp(r):
    f=float(r)
    if f==0: return mpf(2)**-1074
    e=m.frexp(abs(r))[1]; return mpf(2)**max(int(e)-53,-1074)
F=dict(sin=m.sin,cos=m.cos,tan=m.tan,asin=m.asin,acos=m.acos,atan=m.atan,sinh=m.sinh,cosh=m.cosh,tanh=m.tanh,exp=m.exp,log=m.log,log10=m.log10,sqrt=m.sqrt,floor=m.floor,ceil=m.ceil)
F.update(cbrt=lambda x:m.sign(x)*m.cbrt(abs(x)),exp2=lambda x:mpf(2)**x,log2=lambda x:m.log(x,2),log1p=m.log1p,expm1=m.expm1,asinh=m.asinh,acosh=m.acosh,atanh=m.atanh,erf=m.erf,erfc=m.erfc,tgamma=m.gamma,lgamma=lambda x:m.log(abs(m.gamma(x))))
G=dict(pow=lambda x,y:x**y,atan2=m.atan2,hypot=lambda x,y:m.sqrt(x*x+y*y))
worst=collections.defaultdict(lambda:(0,None,0,0)); prev=None;key=None
for l in open(sys.argv[1]):
    p=l.split()
    if len(p)!=4: continue
    n,x,y,r=p[0],mpf(d(p[1])),mpf(d(p[2])),d(p[3])
    t=F[n](x) if n in F else G[n](x,y)
    e=abs(mpf(r)-t)/ulp(t); w=worst[n]; worst[n]=(max(w[0],e),float(x) if e>w[0] else w[1],w[2]+(e>mpf("0.5")+mpf(2)**-40),w[3]+1)
for n,(e,x,c,k) in worst.items(): print(f"{n:7} worst {float(e):12.4g} ulp at {x!r:24}  not correctly rounded {c}/{k}")
