# TubeBox 1.4.0 validation

## Windows host and compatibility

The Windows x64 build used JUCE 8.0.8 and Visual Studio 2022 in Release mode. REAPER 7.86 loaded the packaged VST3 in an isolated profile. A ReaScript opened the floating editor, switched HF Lift off, enabled Zero Latency, closed and reopened the editor, and restored standard mode. REAPER reported **80 → 0 → 80 samples** through the track FX `pdc` property. Separate launches saved and reopened a project with both new settings changed. It restored Zero Latency on, HF Lift off and 0 samples of delay.

All 72 static output comparisons against 1.3.0 matched bit for bit, plus bypass. Each case loaded 1.3.0 state over the opposite new settings. The matrix covered six rates, mono and stereo, three oversampling settings and both Auto Gain states. The C++ tests also compared two simultaneous instances during automation, host and parameter bypass, mode changes and editor recreation. The instance with no editor produced identical samples and no meter frames.

At every tested rate, the first wet impulse sample in Zero Latency was nonzero and dry bypass aligned to sample 0. Standard dry bypass aligned to sample 80. A 317 Hz tone at 0.12 peak with repeated switches produced a maximum adjacent-sample step of 0.00517. This checks the plugin's ramp. Host realignment can still interrupt playback, so change Zero Latency with the transport stopped. These are automated checks. They do not assess listening preference or every host's live PDC behaviour.

## Voicing

[48 sweep results](measurements/response.csv) · [96 drive tests](measurements/drive.csv) · [Direct monitoring prototype](measurements/prototype.csv)

The VST3 sweep used a one-second exponential sine at 0.0005 peak, starting at 40 Hz. Values below are dB relative to 1 kHz at 48 kHz and 4×. Across 44.1, 48, 88.2, 96, 176.4 and 192 kHz and all four modes, the test points from 2 to 12 kHz stayed within 0.115 dB of 1 kHz with HF Lift off.

| HF Lift | 3 kHz | 5 kHz | 6 kHz | 10 kHz | 15 kHz | 20 kHz |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| On | +0.510 | +0.745 | +0.755 | +0.414 | −0.398 | −1.393 |
| Off | +0.039 | +0.085 | +0.026 | +0.089 | −0.397 | −1.348 |

Three cut-only biquads after the nonlinear stages avoid changing tube excitation, meter taps or anti-alias filtering. The small change at 20 kHz in this table comes from normalization to 1 kHz. The correction never boosts the absolute top end. A 25 ms crossfade handles automation. On −18 dBFS RMS pink noise the measured mean loss was 0.187 dB. A fixed trim in Auto Gain reduced the largest matched on/off difference to 0.015 dB. Program material can differ.

### Choosing the monitoring filter

The direct unfiltered prototype lost the 1× roll-off, changing 20 kHz by +1.393 dB relative to 1 kHz at 48 kHz. At 50/50 drive the folded component from a 16,975 Hz sine changed from −35.63 to −34.84 dBc. Converting the 81 taps to a causal minimum-phase response preserved the magnitude within 0.001 dB at the sweep points. The first tap uses the current input. The minimum-phase filter adds frequency-dependent phase shift and the impulse maximum can occur after its onset at higher rates.

The table shows levels in dBc at 48 kHz with both tubes at 50 and HF Lift on. H2 and H3 use a 1 kHz tone at 0.45 peak. IMD is the 1 kHz difference product from 7 and 8 kHz tones at 0.22 peak each, relative to the 7 kHz component. The fold column measures the 14,050 Hz component of the 16,975 Hz test at 0.5 peak. It is one alias component, not total alias energy.

| Mode | H2 | H3 | IMD | Fold |
| --- | ---: | ---: | ---: | ---: |
| 1× | −38.37 | −51.89 | −39.95 | −35.63 |
| 2× | −38.38 | −51.89 | −39.86 | −102.30 |
| 4× | −38.38 | −51.89 | −39.84 | −105.89 |
| Zero Latency | −38.37 | −51.89 | −39.95 | −35.63 |

Drive tests covered 35/35, 50/50 and 75/75 at 44.1, 48, 96 and 192 kHz. Compared with standard 1×, monitoring differed by at most 0.007 dB for H2, 0.001 dB for H3 and 0.431 dB for the difference product in the reported results. Use 2× or 4× to reduce high-frequency aliasing.

## Processor timing

Windows x64, Intel Core i7-12650H, logical CPU 2, eight stereo instances at 48 kHz, 256-frame buffers, 50/50 drive and Auto Gain on. Median of five runs in alternating build order. Each instance warmed up for 32 blocks and processed 96 timed blocks per run with deterministic stereo noise. Each number is ns per stereo frame per instance including the input buffer copy. The editor-open test includes audio-thread metering and excludes painting. These timings cannot predict an entire DAW session.

| Mode | Before, closed | 1.4 closed | Before, open | 1.4 open | 1.4 closed, HF Lift off |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1× | 125.7 | 111.0 | 121.4 | 124.6 | 122.6 |
| 2× | 301.5 | 285.0 | 302.6 | 312.8 | 290.5 |
| 4× | 603.4 | 559.1 | 608.0 | 595.5 | 564.1 |
| Zero Latency | — | 125.9 | — | 125.3 | 149.4 |

The baseline is commit `d5e0253` with the same benchmark harness and settled Auto Gain caching already in place. Closed-editor time fell by about 12%, 5% and 7% at 1×, 2× and 4×. Open-editor time was slightly higher at 1× and 2×. The standard FIR kernels remain unchanged. To repeat, build the optional `TubeBoxBench` target and run `TubeBoxBench 1` for each pass. Columns are mode (0 through 3), editor open, HF Lift off, then timing per run.
