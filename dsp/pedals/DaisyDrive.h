// Daisy Drive - from irmcdermott's 2013 trace, using its part numbers.
#pragma once
#include "../Pedal.h"
inline void buildDaisyDrive(Circuit& c) {
    using namespace parts;
    c.V("9V", 9); c.R("9V", "Vb", 47e3); c.R("Vb", "0", 47e3); c.C("9V", "Vb", 100e-6); c.C("Vb", "0", 100e-6);   // R1 R2 C101 C3
    c.R("in", "0", 2.2e6); c.C("in", "p3", 47e-9); c.R("p3", "Vb", 1e6);                    // R3 C4 R4
    // First stage: the Drive pot raises this gain and at the same time feeds the next stage harder
    c.opamp("p3", "p2", "p1", LM833, 9);
    c.C("Vb", "g1", 10e-9); c.R("g1", "p2", 4.7e3); c.C("g1", "g2", 10e-9); c.R("g2", "p2", 3.3e3);               // C6 R6 C5 R5
    c.C("p2", "p1", 47e-12); c.pot("p2", "p1", "drv3", 100e3, Taper::Lin, Drive);           // C7 DRIVE
    // Clipping stage
    c.C("drv3", "h1", 100e-9); c.R("h1", "p6", 10e3);                                       // C8 R8
    c.opamp("Vb", "p6", "p7", LM833, 9); c.R("p6", "p7", 220e3);                            // R9
    c.R("p6", "k", 6.8e3); c.diodes("k", "p7", D1N914, 2, 2);                               // R10 D3-D6
    c.switchedC("p6", "p7", 470e-12, Switch1);                                              // C10 SW1
    // Tone
    c.R("p7", "tone3", 1e3); c.pot("tone1", "tw", "tone3", 25e3, Taper::Lin, Tone); c.C("tone1", "Vb", 10e-9);    // R11 TONE C11
    c.R("tw", "n", 6.8e3); c.R("n", "Vb", 100e3); c.C("n", "Vb", 10e-9);                    // R13 R14 C12
    // JFET output stage
    c.C("n", "q1", 100e-9); c.R("q1", "gate", 68e3); c.R("gate", "0", 1e6);                 // C13 R15 R102
    c.njf("drain", "gate", "src", J2N5457); c.R("9V", "drain", 22e3); c.R("src", "0", 12e3);                      // Q1 R16 R17
    c.R("src", "s2", 12e3); c.C("s2", "0", 10e-6);                                          // R18 C14
    c.C("drain", "vol3", 2.2e-6); c.pot("0", "out", "vol3", 100e3, Taper::Log, Volume);     // C15 VOL
}
inline const PedalDef DaisyDrive = { "Daisy Drive", "LM833N, 1N914 x4, 2N5457", {{Drive, "DRIVE"}, {Tone, "TONE"}, {Volume, "VOLUME"}, {Switch1, "HI CUT"}}, 2.235, buildDaisyDrive };
