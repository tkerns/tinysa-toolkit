"""Independent check of the 0.8.7 FM traces (Result 8 in docs/hardware-experiments.md).

Plain Python, no packages: python docs/bench-results/0.8.7/verify.py
Not firmware code. analyze.py is the separate analysis that came with the report.
"""
import math,os,statistics as st
H=os.path.dirname(os.path.abspath(__file__)); A=H+'/traces/'; B=H+'/../0.8.5-0.8.6/'
def rd(f):
    p=A+f if os.path.exists(A+f) else B+f
    return [tuple(map(float,l.split(',')[:2])) for l in open(p) if l.strip()]
def itp(r,x):
    for (a,p),(b,q) in zip(r,r[1:]):
        if a<=x<=b: return p+(q-p)*(x-a)/(b-a)
def solve(M):
    n=len(M)
    for i in range(n):
        p=max(range(i,n),key=lambda k:abs(M[k][i])); M[i],M[p]=M[p],M[i]
        M[i]=[v/M[i][i] for v in M[i]]
        for j in range(n):
            if j!=i: M[j]=[a-M[j][i]*b for a,b in zip(M[j],M[i])]
    return [r[-1] for r in M]
def polyfit(x,y,d):
    return solve([[sum(a**(i+j) for a in x) for j in range(d+1)]+[sum(b*a**i for a,b in zip(x,y))] for i in range(d+1)])
class Curve:
    def __init__(s,f,fc=146.520,side=1,deg=3):
        r=rd(f); s.top=itp(r,fc); u=[((a-fc)*1000*side-30,b) for a,b in r if 18<=(a-fc)*1000*side<=42]
        s.c=polyfit([a for a,_ in u],[b for _,b in u],deg)
        s.rms=(st.mean((b-s.at(a+30))**2 for a,b in u))**.5
        s.t=[(18+.02*i,s.at(18+.02*i)) for i in range(1201)]
        assert all(p[1]>q[1] for p,q in zip(s.t,s.t[1:]))
    def at(s,o): return sum(c*(o-30)**i for i,c in enumerate(s.c))
    def slope(s,o): return (s.at(o+.01)-s.at(o-.01))/.02
    def inv(s,y):
        lo,hi=0,1200
        if y>s.t[0][1] or y<s.t[-1][1]: raise ValueError('outside curve')
        while hi-lo>1:
            m=(lo+hi)//2
            if s.t[m][1]>y: lo=m
            else: hi=m
        (a,p),(b,q)=s.t[lo],s.t[hi]; return a+(b-a)*(p-y)/(p-q)
    def dev(s,v,shift=0):
        z={y:30-s.inv(y-shift) for y in set(v)}; return [z[y] for y in v]
SG5=[-3/35,12/35,17/35,12/35,-3/35]; SG7=[v/21 for v in(-2,3,6,7,6,3,-2)]; B3=[1/3]*3; B5=[.2]*5
def cv(x,w): h=len(w)//2; return [sum(a*x[i+j-h] for j,a in enumerate(w)) for i in range(h,len(x)-h)]
half=lambda x:(max(x)-min(x))/2
rms=lambda x:(2*st.pvariance(x))**.5
def fit(x,f,t0=0):
    c=[math.cos(2*math.pi*f*(i+t0)) for i in range(len(x))]; s=[math.sin(2*math.pi*f*(i+t0)) for i in range(len(x))]; n=len(x)
    d,a,b=solve([[n,sum(c),sum(s),sum(x)],[sum(c),sum(p*p for p in c),sum(p*q for p,q in zip(c,s)),sum(p*q for p,q in zip(x,c))],[sum(s),sum(p*q for p,q in zip(c,s)),sum(p*p for p in s),sum(p*q for p,q in zip(x,s))]])
    r=[y-d-a*p-b*q for y,p,q in zip(x,c,s)]; return math.hypot(a,b),st.mean(q*q for q in r)**.5,d,math.atan2(-b,a),r
def tone(x,nom):
    best=min(((fit(x,nom/r)[1],nom/r) for r in range(33000,37001,50)))
    lo,hi=best[1]*.998,best[1]*1.002
    for _ in range(40):
        a,b=lo+(hi-lo)*.382,lo+(hi-lo)*.618
        if fit(x,a)[1]<fit(x,b)[1]: hi=b
        else: lo=a
    f=(lo+hi)/2; return (f,)+fit(x,f)
CASES=[('02_FM25.csv',2.5,1000,0),('03_FM25_REP.csv',2.5,1000,0),('04_FM50.csv',5,1000,0),('06_FM25_3K.csv',2.5,3000,0),('07_FM25_M50.csv',2.5,1000,None)]

K=Curve('01_CW_CAL_NEW_2.csv')
print('curve: carrier %.3f dBm, fit error %.3f dB, slope at 30 kHz %.3f dB/kHz'%(K.top,K.rms,K.slope(30)))
print('\nAll 450 readings, level as in the report; then without the first and last reading (kHz)')
print('trace   raw   SG5   SG7  avg3  avg5   rms   fit misfit   mean | last reading off by')
for f,s,nom,sh in CASES:
    v=[b for _,b in rd(f)]; sh=-49.6-K.top if sh is None else sh; d=K.dev(v,sh); e=d[1:-1]
    for x in(d,e):
        T=tone(x,nom); end=''
        if x is e: end=' | %+.2f'%(d[-1]-T[3]-T[1]*math.cos(2*math.pi*T[0]*448+T[4]))
        print(f[:3],*('%5.2f'%half(cv(x,w)) for w in([1],SG5,SG7,B3,B5)),'%5.2f %5.2f %5.2f  %+5.2f'%(rms(x),T[1],T[2],st.mean(x))+end)
print('\n07 with the level change taken from the slope instead of the carrier')
v7=[b for _,b in rd('07_FM25_M50.csv')][1:-1]; v2=[b for _,b in rd('02_FM25.csv')][1:-1]
for sh in(-49.6-K.top,st.mean(v7)-st.mean(v2)):
    d=K.dev(v7,sh); print('change %.2f dB: mean %+.2f raw %.2f rms %.2f'%(sh,st.mean(d),half(d),rms(d)))
print('\nBoth sides, 0.8.5 traces without modulation: frequency and level error apart')
P=Curve('14652_CW_30DBM_BASELINE.csv'); M=Curve('14652_CW_30DBM_BASELINE.csv',side=-1)
yp,ym=(st.mean(b for _,b in rd(f)[1:-1]) for f in('15655_NOISE_M30.csv','SLOPE_MINUS30.csv')); lo,hi=-5,5
for _ in range(50):
    x=(lo+hi)/2
    if (yp-P.at(30-x))-(ym-M.at(30+x))>0: lo=x
    else: hi=x
print('frequency %+.2f kHz, level %+.2f dB; from one side alone it would be %+.2f kHz'%(x,yp-P.at(30-x),30-P.inv(yp)))
