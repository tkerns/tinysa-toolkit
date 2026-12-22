#!/usr/bin/env python3
# PC-only exploratory analysis; not production firmware.
import numpy as np
from scipy.signal import savgol_filter
from scipy.optimize import minimize_scalar
from pathlib import Path

import argparse
parser = argparse.ArgumentParser(description='Analyze tinySA slope FM captures; requires NumPy and SciPy.')
parser.add_argument('--traces', type=Path, default=Path(__file__).resolve().parent/'traces')
parser.add_argument('--prior', type=Path, help='Optional folder containing 0.8.5 CSVs for historical comparisons')
args = parser.parse_args()
root = args.traces
prior = args.prior

def read(name):
    path = root/name
    if not path.exists() and prior is not None: path = prior/name
    return np.loadtxt(path,delimiter=',').T

def curve(name):
    x,y=read(name)
    x=(x-146.520)*1000
    region=(x>=18)&(x<=42)
    # Smooth wide calibration quantization steps with a local degree 3 fit.
    poly=np.polynomial.Polynomial.fit(x[region],y[region],3)
    return x,y,poly

x,y,poly=curve('01_CW_CAL_NEW_2.csv')
print('cal coefficients',poly.convert().coef,'cal at carrier nominal',np.interp(0,x,y),'max',max(y),'flat top range',x[y==max(y)].min(),x[y==max(y)].max())
print('curve residual',np.sqrt(np.mean((y[(x>=18)&(x<=42)]-poly(x[(x>=18)&(x<=42)]))**2)), 'at 25,30,35',poly([25,30,35]),'slope at 30',poly.deriv()(30))
alternates=['01_CW_CAL_NEW.csv'] + (['146520_CW_REPEAT.csv','14652_CW_30DBM_BASELINE.csv'] if prior else [])
for n in alternates:
    xx,yy,p=curve(n); print('alternate cal',n,'c0',np.interp(0,xx,yy),'p25 30 35',p([25,30,35]),'slope',p.deriv()(30),'normalized curve difference', (p([25,30,35])-np.interp(0,xx,yy))-(poly([25,30,35])-np.interp(0,x,y)))

def tone_fit(d,nominal,trim=0):
    t=np.arange(len(d),dtype=float)
    # fit cycles per sample; CSV does not include timestamps. Use FFT for coarse search.
    w=np.fft.rfftfreq(len(d)*16)
    spec=np.abs(np.fft.rfft(d-d.mean(),len(d)*16)); band=(w>nominal/40000)&(w<nominal/30000)
    f0=w[band][spec[band].argmax()]
    def solve(f):
        A=np.column_stack((np.ones(len(t)),np.cos(2*np.pi*f*t),np.sin(2*np.pi*f*t)))
        coef=np.linalg.lstsq(A,d,rcond=None)[0]; residual=d-A@coef
        return np.mean(residual**2), coef
    f=minimize_scalar(lambda f:solve(f)[0],bounds=(f0-1/len(d)/12,f0+1/len(d)/12),method='bounded',options={'xatol':1e-13}).x
    mse,c=solve(f)
    return np.hypot(c[1],c[2]),np.sqrt(mse),nominal/f,c[0]

def convert(y,p,shift=0):
    grid=np.linspace(18,42,24001)
    values=p(grid)
    assert np.all(np.diff(values)<0)
    if y.max()-shift>values[0] or y.min()-shift<values[-1]:raise ValueError('outside curve')
    return 30-np.interp(y-shift,values[::-1],grid[::-1])

cases=[('02_FM25.csv',2.5,1000,0),('03_FM25_REP.csv',2.5,1000,0),('04_FM50.csv',5.,1000,0),('06_FM25_3K.csv',2.5,3000,0)]
if (root/'07_FM25_M50.csv').exists():cases.append(('07_FM25_M50.csv',2.5,1000,-49.6-np.interp(0,x,y)))
k=np.arange(20,41)
v=np.array([y[abs(x-i)<=0.5].mean() for i in k])
assert np.all(np.diff(v)<0)
print('21-point LUT at 20..40 kHz:',list(zip(k.tolist(),v.tolist())))
for n,expected,f,shift in cases:
    xx,yy=read(n)
    print('raw CSV',n,'N',len(yy),'MHz',xx[0],'min/max/mean/std',yy.min(),yy.max(),yy.mean(),yy.std(),'pkpk',np.ptp(yy))
    corrected=yy-shift
    if corrected.max()>v[0] or corrected.min()<v[-1]: raise ValueError('out of LUT range')
    lut=30-np.interp(corrected,v[::-1],k[::-1])
    print('LUT halfpp',np.ptp(lut)/2,'LUT min/max',lut.min(),lut.max(),'LUT 1/99 percentile halfpp',np.ptp(np.percentile(lut,[1,99]))/2,'LUT SG5 halfpp',np.ptp(savgol_filter(lut,5,2)[2:-2])/2)
    z=convert(yy,poly,shift)
    amp,resid,fs,dc=tone_fit(z,f)
    print(n,'shift',shift,'range',z.min(),z.max(),'offset mean',z.mean(),'rate',fs,'tone-fit',amp,'residual',resid,'bias',dc,'rms dev',np.std(z)*2**.5)
    for label,vals in [('raw',z),('SG5',savgol_filter(z,5,2)[2:-2]),('SG7',savgol_filter(z,7,2)[3:-3]),('avg5',np.convolve(z,np.ones(5)/5,mode='valid'))]:
        print(f'  {label}: halfpp {np.ptp(vals)/2:.4f}; abs dc-zero peak {np.max(np.abs(vals)):.4f}; centered extrema {np.max(np.abs(vals-vals.mean())):.4f}; rms {np.std(vals)*2**.5:.4f}')
    if shift==0:
        for delta in [-1,1]:
            zz=convert(yy,poly,delta);print(' shift sensitivity',delta,'peak',np.ptp(zz)/2,'fit',tone_fit(zz,f)[0])
    for n2 in alternates:
        xx2,yy2,p=curve(n2); shift2=np.interp(0,x,y)+shift-np.interp(0,xx2,yy2); zz=convert(yy,p,shift2);print(' alternate curve',n2,'level corrected shift',shift2,'halfpp',np.ptp(zz)/2,'fit',tone_fit(zz,f)[0])
for n in ['05_FM50_CTR.csv']+(['CARRIER_CW.csv','CARRIER_FM5K.csv'] if prior else []):
    xx,yy=read(n); print('on carrier',n,'mean',yy.mean(),'rms fluct',yy.std(),'pp',np.ptp(yy),'levels',np.unique(yy,return_counts=True))
