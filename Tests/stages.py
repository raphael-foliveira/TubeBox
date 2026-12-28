"""VST3 stage routing checks and synthetic measurements. Run with a plugin path and CSV path."""
import csv
from pathlib import Path
import sys

import numpy as np
import pedalboard as pb

plugin = pb.load_plugin(str(Path(sys.argv[1]).resolve()))
routes = [(1, 1, 'Both'), (1, 0, 'Pentode'), (0, 1, 'Triode'), (0, 0, 'Linear')]


def set_params(**settings):
    for key, value in settings.items():
        plugin.parameters[key].raw_value = value


def render(x, sr=48000):
    y = plugin(np.ascontiguousarray(x, dtype=np.float32), sr, buffer_size=256, reset=True)
    assert np.isfinite(y).all()
    return y.astype(float)


def db(v):
    return 20*np.log10(np.maximum(abs(v), 1e-15))


def rms(x):
    return np.sqrt(np.mean(x*x))


def routing():
    rng = np.random.default_rng(519)
    checks = 0
    for sr in (44100, 48000, 88200, 96000, 176400, 192000):
        for mode in range(4):
            for ag in (0, 1):
                x = rng.normal(0, .22, 8192)
                if ag:
                    x = np.tile(x, (2, 1))
                for p, t, name in routes:
                    set_params(pentode_enabled=p, triode_enabled=t, pentode=.63, triode=.58,
                               oversampling=min(2,mode)/2, zero_latency=int(mode==3),
                               input_db=.625, auto_gain=ag, input_output_link=ag, hf_lift=1-ag)
                    state = plugin.raw_state
                    y = render(x, sr)
                    assert plugin.reported_latency_samples == (0 if mode==3 else 80)
                    if ag:
                        assert np.array_equal(y[0], y[1])
                    if not p:
                        set_params(pentode=1)
                    if not t:
                        set_params(triode=0)
                    assert np.array_equal(y, render(x, sr)), (sr, mode, name, 'parked control')
                    set_params(pentode_enabled=1-p, triode_enabled=1-t)
                    plugin.raw_state = state
                    assert np.array_equal(y, render(x, sr)), (sr, mode, name, 'restore')
                    if not p and not t:
                        assert np.array_equal(y, 2*render(x*.5, sr)), 'linear scaling'
                    checks += 1
    print(checks, 'routing and recall checks passed')


def voicing():
    sr = 48000
    t = np.arange(sr)/sr
    k = np.log(21000/40)
    x = np.pad(.0005*np.sin(2*np.pi*40*np.expm1(t*k)/k), sr//2)
    bins = 2*np.array([100,1000,3000,5000,10000,15000,20000])
    original = np.fft.rfft(x)[bins]
    set_params(input_db=.5, output_db=.5, input_output_link=0, auto_gain=0, pentode=.5, triode=.5)
    worst = 0.
    for mode in range(4):
        for lift in (0,1):
            set_params(oversampling=min(mode,2)/2, zero_latency=int(mode==3), hf_lift=lift)
            for p,t,_ in routes:
                set_params(pentode_enabled=p, triode_enabled=t)
                response = db(np.fft.rfft(render(x))[bins]/original)
                response -= response[1]
                if p and t:
                    reference = response
                worst = max(worst, np.max(abs(response-reference)))
    print('Largest voicing deviation from both stages (dB)', worst)
    assert worst < .01


def measure():
    set_params(input_db=.5, output_db=.5, input_output_link=0, zero_latency=0, oversampling=1, hf_lift=1)
    sr, n = 48000, 24000
    sine = np.sin(2*np.pi*1000*np.arange(n)/sr)
    f = np.fft.rfftfreq(n, 1/sr)
    pink = np.fft.irfft(np.exp(2j*np.pi*np.random.default_rng(15).random(len(f)))*
                        ((f >= 30) & (f <= 18000))/np.sqrt(np.maximum(1, f)))
    pink *= 10**(-18/20)/rms(pink)
    rows = []
    for p, t, name in routes:
        for knob in (.35, .5, .75, .9):
            set_params(pentode_enabled=p, triode_enabled=t, pentode=knob, triode=knob, auto_gain=1)
            gain = db(rms(render(np.tile(pink, 3))[n:2*n])/rms(pink))
            assert abs(gain) < .05, (name, knob, gain)
            set_params(auto_gain=0)
            for level in (-18, -6):
                x = np.tile(sine * 10**(level/20), 3)
                spectrum = np.abs(np.fft.rfft(render(x)[n:2*n]))
                relative = spectrum[500:10001:500]/spectrum[500]
                thd = np.linalg.norm(relative[1:])*100
                if name == 'Linear':
                    assert thd < .0001
                rows.append([name, int(knob*100), level, *np.round(db(relative[1:5]), 3),
                             round(thd, 7), round(gain, 4)])
    dest = Path(sys.argv[2])
    dest.parent.mkdir(parents=True, exist_ok=True)
    with dest.open('w', newline='') as out:
        w = csv.writer(out)
        w.writerow(['route','drive','peak_dBFS','H2_dBc','H3_dBc','H4_dBc','H5_dBc',
                    'THD_2_20_percent','pink_auto_gain_dB'])
        w.writerows(rows)
    print(len(rows), 'harmonic measurements')


if __name__ == '__main__':
    routing()
    voicing()
    measure()
