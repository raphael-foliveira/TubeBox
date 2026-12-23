"""Generate a control-only attenuation table. Run in Source alongside Data.h."""
from pathlib import Path
import numpy as np
import re
from numpy.fft import rfft,irfft,rfftfreq
path=Path(__file__).parent
s=(path/'Data.h').read_text()
def tb(n):
 return np.array([float(x) for x in re.findall(r'(-?[0-9.]+e[+-][0-9]+)f',s.split('float '+n+'[')[1].split(';')[0])])
N=4096
sr=48000
f=rfftfreq(N,1/sr)
rng=np.random.default_rng(2412)
def rms(z):return np.sqrt(np.mean(z**2,axis=-1))
source=irfft(np.exp(2j*np.pi*rng.random(len(f)))*((f>=30)&(f<=18000))/np.sqrt(np.maximum(1,f)))
source*=10**(-18/20)/rms(source)
def hp(freq,n):
 d=1j*np.tan(np.pi*rfftfreq(n))
 return d/(d+np.tan(np.pi*freq/(sr*n/N)))
weight=tb('filterWeights').reshape(2,5)
d=1j*np.tan(np.pi*rfftfreq(N*4))
basis=d/(d+np.pi*tb('frequencies')[:,None]/(4*sr))
mid,post=1+weight@basis
us=tb('up4').reshape(6,4,81)[1,:,::-1].T.ravel()
ds=tb('down4')[::-1]
u=np.zeros(4*N)
u[::4]=irfft(rfft(source)*hp(.77487,N)*hp(.35573,N))
u=irfft(rfft(u)*rfft(us,n=4*N)/(mid*post))
pre=hp(1.76867,4*N)*mid
post=post*rfft(ds,n=4*N)
stage1=tb('extended')
stage2=tb('curve')
def lookup(z,table):
 pos=np.clip(1000*z+len(table)//2,0,len(table)-1.00000001)
 i=pos.astype(np.int32)
 return table[i]+(table[i+1]-table[i])*(pos-i)
def first(x):
 z=x*(1+x*(.05094756+x*(-.01561894+x*(.00102832-.000034114*x))))
 return np.where(abs(x)>1.75,lookup(x,stage1),z)
rows=[]
drives=np.arange(81)/40
drives[0]=1.e-5
for step in range(153):
 a=10**((step/2-36)/20)
 v=irfft(rfft(first(a*u))*pre)
 row=[]
 for b in np.array_split(drives,6):
  z=lookup(b[:,None]*v,stage2)
  w=irfft(rfft(z)*post)[:,::4]
  w=irfft(rfft(w)*hp(.77487,N))
  row.extend(a*b*rms(source)/rms(w))
 rows.append(row)
rows=np.array(rows)
assert np.isfinite(rows).all() and (rows>0).all()
print(rows.min(),rows.max(),rows[72,40])
with open(path/'FixedGain.h','w') as out:
 out.write('#pragma once\n// 48 kHz, 4x, pink reference, -18 dBFS RMS. Input drive -36 to +40 dB by 0.5 dB, stage two drive 0 to 2 by 0.025.\nnamespace tube {\ninline constexpr float calibration[153][81]={\n')
 for row in rows:out.write('{'+','.join('%.9ef'%v for v in row)+'},\n')
 out.write('};\n}\n')
