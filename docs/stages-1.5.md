# TubeBox 1.5 · Individual stage measurements

The Windows x64 VST3 was tested with a 1 kHz sine at −18 dBFS peak, 48 kHz, 4× oversampling, HF Lift on, unity trims and Auto Gain off. The drive column sets both knobs. A bypassed stage ignores its knob. Harmonics are in dB relative to the fundamental. THD combines harmonics 2 through 20 by root sum of squares. The UI's saturation meter includes changes to the fundamental and therefore reads differently.

| Drive | Active stage | H2 (dBc) | H3 (dBc) | THD |
| ---: | --- | ---: | ---: | ---: |
| 35 | Both | −75.91 | −86.72 | 0.0167% |
| 35 | Pentode | −53.30 | −90.81 | 0.2163% |
| 35 | Triode | −50.18 | −94.54 | 0.3098% |
| 50 | Both | −49.62 | −74.51 | 0.3309% |
| 50 | Pentode | −49.83 | −83.87 | 0.3225% |
| 50 | Triode | −43.72 | −81.66 | 0.6517% |
| 50 | Neither | −155.63 | −165.12 | <0.00001% |

At 35 the cascade produces less H2 than either stage alone. The stages can partially cancel each other, and bypassing Pentode also changes the level hitting Triode. At higher drive, the cascade can generate much stronger upper harmonics. At 75 and −6 dBFS peak, THD was 29.53% together, 5.31% for Pentode and 4.31% for Triode. These results apply to the specific input level and frequency.

[All 32 measurements](measurements/stages.csv) include a separate Auto Gain test with −18 dBFS RMS pink noise. The largest absolute gain error was 0.015 dB across the four routes and drive settings 35, 50, 75 and 90. Other sources and levels can differ. Gain remains independent of the current audio level.

## Routing and validation

- Each bypassed drive is unity. Its waveshaper is skipped. The single-stage output trim uses the existing gain map with the inactive control at its unity position of 50. With both off, the tube section has unity gain. The filters remain active in every route.
- Auto Gain retains the original two-stage calibration and adds two single-stage curves plus a linear correction. The 25 ms smoothstep transition interpolates drive, shaping, output trim and calibration without starting a second oversampling engine.
- A 48 kHz low-level sweep checked 100 Hz, 1, 3, 5, 10, 15 and 20 kHz relative to 1 kHz. The largest difference from both stages on was under 0.001 dB at the measured points across both HF Lift settings, 1×, 2×, 4× and Zero Latency.
- All 192 routing and recall cases passed across six sample rates, four processing modes, four stage combinations and two gain/channel configurations. Parked knob changes had no effect. With both off, doubling the input doubled the output exactly in the test. Stereo channels with identical inputs matched.
- Loading older states with both stages initially disabled restored both enabled. Output matched version 1.4.0 bit for bit in 192 renders and version 1.3.0 in 72 renders, plus separate bypass checks.
- The offscreen editor checks covered Ctrl+click, Balance, per-stage and combined metering, and editor recreation during automation. The 317 Hz transition test at 0.12 peak measured a largest adjacent-sample change of 0.00518 or less.
- REAPER 7.86 on Windows opened the editor and switched through all four routes using the host parameters. Reported delay stayed at 80 samples in standard mode. A new host process reopened the saved project with Pentode active and Triode off at 73.

Run [stages.py](../Tests/stages.py) with NumPy and Pedalboard to reproduce the routing checks, sweep and CSV. The [build instructions](../README.md#build-on-windows) cover the C++ checks.
