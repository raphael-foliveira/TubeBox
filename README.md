# TubeBox

**DundasDSP · VST3 · 1.4.0**

TubeBox is a two-stage saturation effect for mono and stereo tracks. Drive the Pentode and Triode independently, or use Balance to trade drive between them. Both channels use the same transfer curves.

![TubeBox controls and saturation meters](docs/TubeBox.png)

[Download the Windows x64 VST3](https://github.com/raphael-foliveira/TubeBox/releases/latest)

Close your audio host, extract the release ZIP and copy `TubeBox.vst3` to `C:\Program Files\Common Files\VST3\`. Keep a single copy in the host's scan paths. Reopen the host and rescan if needed.

## Choose the voicing and latency

**HF Lift** starts on. Switch it off when stacking TubeBox across several buses to reduce the presence lift around 5–6 kHz. The correction runs after saturation and retains the high-frequency roll-off. Changes fade over 25 ms. Auto Gain adds a fixed 0.187 dB trim with HF Lift off.

**Zero Latency** starts off. For live monitoring, stop playback, enable it and let the host update delay compensation. It runs at the session sample rate with a minimum-phase filter, no lookahead and no added sample delay. The oversampling selector is disabled while monitoring and retains its previous setting. Disable Zero Latency for 2× or 4× oversampling when mixing, especially with bright sources or strong drive. The monitoring path changes phase and can produce more aliasing than oversampling.

Each instance saves both switches. HF Lift supports automation. Zero Latency is a manual setting because it changes host timing. Older sessions open with the original response and 80 samples of latency.

## Try it on a loop

1. Start with both tubes at 50 and turn on **I/O Link**. Raise **Input** to push both stages. The link applies the inverse input trim after the tubes.
2. Enable **Balance** and move either tube knob. The other moves in the opposite direction until it reaches its limit.
3. Enable **Auto Gain** to compare settings at approximately the same level. The correction comes from a table calibrated with pink noise at −18 dBFS RMS. It follows the controls, so loud and quiet passages get the same correction at a given setting.
4. Use **Output** for final level matching. Leave headroom for peaks above 0 dBFS.

**Ctrl+click** resets just the selected control, even with Balance enabled. Double-click also resets a knob. Input and Output default to 0 dB, both tube controls to 50, and oversampling to 4×. HF Lift is the only switch that starts on.

## Reading the meters

Each stage meter shows how much its stage reshapes the signal, with a percentage readout. **SATURATION** measures the combined change against a parallel path with the same drive and interstage filters and both shapers set to unity. Changes from the two stages can partly cancel. The percentage is the RMS difference divided by the RMS reference level over 40 ms, with DC removed per channel.

Green indicates a change below 1%, amber starts at 1%, and coral starts at 5%. The measurement includes peak compression and changes to the fundamental, so it differs from THD. Check **OUTPUT** for peak levels. Closing the editor suspends the meters. On reopening during playback, the saturation display allows about 320 ms for its reference and first complete measurement. The meters have no effect on audio.

## Build on Windows

This repository contains source code. The Windows x64 build uses CMake 3.22 or newer, Visual Studio 2022 with C++ support and a [JUCE](https://github.com/juce-framework/JUCE) CMake installation. Tested with JUCE 8.0.8.

Set `JUCE_PREFIX` to the installation prefix that contains `lib/cmake/JUCE-8.0.8`, then run these commands from the repository root in PowerShell.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$env:JUCE_PREFIX" -DTUBEBOX_BUILD_TESTS=ON
cmake --build build --config Release --target TubeBox_VST3 TubeBoxTests TubeBoxAutoGainTests TubeBoxVoicingTests
ctest --test-dir build -C Release --output-on-failure
```

Copy the `TubeBox.vst3` bundle from `build/TubeBox_artefacts/Release/VST3/` to a VST3 folder scanned by your host. Keep one installed copy. The standard 1×, 2× and 4× modes report 80 samples of latency.

## Development

See the [Windows test report](docs/validation-1.4.md) for frequency sweeps, distortion, CPU measurements and REAPER checks.

- [DSP.h](Source/DSP.h) implements the two waveshapers, filtering, oversampling and saturation measurements. [Data.h](Source/Data.h) stores the curve and filter tables.
- [TubeBox.cpp](Source/TubeBox.cpp) handles host parameters, saved state, smoothing and gain compensation. [Panel.h](Source/Panel.h) implements the editor.
- [calibrate.py](Source/calibrate.py) regenerates the included Auto Gain table in `Source/FixedGain.h` using Python and NumPy. Normal builds use the checked-in table.
- [AutoGainTests.cpp](Tests/AutoGainTests.cpp) compares block-settled gain with sample-wise gain exactly and checks that changing controls are never cached. It can be built independently of JUCE: `g++ -std=c++17 -O3 Tests/AutoGainTests.cpp -o /tmp/TubeBoxAutoGainTests && /tmp/TubeBoxAutoGainTests` (Linux).
- [PanelTests.cpp](Tests/PanelTests.cpp) exercises control resets, linking and meter behaviour in an offscreen editor.
- [compare.py](Tests/compare.py) compares two VST3 builds with Python, NumPy and Pedalboard. Run `python Tests/compare.py <reference.vst3> <candidate.vst3>` to check state transfer, 72 mono and stereo renders across six sample rates, and bypass.
- [measure.py](Tests/measure.py) measures sweeps, harmonics, intermodulation, alias components and Auto Gain with synthetic signals. Run `python Tests/measure.py <candidate.vst3> build/measure` with NumPy and Pedalboard.
- [VoicingTests.cpp](Tests/VoicingTests.cpp) compares the filters with a direct base-rate prototype. [Benchmark.cpp](Tests/Benchmark.cpp) measures the full processor across eight stereo instances.
