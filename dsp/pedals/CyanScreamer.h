// Cyan Screamer - from the PCBWay schematic.
#pragma once
#include "../Pedal.h"
inline void buildCyanScreamer(Circuit& c) {
    using namespace parts;
    c.V("9V", 9); c.R("9V", "V+", 47); c.load("V+", .003); c.C("V+", "0", 100e-6);
    c.R("V+", "Vb", 47e3); c.R("Vb", "0", 47e3); c.C("Vb", "0", 100e-6);
    c.R("in", "0", 2.2e6); c.C("in", "p3", 10e-9); c.R("p3", "Vb", 1e6);
    // First stage: the Drive pot raises this gain and at the same time feeds the next stage harder
    c.opamp("p3", "p2", "p1", TL072, 8.86);
    c.C("Vb", "g1", 10e-9); c.R("g1", "p2", 4.7e3); c.C("g1", "g2", 10e-9); c.R("g2", "p2", 3.3e3);
    c.C("p2", "p1", 47e-12); c.pot("p2", "p1", "drv3", 100e3, Taper::Lin, Drive);
    // Clipping stage
    c.C("drv3", "h1", 100e-9); c.R("h1", "p6", 10e3);
    c.opamp("Vb", "p6", "p7", TL072, 8.86); c.R("p6", "p7", 220e3);
    c.R("p6", "k", 6.8e3); c.diodes("k", "p7", D1N914, 2, 2);
    // Passive tone and volume
    c.R("p7", "tone3", 1e3); c.pot("tone1", "tw", "tone3", 25e3, Taper::Lin, Tone); c.C("tone1", "Vb", 10e-9);
    c.R("tw", "vol3", 6.8e3); c.C("vol3", "Vb", 10e-9); c.pot("Vb", "vw", "vol3", 100e3, Taper::Log, Volume);
    c.C("vw", "out", 100e-9); c.R("out", "0", 1e6);
}
inline const PedalDef CyanScreamer = { "Cyan Screamer", "TL072, 1N914 x4", {{Drive, "DRIVE"}, {Tone, "TONE"}, {Volume, "VOLUME"}}, 4.984, buildCyanScreamer };
