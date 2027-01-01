// Nephrite - from the 2016 Green Pony kit schematic by Build Your Own Clone, using its part numbers. Effect-on signal path.
#pragma once
#include "../Pedal.h"
inline void buildNephrite(Circuit& c) {
    using namespace parts;
    const double Vp = 9, Vn = -8.6;                         // the 7660S charge pump makes the negative rail
    c.V("9V", 9); c.R("9V", "Vb", 10e3); c.R("Vb", "0", 10e3); c.C("Vb", "0", 10e-6);      // R20 R21 C16
    // JFET input buffer
    c.R("in", "r1", 10e3); c.C("r1", "gate", 100e-9); c.R("gate", "Vb", 1e6);               // R1 C1 R2
    c.njf("9V", "gate", "src", J2SK246); c.R("src", "0", 10e3); c.C("src", "w", 1e-6);      // Q1 R3 C2
    // One half of the dual Drive pot shares the signal between the clipping stage and the clean path
    c.pot("cl", "w", "dr", 250e3, Taper::Lin, Drive); c.R("cl", "0", 100e3);                // VR1a R5
    c.R("dr", "p", 560); c.R("p", "0", 62e3);                                               // R6 R7
    c.R("cl", "c7", 7.5e3); c.C("c7", "0", 4.7e-9); c.C("c7", "c8", 220e-9); c.R("c8", "sum", 20e3);                // R4 C7 C8 R9
    // Clipping stage, with the other half of the Drive pot and both toggles
    c.opamp("p", "m", "o1", JRC4558, Vp, Vn); c.pot("m", "o1", "o1", 250e3, Taper::Lin, Drive); c.C("m", "o1", 100e-12);      // IC1a VR1b C3
    c.R("m", "k", 2.2e3); c.C("k", "0", 47e-9);                                             // R8 C4
    c.switchedC("k", "0", 47e-9, Switch1, 0, 3); c.switchedC("k", "0", 330e-9, Switch1, 2, 3);                      // SW2: C5 (normal), neither (thin), C6 (fat)
    c.diodes("m", "o1", D1N4148, 2, 1, Switch2, 0, 3); c.diodes("m", "o1", DLED, 1, 1, Switch2, 2, 3);              // SW1: D2 D3 D4 (silicon), none, D5 D6 (LED)
    c.R("o1", "c9", 1e3); c.C("c9", "0", 10e-9); c.R("c9", "sum", 56e3);                    // R10 C9 R11
    // Mixer
    c.opamp("0", "sum", "o2", JRC4558, Vp, Vn); c.R("sum", "o2", 56e3); c.C("sum", "o2", 10e-12);                   // IC2b R12 C10
    // Active tone control
    c.R("o2", "tp", 1e3); c.pot("tp", "tw", "tm", 25e3, Taper::Lin, Tone); c.R("tw", "t11", 220); c.C("t11", "0", 220e-9);    // R13 VR2 R14 C11
    c.opamp("tp", "tm", "o3", JRC4558, Vp, Vn); c.R("tm", "o3", 1e3);                       // IC2a R15
    // Volume, inside the gain of the output stage
    c.C("o3", "c12", 10e-6); c.R("c12", "vw", 47e3); c.pot("0", "vw", "v3", 100e3, Taper::Log, Volume);             // C12 R16 VR3
    c.opamp("0", "v3", "o4", JRC4558, Vp, Vn); c.R("v3", "o4", 100e3); c.C("v3", "o4", 20e-12);                     // IC1b R17 C13
    c.C("o4", "c14", 1e-6); c.R("c14", "0", 100e3); c.R("c14", "out", 1e3);                 // C14 R18 R19
}
inline const PedalDef Nephrite = { "Nephrite", "JRC4558 x2, 2SK246, clean blend, +9 / -8.6 V rails",
    {{Drive, "DRIVE"}, {Tone, "TONE"}, {Volume, "VOLUME"}, {Switch1, "BODY", {"NORMAL", "THIN", "FAT"}}, {Switch2, "CLIPPING", {"SILICON", "NONE", "LED"}}}, 1.081, buildNephrite };
