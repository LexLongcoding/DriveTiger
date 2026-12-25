// OD - '79 - traced from IvIark's stripboard layout (op-amp input and output buffers).
// A 1u + 100K branch hanging off the input buffer feeds nothing on this board and is left out.
#pragma once
#include "../Pedal.h"
inline void buildOD79(Circuit& c) {
    using namespace parts;
    c.V("9V", 9); c.R("9V", "Vb", 10e3); c.R("Vb", "0", 10e3); c.C("Vb", "0", 10e-6);
    // Input buffer
    c.R("in", "r1", 1e3); c.C("r1", "buf+", 1e-6); c.R("buf+", "Vb", 510e3);
    c.opamp("buf+", "buf", "buf", JRC4558, 9);
    // Clipping stage
    c.C("buf", "p5", 1e-6); c.R("p5", "Vb", 10e3);
    c.opamp("p5", "p6", "p7", JRC4558, 9);
    c.R("p6", "g1", 4.7e3); c.C("g1", "Vb", 47e-9);
    c.C("p7", "p6", 50e-12); c.diodes("p6", "p7", MA150, 1, 1);
    c.R("p7", "od1", 51e3); c.pot("od1", "p6", "p6", 500e3, Taper::Log, Drive);
    // Tone stage
    c.R("p7", "t+", 1e3); c.C("t+", "0", 220e-9); c.R("t+", "Vb", 10e3);
    c.opamp("t+", "t-", "tout", JRC4558, 9); c.R("tout", "t-", 1e3);
    c.pot("t+", "tw", "t-", 20e3, Taper::Log, Tone); c.C("tw", "tg", 220e-9); c.R("tg", "0", 100);
    // Balance (volume) and output buffer
    c.C("tout", "b1", 1e-6); c.R("b1", "bal3", 1e3); c.pot("Vb", "bal2", "bal3", 100e3, Taper::Lin, Volume);
    c.C("bal2", "o+", 1e-6); c.R("o+", "Vb", 100e3);
    c.opamp("o+", "obuf", "obuf", JRC4558, 9);
    c.R("obuf", "o1", 220); c.C("o1", "out", 4.7e-6); c.R("out", "0", 10e3);
}
inline const PedalDef OD79 = { "OD - '79", "JRC4558 x2, MA150 x2", {{Drive, "OVERDRIVE"}, {Tone, "TONE"}, {Volume, "BALANCE"}}, 1.22, buildOD79 };
