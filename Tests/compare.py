from pathlib import Path
import numpy as np, pedalboard as pb, sys
old, new = (pb.load_plugin(str(Path(path).resolve())) for path in sys.argv[1:3])
extra=set(new.parameters)-set(old.parameters)
defaults=dict(zero_latency=0,hf_lift=1,pentode_enabled=1,triode_enabled=1)
removed=set(old.parameters)-set(new.parameters)
assert removed<={"input_output_link"} and extra<=set(defaults)
if "input_output_link" in removed:
    old.parameters["input_output_link"].raw_value=0
rng=np.random.default_rng(136)
runs=0
modes = [(os,0,1) for os in (0,.5,1)]
if "zero_latency" in old.parameters:
    modes += [(os,0,0) for os in (0,.5,1)] + [(1,1,lift) for lift in (0,1)]
for sr in (44100,48000,88200,96000,176400,192000):
    x=rng.normal(size=(2,16384)).astype(np.float32)*.29
    x[:,6500:7200]=0
    x[:,13000:]=x[:1,13000:]
    for factor,live,lift in modes:
        if "zero_latency" in old.parameters:
            old.parameters["zero_latency"].raw_value=live
            old.parameters["hf_lift"].raw_value=lift
        for ag in (0,1):
            for ch in (1,2):
                for k,v in dict(pentode=.71 if ch==2 else .25,triode=.97 if ag else .36,input_db=.64,output_db=.42,oversampling=factor,balance_link=ag,auto_gain=ag,bypass=0).items():
                    old.parameters[k].raw_value=v
                for key in extra:
                    new.parameters[key].raw_value=1-defaults[key]
                new.raw_state=old.raw_state
                for key in extra:
                    assert new.parameters[key].raw_value==defaults[key]
                assert new.reported_latency_samples==(0 if live else 80)
                assert all(abs(new.parameters[k].raw_value-par.raw_value)<1e-6 for k,par in old.parameters.items() if k not in removed)
                a,b=(q(x[:ch].copy(),sr,buffer_size=127 if ag else 512,reset=True) for q in (old,new))
                assert np.isfinite(b).all() and a.tobytes()==b.tobytes(),(sr,factor,ag,ch,np.max(np.abs(a-b)))
                runs+=1
print(runs,"bit-identical renders, including preset transfer between builds")
if "input_output_link" in removed:
    old.parameters["input_output_link"].raw_value=1
    new.raw_state=old.raw_state
    assert b'iolink' not in new.raw_state
    assert all(abs(new.parameters[k].raw_value-par.raw_value)<1e-6
               for k,par in old.parameters.items() if k not in removed)
    print("Obsolete link discarded, remaining settings preserved")
for q in (old,new):
    if "zero_latency" in q.parameters:
        q.parameters["zero_latency"].raw_value=0
    q.parameters['bypass'].raw_value=1
a,b=(q(x.copy(),48000,buffer_size=512,reset=True) for q in (old,new))
assert a.tobytes()==b.tobytes()
print("Bypass bit-identical")
