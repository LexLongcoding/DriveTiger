// High Roller OD - traced from its stripboard layout.
#pragma once
#include "../Pedal.h"
inline void buildHighRollerOD(Circuit& c) {
    using namespace parts;
    // Power: 9 V through 10R, bias from an unequal 10K / 12K divider (4.9 V)
    c.V("9V", 9); c.R("9V", "V+", 10); c.load("V+", .008); c.C("V+", "0", 100e-6);
    c.R("V+", "Vb", 10e3); c.R("Vb", "0", 12e3); c.C("Vb", "0", 100e-6);
    // Input
    c.R("in", "0", 1e6); c.C("in", "p3", 47e-9); c.R("p3", "Vb", 1e6);
    // Gain stage: two diodes each way, the Symmetry pot adds resistance to one side or the other
    c.opamp("p3", "p2", "p1", OPA2134, 8.9);
    c.C("p1", "p2", 100e-12);
    c.R("p2", "gain1", 4.7e3); c.pot("gain1", "p1", "p1", 1e6, Taper::Log, Drive);
    c.R("p2", "bass1", 3.3e3); c.C("bass1", "Vb", 22e-9);
    c.pot("bass1", "bass1", "bass3", 50e3, Taper::RevLog, Knob4); c.C("Vb", "bass3", 1e-6);
    c.pot("sym1", "p2", "sym3", 5e3, Taper::Lin, Knob5);
    c.diodes("p1", "sym3", D1N914, 2, 0);                   // D4, D5
    c.diodes("sym1", "p1", D1N914, 2, 0);                   // D3, D2
    // Treble. The layout prints "Treble 2&3" and "Treble 3"; wired so that clockwise is brighter.
    c.R("p1", "treb1", 1.5e3); c.pot("treb1", "treb1", "p5", 50e3, Taper::Lin, Tone); c.C("p5", "Vb", 10e-9);
    // Fixed-gain output stage
    c.opamp("p5", "p6", "p7", OPA2134, 8.9);
    c.R("p7", "p6", 47e3); c.C("p7", "p6", 47e-12); c.R("p6", "g2", 10e3); c.C("g2", "Vb", 1e-6);
    c.C("p7", "vA", 1e-6); c.R("vA", "vol3", 1e3); c.pot("0", "out", "vol3", 50e3, Taper::Log, Volume);
}
inline const PedalDef HighRollerOD = { "High Roller OD", "OPA2134, 1N914 x4", {{Drive, "GAIN"}, {Volume, "VOLUME"}, {Knob4, "BASS"}, {Tone, "TREBLE"}, {Knob5, "SYMMETRY"}}, .445, buildHighRollerOD };
