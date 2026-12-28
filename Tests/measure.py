"""Measure a built VST3 with synthetic signals. Supply the plugin path and an output directory."""
from pathlib import Path
import csv, sys
import numpy as np
import pedalboard as pb

q = pb.load_plugin(str(Path(sys.argv[1]).resolve()))
dest = Path(sys.argv[2])
dest.mkdir(parents=True, exist_ok=True)
rates = (44100, 48000, 88200, 96000, 176400, 192000)
modes = ('1x','2x','4x','Zero')
def set_mode(mode, lift, drive=.5, ag=False):
    for name, v in dict(oversampling=min(mode,2)/2, zero_latency=int(mode==3),
                        hf_lift=int(lift), pentode=drive, triode=drive, auto_gain=int(ag)).items():
        q.parameters[name].raw_value = v
    assert q.reported_latency_samples == (0 if mode==3 else 80)

def render(x):
    data = np.ascontiguousarray(x,dtype='f')
    y = q(data,sr,buffer_size=256,reset=True)
    assert np.isfinite(y).all()
    return y.astype(float)

def db(x):
    return 20*np.log10(np.maximum(abs(x),1.e-14))

def rms(x):
    return np.sqrt(np.mean(x*x))

def write(name, rows):
    with (dest/(name+'.csv')).open('w',newline='') as f:
        w = csv.writer(f)
        w.writerows(rows)

freqs=[100,1000,2000,3000,5000,6000,8000,10000,12000,15000,18000,20000]
rows=[['rate','mode','lift',*freqs]]
for sr in rates:
    t=np.arange(sr)/sr
    k=np.log(min(21300,.49*sr)/40)
    x=np.pad(.0005*np.sin(2*np.pi*40*np.expm1(t*k)/k), (sr//2,sr-sr//2))
    spec=np.fft.rfft(x)
    for mode in range(4):
        for lift in (True,False):
            set_mode(mode,lift)
            mag=db(np.fft.rfft(render(x))[2*np.array(freqs)]/spec[2*np.array(freqs)])
            mag-=mag[1]
            rows.append([sr,modes[mode],int(lift),*np.round(mag,4)])
            if not lift:
                assert max(abs(mag[2:9])) < .2, (sr, mode, mag)
                assert max(mag[-3:]) < 0
                assert max(mag[-3:]-np.array(rows[-2][-3:])) < .1
write('response',rows)
print('48 sweeps passed')
# Bin-centred tones. Report the first harmonic folding at Nyquist for the high tone.
rows=[['rate','mode','lift','drive','H2_dBc','H3_dBc','IMD_1k_dBc','tone_Hz',
       'fold_order','fold_dBc','pink_gain_dB','pink_auto_gain_dB']]
for sr in (44100,48000,96000,192000):
    n=sr//5
    t=np.arange(n)/sr
    def tone(f): return np.sin(2*np.pi*t*f)
    f=min(16975,5*int(.365*sr/5))
    order=1+int(sr/(2*f))
    folded=abs(sr-order*f)
    freq=np.fft.rfftfreq(n,1/sr)
    pink=np.fft.irfft(np.exp(2j*np.pi*np.random.default_rng(91).random(len(freq)))*
                      ((freq>=30)&(freq<=18000))/np.sqrt(np.maximum(1,freq)))
    pink*=10**(-18/20)/rms(pink)
    def last(x): return render(np.tile(x,4))[-2*n:-n]
    def fft(x): return db(np.fft.rfft(last(x)))
    for mode in range(4):
        for drive in (.35,.5,.75):
            for lift in (True, False):
                set_mode(mode,lift,drive)
                s=fft(.45*tone(1000))
                im=fft(.22*(tone(7000)+tone(8000)))
                high=fft(.5*tone(f))
                gain=db(rms(last(pink))/rms(pink))
                set_mode(mode,lift,drive,True)
                auto=db(rms(last(pink))/rms(pink))
                rows.append([sr,modes[mode],int(lift),int(100*drive),round(s[400]-s[200],3),
                             round(s[600]-s[200],3),round(im[200]-im[1400],3),f,order,
                             round(high[folded//5]-high[f//5],3),round(gain,4),round(auto,4)])
changes=[rows[i+1][-1]-rows[i][-1] for i in range(1,len(rows),2)]
assert max(map(abs,changes)) < .03, changes
write('drive',rows)
print('96 drive combinations passed')
