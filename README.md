# TubeBox

**DundasDSP · VST3 · 1.3.0**

TubeBox is a two-stage saturation effect for mono and stereo tracks. Drive the Pentode and Triode independently, or use Balance to trade drive between them. Both channels use the same transfer curves.

![TubeBox controls and saturation meters](docs/TubeBox.png)

## Try it on a loop

1. Start with both tubes at 50 and turn on **I/O Link**. Raise **Input** to push both stages. The link applies the inverse input trim after the tubes.
2. Enable **Balance** and move either tube knob. The other moves in the opposite direction until it reaches its limit.
3. Enable **Auto Gain** to compare settings at approximately the same level. The correction comes from a table calibrated with pink noise at −18 dBFS RMS. It follows the controls, so loud and quiet passages get the same correction at a given setting.
4. Use **Output** for final level matching. Leave headroom for peaks above 0 dBFS.

**Ctrl+click** resets just the selected control, even with Balance enabled. Double-click also resets a knob. Input and Output default to 0 dB, both tube controls to 50, and oversampling to 4×. All switches start off.

## Reading the meters

Each stage meter shows how much its stage reshapes the signal, with a percentage readout. **SATURATION** measures the combined change against a parallel path with the same drive and interstage filters and both shapers set to unity. Changes from the two stages can partly cancel. The percentage is the RMS difference divided by the RMS reference level over 40 ms, with DC removed per channel.

Green indicates a change below 1%, amber starts at 1%, and coral starts at 5%. The measurement includes peak compression and changes to the fundamental, so it differs from THD. Check **OUTPUT** for peak levels. The meters have no effect on audio.

## Build on Windows

This repository contains source code. The Windows x64 build uses CMake 3.22 or newer, Visual Studio 2022 with C++ support and a [JUCE](https://github.com/juce-framework/JUCE) CMake installation. Tested with JUCE 8.0.8.

Set `JUCE_PREFIX` to the installation prefix that contains `lib/cmake/JUCE-8.0.8`, then run these commands from the repository root in PowerShell.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$env:JUCE_PREFIX" -DTUBEBOX_BUILD_TESTS=ON
cmake --build build --config Release --target TubeBox_VST3 TubeBoxTests TubeBoxAutoGainTests
ctest --test-dir build -C Release --output-on-failure
```

Copy the `TubeBox.vst3` bundle from `build/TubeBox_artefacts/Release/VST3/` to a VST3 folder scanned by your host. Keep one installed copy. The plugin reports 80 samples of latency at 1×, 2× and 4×.

## Development

- [DSP.h](Source/DSP.h) implements the two waveshapers, filtering, oversampling and saturation measurements. [Data.h](Source/Data.h) stores the curve and filter tables.
- [TubeBox.cpp](Source/TubeBox.cpp) handles host parameters, saved state, smoothing and gain compensation. [Panel.h](Source/Panel.h) implements the editor.
- [calibrate.py](Source/calibrate.py) regenerates the included Auto Gain table in `Source/FixedGain.h` using Python and NumPy. Normal builds use the checked-in table.
- [AutoGainTests.cpp](Tests/AutoGainTests.cpp) compares block-settled gain with sample-wise gain exactly and checks that changing controls are never cached. It can be built independently of JUCE: `g++ -std=c++17 -O3 Tests/AutoGainTests.cpp -o /tmp/TubeBoxAutoGainTests && /tmp/TubeBoxAutoGainTests` (Linux).
- [PanelTests.cpp](Tests/PanelTests.cpp) exercises control resets, linking and meter behaviour in an offscreen editor.
- [compare.py](Tests/compare.py) compares two VST3 builds with Python, NumPy and Pedalboard. Run `python Tests/compare.py <reference.vst3> <candidate.vst3>` to check state transfer, 72 mono and stereo renders across six sample rates, and bypass.
