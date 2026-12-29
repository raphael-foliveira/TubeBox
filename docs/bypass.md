# Settled bypass

TubeBox switches to the cheaper path at the first block that starts fully dry. Both the bypass parameter and the host bypass callback use it. Turning the effect back on starts the original 12 ms fade on the first sample. No extra wait, latency notification, allocation or catch-up loop is needed.

The slow filters retain significant history even after several thousand samples. To keep that history current, TubeBox continues to process the input filters, upsampler, both selected nonlinear stages and interstage filters, including control ramps. Every sample still enters the real output FIR history. At 2× and 4×, while muted, only the downstream post high-pass and optional presence EQ receive an approximation. A short triangular average centred at the same 40-sample delay replaces the 161- or 321-tap convolution. It has unit DC gain and zero response at multiples of the host rate up to the oversampled Nyquist frequency. Once the wet signal becomes audible the original decimator runs immediately. Its history is current, though the downstream IIR states may differ slightly.

The dry path retains all mode transitions and the original 80 samples of latency (zero in Zero Latency). Auto Gain ramps keep advancing while the gain calculation is skipped. Dry output peaks remain live. The meter-only linear reference stops while muted and needs about 320 ms for warm-up and the first complete saturation reading on return, as when reopening the editor. At 1× and Zero Latency there is no long decimation filter to skip, so expect smaller savings.

## Windows checks

The panel test compares the output against a continuously wet second processor with an independent dry tap and 12 ms envelope. It covers both bypass entry points, one and two channels, six sample rates from 44.1 to 192 kHz, variable blocks of 1–1024 frames, bass, a continuous tone, bursts, and changes to drive, tube routing, HF Lift and Auto Gain. The dry samples matched exactly. Maximum absolute sample differences over these sequences were zero at 1× and Zero Latency, 3.99e−6 at 2× and 5.04e−6 at 4×. Other signals and settings may give different results.

The Windows x64 Release VST3 passed the 47 standard SDK validator tests and 192 bit-exact active render comparisons with the 1.6.0 build. REAPER 7.86 loaded the isolated plugin, opened the editor, toggled bypass and recalled the project with the expected 80-sample delay.

## Reproduce timing

Build `TubeBoxBench` in Release with tests enabled. To measure the baseline use the same `Tests/Benchmark.cpp` with the older processor sources. Run `build/Release/TubeBoxBench.exe 3 bypass` twice per build in A/B/B/A order. Omit `bypass` for active processing. Each row starts with mode (0, 1, 2, 3 for 1×, 2×, 4×, Zero Latency), editor-open flag, and HF Lift off flag, followed by nanoseconds per stereo frame per instance.

These measurements use MSVC 19.44, an i7-12650H, eight stereo instances, 48 kHz, 256-frame blocks and Auto Gain on. Timings include the processor and buffer copy with meter updates when open, excluding GUI painting. The table shows medians over six passes with HF Lift on. Background load and clock changes can exceed small differences.

| Mode | Main closed | Bypass change closed | Main open | Bypass change open |
| --- | ---: | ---: | ---: | ---: |
| 1× | 133.1 | 114.0 | 142.3 | 117.7 |
| 2× | 339.5 | 213.9 | 333.6 | 239.5 |
| 4× | 567.3 | 435.5 | 603.8 | 436.1 |
| Zero Latency | 130.8 | 126.6 | 131.4 | 121.2 |

With the separate SIMD change from PR #8 applied to both builds, 4× settled bypass went from 376.1 to 288.4 ns closed and 412.2 to 289.4 ns open. The savings at 1× with SIMD were about 1.5%, within timing noise.
