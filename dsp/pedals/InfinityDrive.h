// Infinity Drive - traced from IvIark's stripboard layout.
#pragma once
#include "../Pedal.h"
inline void buildInfinityDrive(Circuit& c) {
    using namespace parts;
    // Power: 390R in series with the supply drops it to about 7.7 V, which lowers the headroom
    c.V("9V", 9); c.R("9V", "V+", 390); c.load("V+", .003); c.C("V+", "0", 47e-6);
    c.R("V+", "Vb", 10e3); c.R("Vb", "0", 10e3); c.C("Vb", "0", 47e-6);
    // Input
    c.R("in", "0", 1e6); c.C("in", "p3", 55e-9); c.R("p3", "Vb", 1e6);
    // Clipping stage: two diodes one way, one the other
    c.opamp("p3", "p2", "p1", JRC4558, 7.7);
    c.R("p2", "g1", 1e3); c.C("g1", "Vb", 220e-9);
    c.R("p2", "d2", 10e3); c.pot("p1", "d2", "d2", 100e3, Taper::Lin, Drive);
    c.diodes("p2", "p1", D1N914, 2, 1);
    // Tone stage
    c.R("p1", "p5", 1e3); c.C("p5", "0", 150e-9);
    c.opamp("p5", "p6", "p7", JRC4558, 7.7); c.R("p7", "p6", 1e3);
    c.pot("p5", "tw", "p6", 5e3, Taper::Lin, Tone); c.C("tw", "tg", 150e-9); c.R("tg", "0", 470);
    // Volume
    c.C("p7", "vol3", 22e-6); c.pot("0", "out", "vol3", 100e3, Taper::Lin, Volume);
}
inline const PedalDef InfinityDrive = { "Infinity Drive", "JRC4558, 1N914 x3", {{Drive, "DRIVE"}, {Tone, "TONE"}, {Volume, "VOLUME"}}, .348, buildInfinityDrive };
