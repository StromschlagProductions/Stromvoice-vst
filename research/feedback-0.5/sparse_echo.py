"""Past-only sparse echo inverse prototype. Offline computation, no real-time CPU claim."""
import numpy as np
from scipy.signal import resample_poly,lfilter,correlate,find_peaks
from scipy.linalg import solve_toeplitz

def inverse(x,sr,amount=1):
 step=max(1,int(round(sr/8000)));rate=sr/step;period=round(sr*.024);window=round(sr*.256)
 history=np.zeros(max(window,round(sr*.4))); y=np.zeros_like(x); logs=[];lag=0;coef=0.;lastlag=0;stable=0
 currentcoef=0.;chosen=0;alpha=np.exp(-1/(sr*.04))
 for start in range(0,len(x),period):
  if start>=window:
   past=x[start-window:start];dec=resample_poly(past,1,step)
   centered=dec-np.mean(dec);c=correlate(centered,centered,mode='full',method='fft')[len(centered)-1:]
   try:
    ar=solve_toeplitz(c[:16]+np.r_[c[0]*1e-5,np.zeros(15)],-c[1:17],check_finite=False)
   except Exception:ar=np.zeros(16)
   white=lfilter(np.r_[1,ar],[1],centered)[32:]
   corr=correlate(white,white,mode='full',method='fft')[len(white)-1:];corr=corr/max(corr[0],1e-20)
   lo=round(rate*.006);hi=min(round(rate*.12),len(corr)//2)
   p0,p1=round(rate*.0025),round(rate*.0133)
   pitch=p0+np.argmax(c[p0:p1]);voiced=c[pitch]/max(c[0],1e-20)>.6
   scores=np.abs(corr[lo:hi]);peaks,_=find_peaks(scores,prominence=.05)
   candidates=[]
   for p in peaks:
    k=int(p+lo)
    if voiced and abs(k-round(k/pitch)*pitch)<rate*.0003:continue
    strength=abs(corr[k]);near=np.r_[scores[max(0,p-12):max(0,p-2)],scores[min(len(scores),p+3):min(len(scores),p+13)]]
    sharp=strength/(np.median(near)+.025) if len(near) else 0
    if strength>.22 and sharp>3:candidates.append((strength,k))
   if candidates:
    candidates.sort(reverse=True);strength,k=candidates[0]
    if len(candidates)>1 and candidates[1][0]>strength*.8:k=0
    if k and abs(k-lastlag)<=1:stable+=1
    else:stable=0
    lastlag=k
    if k and stable>=4:
     rho=float(corr[k]);rho=np.clip(rho,-.48,.48)
     a=(1-np.sqrt(max(.01,1-4*rho*rho)))/(2*rho)
     lag=k*step;coef=np.clip(a,-.6,.6);chosen+=1
   # A missing echo hypothesis slowly fades instead of generating persistent ghost echoes.
   else:coef*=.97;stable=0
   logs.append({'sample':start,'lag':lag,'coefficient':float(coef),'qualified_updates':chosen})
  stop=min(len(x),start+period)
  for n in range(start,stop):
   currentcoef=coef+alpha*(currentcoef-coef)
   y[n]=x[n]-(amount*currentcoef*y[n-lag] if lag>0 and n>=lag else 0)
 return y,logs
