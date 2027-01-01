# TubeBox

**DundasDSP · VST3 · 1.8.0**

TubeBox is a two-stage saturation effect for mono and stereo tracks. Drive the Pentode and Triode independently, or use Balance to trade drive between them. Both channels use the same transfer curves.

![TubeBox controls and saturation meters](docs/TubeBox.png)

[Download the Windows x64 VST3](https://github.com/raphael-foliveira/TubeBox/releases/latest)

Close your audio host, extract the release ZIP and copy `TubeBox.vst3` to `C:\Program Files\Common Files\VST3\`. Keep a single copy in the host's scan paths. Reopen the host and rescan if needed.

**Version 1.8** introduces a resizable DundasDSP editor with direct oversampling keys, a vertical output meter and a power button in the header. Audio processing and saved settings are unchanged from 1.7. See the [bypass measurements](docs/bypass.md).

## License and source

TubeBox is distributed under the [GNU Affero General Public License v3](LICENSE), without warranty. The [1.8.0 corresponding source](https://github.com/raphael-foliveira/TubeBox/releases/download/v1.8.0/TubeBox-1.8.0-Corresponding-Source.zip) includes the plugin, tests, build instructions, JUCE 8.0.8 and dependency notices. The Windows ZIP also includes the license and third-party notices.

## Compatibility

**Upgrading from versions before 1.6** — I/O Link has been removed. If you used it, check the level of those instances and adjust Output manually. Saved Input, Output and Auto Gain settings are retained. Automation of the old link no longer applies.

## Listen to one tube at a time

Use the power button next to **Pentode** or **Triode**. An unlit button and a **BYPASSED** meter mark an inactive stage. Its knob keeps its value. **Balance** pauses when either tube is off and resumes at the current positions when both are back on.

| Pentode | Triode | Signal path |
| --- | --- | --- |
| On | On | Original two-stage saturation |
| On | Off | Pentode alone |
| Off | On | Triode alone |
| Off | Off | Linear filtering, HF Lift and gain controls |

![Pentode active with Triode bypassed](docs/ui-preview/pentode.png)

Both switches default to on, including in older projects. Ctrl+click either power button to turn its stage on. Automate **Pentode enabled** and **Triode enabled** independently. Each change fades over 25 ms. Use the power button at the top right to hear the dry input. Mint means active and red means bypassed.

For a quick comparison, set both tubes to 35 and toggle them separately. The two stages can partially cancel each other's harmonics, so switching one off can increase distortion. See the [isolated stage measurements](docs/stages-1.5.md).

## Choose the voicing and latency

Drag the bottom-right corner to resize the editor. The header offers **Off** (1×), **2×** and **4×** oversampling. Ctrl+click any of these keys to restore 4×.

**HF Lift** below Output starts on. Switch it off when stacking TubeBox across several buses to reduce the presence lift around 5–6 kHz. The correction runs after saturation and retains the high-frequency roll-off. Changes fade over 25 ms. Auto Gain adds a fixed 0.187 dB trim with HF Lift off.

**Zero Latency** starts off. For live monitoring, stop playback, enable it and let the host update delay compensation. It runs at the session sample rate with a minimum-phase filter, no lookahead and no added sample delay. The oversampling selector is disabled while monitoring and retains its previous setting. Disable Zero Latency for 2× or 4× oversampling when mixing, especially with bright sources or strong drive. The monitoring path changes phase and can produce more aliasing than oversampling.

Each instance saves both switches. HF Lift supports automation. Zero Latency is a manual setting because it changes host timing. Older sessions open with the original response and 80 samples of latency.

## Try it on a loop

1. Start with both tubes at 50. Raise **Input** to push both stages.
2. Enable **Balance** and move either tube knob. The other moves in the opposite direction until it reaches its limit.
3. Enable **Auto Gain** below Input to compare settings at approximately the same level. The correction comes from a table calibrated with pink noise at −18 dBFS RMS. It follows the controls, so loud and quiet passages get the same correction at a given setting.
4. Use **Output** for final level matching. Leave headroom for peaks above 0 dBFS.

**Ctrl+click** resets just the selected control, even with Balance enabled. Double-click also resets a knob. Input and Output default to 0 dB, both tube controls to 50, and oversampling to 4×. HF Lift and both tube stages start on.

## Reading the meters

Each stage meter shows how much that tube reshapes the signal. **SATURATION** follows the power buttons.

- **Both tubes on** — the meter compares the combined signal with a linear reference that uses the same drive and interstage filters. The two stages can partly cancel.
- **One tube on** — the overall percentage mirrors the active tube exactly, including during meter decay.
- **Both tubes off** — the overall meter reads **0.00%**. The output meters continue to show the filtered signal.

The percentage is the RMS difference divided by the RMS reference level over 40 ms, with DC removed per channel.

Green indicates a change below 1%, amber starts at 1%, and coral starts at 5%. The measurement includes peak compression and changes to the fundamental, so it differs from THD. The vertical **OUTPUT** meter shows left and right peaks in dBFS. Closing the editor suspends the meters. On reopening during playback, the saturation display allows about 320 ms for its reference and first complete measurement. The meters have no effect on audio.

## Build on Windows

This repository contains source code. The Windows x64 build uses CMake 3.22 or newer, Visual Studio 2022 with C++ support and a [JUCE](https://github.com/juce-framework/JUCE) CMake installation. Tested with JUCE 8.0.8.

Set `JUCE_PREFIX` to the installation prefix that contains `lib/cmake/JUCE-8.0.8`, then run these commands from the repository root in PowerShell.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$env:JUCE_PREFIX" -DTUBEBOX_BUILD_TESTS=ON
cmake --build build --config Release --target TubeBox_VST3 TubeBoxTests TubeBoxAutoGainTests TubeBoxVoicingTests TubeBoxFirTests TubeBoxFirBench TubeBoxFirBenchScalar
ctest --test-dir build -C Release --output-on-failure
```

Copy the `TubeBox.vst3` bundle from `build/TubeBox_artefacts/Release/VST3/` to a VST3 folder scanned by your host. Keep one installed copy. The standard 1×, 2× and 4× modes report 80 samples of latency.

## Development

See the [Windows test report](docs/validation-1.4.md) for frequency sweeps, distortion, CPU measurements and REAPER checks.

- [DSP.h](Source/DSP.h) implements the two waveshapers, filtering, oversampling and saturation measurements. [Data.h](Source/Data.h) stores the curve and filter tables.
- [TubeBox.cpp](Source/TubeBox.cpp) handles host parameters, saved state, smoothing and gain compensation. [Panel.h](Source/Panel.h) implements the editor.
- [calibrate.py](Source/calibrate.py) regenerates the Auto Gain tables in `Source/FixedGain.h` and `Source/StageGain.h` using Python and NumPy. Normal builds use the checked-in table.
- [AutoGainTests.cpp](Tests/AutoGainTests.cpp) compares block-settled gain with sample-wise gain exactly and checks that changing controls are never cached. It can be built independently of JUCE: `g++ -std=c++17 -O3 Tests/AutoGainTests.cpp -o /tmp/TubeBoxAutoGainTests && /tmp/TubeBoxAutoGainTests` (Linux).
- [PanelTests.cpp](Tests/PanelTests.cpp) exercises resizing, hit targets, control resets, linking and meter behaviour in an offscreen editor.
- [compare.py](Tests/compare.py) compares two VST3 builds with Python, NumPy and Pedalboard. Run `python Tests/compare.py <reference.vst3> <candidate.vst3>` to check state transfer, mono and stereo renders across six sample rates, and bypass.
- [measure.py](Tests/measure.py) measures sweeps, harmonics, intermodulation, alias components and Auto Gain with synthetic signals. Run `python Tests/measure.py <candidate.vst3> build/measure` with NumPy and Pedalboard.
- [FirTests.cpp](Tests/FirTests.cpp) compares the SSE2 FIR against the original scalar calculation bit for bit for every filter bank and four history alignments. [FirBenchmark.cpp](Tests/FirBenchmark.cpp) checks full stereo DSP render digests across six sample rates and four modes, and benchmarks the FIR paths without needing JUCE. The FIR uses SSE2 on supported compiler targets and retains the scalar implementation elsewhere.
- [VoicingTests.cpp](Tests/VoicingTests.cpp) compares the filters with a direct base-rate prototype. [Benchmark.cpp](Tests/Benchmark.cpp) measures the full processor across eight stereo instances.
- [stages.py](Tests/stages.py) checks independent stage routing, state recall and voicing. Run `python Tests/stages.py <candidate.vst3> build/stages.csv` to measure harmonics and Auto Gain.

### Reproduce the FIR benchmark

Use Release/optimized builds without fast-math. On Linux the standalone
benchmark does not require JUCE:

```sh
g++ -std=c++17 -O3 Tests/FirBenchmark.cpp -o /tmp/tb-fir-simd
g++ -std=c++17 -O3 -DTUBEBOX_FORCE_SCALAR_FIR Tests/FirBenchmark.cpp -o /tmp/tb-fir-scalar
cmake -DSIMD=/tmp/tb-fir-simd -DSCALAR=/tmp/tb-fir-scalar -P Tests/CompareFirRenders.cmake
/tmp/tb-fir-scalar
/tmp/tb-fir-simd
```

The final two commands report one line per mode at 48 kHz, with seven
timings (nanoseconds per stereo frame) followed by an output digest. Mode
-1 is Zero Latency; modes 0, 1 and 2 are 1×, 2× and 4×. Alternate build order
across runs. This isolates core DSP, not host or UI performance, and the
scalar path remains available for non-SSE2 targets.
