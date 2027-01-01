# Drive Tiger

Eight overdrive pedals in one, each simulated from its circuit. Pick a pedal from the drop-down and the panel shows that pedal's own controls. VST3 plugin, made to sit in front of an amp simulator such as [Teal](https://github.com/LexLongcoding/TealAmp).

![Drive Tiger](docs/img/high-roller-od.jpg)

## Download

Get the latest build from **[Releases](https://github.com/LexLongcoding/DriveTiger/releases/latest)**: Windows, macOS and Linux.
The **[User Manual (PDF)](docs/DriveTiger-User-Manual.pdf)** covers installation, every pedal and settings to try.

## The pedals

| Pedal | Controls | Circuit |
|---|---|---|
| High Roller OD | Gain, Volume, Bass, Treble, Symmetry | OPA2134, two 1N914 each way with adjustable asymmetry |
| OD - '79 | Overdrive, Tone, Balance | JRC4558 x2, one silicon diode each way |
| Infinity Drive | Drive, Tone, Volume | JRC4558, 1N914s two against one, low headroom |
| Klone | Gain, Treble, Output | TL072 x2, 1N34A germanium, clean blend, +16.2 / -8.6 V rails |
| Daisy Drive | Drive, Tone, Volume, Hi Cut switch | LM833N, 1N914 two each way, 2N5457 output stage |
| Cyan Screamer | Drive, Tone, Volume | TL072, 1N914 two each way |
| Nephrite | Drive, Tone, Volume, Body and Clipping toggles | JRC4558 x2, 2SK246 input buffer, clean blend, +9 / -8.6 V rails; 1N4148, LED or no clipping diodes |
| Euphony | Drive, Tone, Volume, Voice | AD712, two 2N7000 as diodes with BAT41 and 1N34A, uneven clipping |

## How it works

- **The whole pedal is one circuit.** `dsp/Circuit.h` reads a netlist (parts and node names) and solves it with nodal analysis, trapezoidal capacitors and a Newton solver for diodes, transistors and op-amp clipping. Stages load each other and pots interact as they do on the board.
- **Checked against ngspice.** `test/validate_spice.py` runs every pedal in both simulators. Over 49 settings, including every toggle position, the worst difference is -52 dB, or about 0.25 %.
- **Checked against the layouts.** `test/validate_layouts.py` rebuilds the three stripboard circuits from hole positions, cuts and links, and confirms the netlists are the same circuits.
- **Low latency.** 0 samples reported. The 4x oversampling filters delay the signal by about 0.08 ms at 48 kHz.
- **Light.** About 4 to 11 % of one core per pedal at 48 kHz on the build server.

1.0 at the plugin input is treated as 1 volt at the guitar jack, as in Teal and Big Puff. The pedals are level-matched with the knobs at noon.

## Adding a pedal

1. Write `dsp/pedals/MyPedal.h`. Name the nodes however you like; `"0"` is ground, `"in"` the guitar and `"out"` the amp.

```cpp
#pragma once
#include "../Pedal.h"
inline void buildMyPedal(Circuit& c) {
    using namespace parts;
    c.V("9V", 9);  c.R("9V", "Vb", 10e3);  c.R("Vb", "0", 10e3);  c.C("Vb", "0", 47e-6);
    c.C("in", "p", 47e-9);  c.R("p", "Vb", 1e6);
    c.opamp("p", "m", "o", TL072, 9);                       // + input, - input, output, model, supply
    c.R("m", "g", 4.7e3);  c.C("g", "Vb", 47e-9);
    c.pot("m", "o", "o", 500e3, Taper::Log, Drive);         // lug 1, wiper, lug 3
    c.diodes("m", "o", D1N914, 1, 1);                       // one each way
    c.C("o", "v", 1e-6);  c.pot("0", "out", "v", 100e3, Taper::Log, Volume);
}
inline const PedalDef MyPedal = { "My Pedal", "TL072, 1N914 x2", {{Drive, "DRIVE"}, {Volume, "VOLUME"}}, 1.0, buildMyPedal };
```

2. In `dsp/Pedals.h`, include it and append `&MyPedal` to the list. Append only: sessions store the position.
3. Build and run `test/engine.cpp levels` to get the loudness-match number that replaces the `1.0`.

The drop-down, the panel and the host's names update themselves. There is room for 32 pedals with up to six knobs and two switches each, and adding one does not change the plugin's parameter list. Parts available: resistors, capacitors, pots, switched capacitors, op-amps, diodes, JFETs and NPN transistors. New part models go in `dsp/Parts.h`.

For a three-way toggle, give the control three position names, bottom to top, and say which position connects a part: `c.switchedC("k", "0", 330e-9, Switch1, 2, 3)` is position 2 of 0 to 2. `dsp/pedals/Nephrite.h` has both kinds, for capacitors and for diodes.

## Building

| System | Command |
|---|---|
| Linux | `make` (needs OpenGL, X11, Xext, Xrandr and Xcursor headers) |
| macOS | `make MACOS_UNIVERSAL=true` |
| Windows, cross-compiled from Linux | `make WINDOWS=true CC=x86_64-w64-mingw32-gcc-posix CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar` |

Results go to `bin/`. The artwork comes from `ui/gen_art.py` (stripe strength is one number at the top) and the manual from `docs/build_manual.py`.

GitHub Actions builds all three systems and runs [pluginval](https://github.com/Tracktion/pluginval). To publish a release, bump `VERSION`, update `docs/RELEASE_NOTES.md` and push to `main`.

## License and credits

The source is under the [MIT license](LICENSE). `dpf/` and the fonts keep their own terms.

- Stripboard layouts: IvIark, [tagboardeffects.blogspot.com](http://tagboardeffects.blogspot.com). Schematics: ElectroSmash, irmcdermott, PCBWay and Build Your Own Clone (Nephrite).
- [DPF](https://github.com/DISTRHO/DPF) and pugl (ISC), NanoVG (zlib). Fonts: Anton and Barlow Condensed (SIL Open Font License).

Drive Tiger is an independent project, not affiliated with or endorsed by any pedal maker.
