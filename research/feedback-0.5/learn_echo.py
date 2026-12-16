import numpy as np
from scipy.signal import resample_poly,lfilter,correlate,find_peaks
from scipy.linalg import solve_toeplitz

def estimate(x,sr):
 step=max(1,int(round(sr/8000)));rate=sr/step;length=round(sr*.256);proposals=[];eligible=0
 # Independent windows over all past LEARN audio, not repeatedly overlapping the same vowel.
 for start in range(0,len(x)-length,round(sr*.4)):
  raw=x[start:start+length];dec=resample_poly(raw,1,step)
  if np.mean(raw*raw)<np.mean(x*x)*.03:continue
  eligible+=1;dec=dec-np.mean(dec);c=correlate(dec,dec,mode='full',method='fft')[len(dec)-1:]
  try:ar=solve_toeplitz(c[:16]+np.r_[c[0]*1e-5,np.zeros(15)],-c[1:17],check_finite=False)
  except Exception:continue
  white=lfilter(np.r_[1,ar],[1],dec)[32:];corr=correlate(white,white,mode='full',method='fft')[len(white)-1:];corr/=max(corr[0],1e-20)
  lo,hi=round(rate*.020),round(rate*.120);scores=abs(corr[lo:hi]);peaks,_=find_peaks(scores,prominence=.05);candidates=[]
  for p in peaks:
   k=int(p+lo);near=np.r_[scores[max(0,p-12):max(0,p-2)],scores[min(len(scores),p+3):min(len(scores),p+13)]]
   strength=abs(corr[k]);sharp=strength/(np.median(near)+.025) if len(near) else 0
   if strength>.22 and sharp>3:candidates.append((strength,k))
  if not candidates:continue
  strength,k=max(candidates)
  # Refine delay with the identical sparse whitening polynomial on full-rate past data.
  w=raw.copy()
  for j,a in enumerate(ar,1):w[j*step:]+=a*raw[:-j*step]
  w=w[32*step:]
  options=[]
  for lag in range(max(round(sr*.020),k*step-step),min(round(sr*.12),k*step+step)+1):
   a,b=w[lag:],w[:-lag];rho=np.dot(a,b)/np.sqrt(max(1e-24,np.dot(a,a)*np.dot(b,b)));options.append((abs(rho),lag,rho))
  _,lag,rho=max(options);proposals.append((round(lag/sr*2000),lag,rho))
 if not proposals:return {'lag':0,'gain':0,'confidence':0,'eligible':eligible,'hits':0}
 bins={}
 for key,lag,rho in proposals:bins.setdefault(key,[]).append((lag,rho))
 clusters=sorted(bins.items(),key=lambda z:len(z[1]),reverse=True);key,wins=clusters[0];hits=len(wins)
 if hits<max(8,eligible*.25) or (len(clusters)>1 and len(clusters[1][1])>hits*.5):return {'lag':0,'gain':0,'confidence':0,'eligible':eligible,'hits':hits}
 lag=round(np.median([a for a,b in wins]));rho=float(np.median([b for a,b in wins]));rho=np.clip(rho,-.48,.48)
 gain=float(np.clip((1-np.sqrt(max(.01,1-4*rho*rho)))/(2*rho),-.55,.55))
 return {'lag':lag,'gain':gain,'confidence':hits/max(eligible,1),'eligible':eligible,'hits':hits}
def apply(x,parameters,amount=1):
 lag=parameters['lag'];g=parameters['gain']*amount
 if not lag:return x.copy()
 # Whole current sample, ordinary stable causal IIR, no delayed output/resynthesis.
 den=np.zeros(lag+1);den[0]=1;den[-1]=g
 return lfilter([1],den,x)
