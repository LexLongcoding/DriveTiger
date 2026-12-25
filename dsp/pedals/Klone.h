// Klone - from the ElectroSmash schematic, using its part numbers. Effect-on signal path.
#pragma once
#include "../Pedal.h"
inline void buildKlone(Circuit& c) {
    using namespace parts;
    const double Vp = 16.2, Vn = -8.6;                      // charge-pump rails for U2
    c.V("9V", 9); c.R("9V", "Vb", 27e3); c.R("Vb", "0", 27e3); c.C("Vb", "0", 47e-6);       // R29 R30 C18
    // Input buffer
    c.R("in", "n1", 10e3); c.C("n1", "u1a+", 100e-9); c.R("u1a+", "Vb", 1e6);               // R1 C1 R2
    c.opamp("u1a+", "A", "A", TL072, 9);
    // Drive path with half of the dual gain pot
    c.C("A", "B", 100e-9); c.R("B", "D", 10e3); c.C("B", "D", 68e-9);                       // C3 R6 C5
    c.pot("D", "Vb", "ga", 100e3, Taper::Lin, Drive); c.R("ga", "E", 2e3);                  // RV-GAIN_a R10
    c.R("E", "u1b-", 15e3); c.C("E", "u1b-", 82e-9);                                        // R11 C7
    c.R("u1b-", "u1b", 422e3); c.C("u1b-", "u1b", 390e-12);                                 // R12 C8
    c.opamp("D", "u1b-", "u1b", TL072, 9);
    c.C("u1b", "k1", 1e-6); c.R("k1", "clip", 1e3); c.diodes("clip", "0", D1N34A, 1, 1);    // C9 R13 D2 D3
    c.C("clip", "F", 1e-6); c.R("F", "sum", 47e3);                                          // C10 R16
    // Clean blends: bass path, and the full-range path faded by the other half of the gain pot
    c.R("B", "H", 1.5e3); c.C("H", "0", 1e-6); c.R("H", "sum", 15e3);                       // R7 C16 R19
    c.R("A", "J", 5.1e3); c.C("A", "J", 68e-9); c.R("J", "Vb", 1.5e3);                      // R5 C4 R8
    c.C("J", "j9", 390e-9); c.R("j9", "Vb", 1e3);                                           // C6 R9
    c.pot("J", "gb", "Vb", 100e3, Taper::Lin, Drive);                                       // RV-GAIN_b
    c.C("F", "f11", 2.2e-9); c.R("f11", "gb", 22e3);                                        // C11 R15
    c.R("sum", "gb", 27e3); c.C("sum", "f12", 27e-9); c.R("f12", "gb", 12e3);               // R17 C12 R18
    // Summing amp
    c.opamp("Vb", "sum", "u2a", TL072, Vp, Vn); c.R("sum", "u2a", 392e3); c.C("sum", "u2a", 820e-12);  // R20 C13
    // Active treble shelf
    c.R("u2a", "u2b-", 100e3); c.R("u2b-", "u2b", 100e3); c.opamp("Vb", "u2b-", "u2b", TL072, Vp, Vn); // R22 R24
    c.R("u2a", "tr1", 1.8e3); c.R("tr3", "u2b", 4.7e3); c.pot("tr3", "trw", "tr1", 10e3, Taper::Lin, Tone); c.C("trw", "u2b-", 3.9e-9); // R21 R23 RV2 C14
    // Output level, with the buffered bypass line still tied to the output through 68K
    c.C("u2b", "o1", 4.7e-6); c.R("o1", "lev", 560); c.pot("0", "out", "lev", 10e3, Taper::Lin, Volume);  // C15 R25 RV3
    c.C("A", "bp", 4.7e-6); c.R("bp", "0", 100e3); c.R("bp", "bp2", 560); c.R("bp2", "out", 68e3);        // C2 R3 R4 R243
    c.R("out", "0", 100e3);                                                                 // R28
}
inline const PedalDef Klone = { "Klone", "TL072 x2, 1N34A x2, +16.2 / -8.6 V rails", {{Drive, "GAIN"}, {Tone, "TREBLE"}, {Volume, "OUTPUT"}}, .225, buildKlone };
