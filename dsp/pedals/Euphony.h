// Euphony - from a schematic supplied for this plugin, using its part numbers. Effect-on signal path.
#pragma once
#include "../Pedal.h"
inline const DiodeModel BAT41_2N7000 = parts::inSeries("BAT41 + 2N7000 body", parts::BAT41, parts::D2N7000);
inline void buildEuphony(Circuit& c) {
    using namespace parts;
    c.V("9V", 9); c.R("9V", "Vr", 10e3); c.R("Vr", "0", 10e3); c.C("Vr", "0", 47e-6);       // R6 R7 C7
    c.R("in", "0", 2.2e6); c.C("in", "p", 470e-9); c.R("p", "Vr", 470e3);                   // RPD C1 R1
    // Clipping stage. Drive sets the feedback, Voice the resistance to the bass cut
    c.opamp("p", "m", "o1", AD712, 9); c.C("m", "o1", 100e-12);                             // IC1A C2
    c.pot("o1", "dw", "m", 500e3, Taper::Lin, Drive); c.R("dw", "m", 1e3);                  // DRIVE R2
    c.R("m", "v3", 1e3); c.pot("v1", "v1", "v3", 10e3, Taper::Lin, Knob4); c.C("v1", "Vr", 100e-9);                 // R3 VOICE C3
    // Each MOSFET has its gate tied to its drain and only ever conducts from source to drain, where the channel is off
    // and the body diode carries the current. Solving BAT41 + body diode as one part halves the CPU use; the series order of D2, D3 and Q1 makes no difference.
    c.diodes("m", "d3", BAT41_2N7000, 1, 0); c.diodes("d3", "o1", D1N34A, 1, 0);           // D2 Q1, D3
    c.diodes("o1", "m", BAT41_2N7000, 1, 0);                                               // D4 Q2
    // Tone, buffer and volume
    c.R("o1", "t1", 10e3); c.pot("t1", "t1", "t3", 50e3, Taper::Lin, Tone); c.C("t3", "0", 3.3e-9);                 // R4 TONE C4
    c.opamp("t3", "o2", "o2", AD712, 9); c.C("o2", "c5", 470e-9); c.R("c5", "vt", 1e3);     // IC1B C5 R5
    c.pot("0", "out", "vt", 100e3, Taper::Lin, Volume);                                     // VOLUME
}
inline const PedalDef Euphony = { "Euphony", "AD712, 2N7000 x2, BAT41 x2, 1N34A",
    {{Drive, "DRIVE"}, {Tone, "TONE"}, {Volume, "VOLUME"}, {Knob4, "VOICE"}}, 0.268, buildEuphony };
