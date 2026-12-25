// Parts.h - the component library shared by all pedals.
#pragma once
#include "Circuit.h"
namespace parts {
// Diodes: SPICE saturation current and emission coefficient
constexpr DiodeModel D1N914 {"1N914",  2.52e-9, 1.752};
constexpr DiodeModel MA150  {"MA150",  2.52e-9, 1.752};     // small-signal silicon, taken as a 1N4148 (the layout suggests it as the substitute)
constexpr DiodeModel D1N34A {"1N34A",  2.0e-7,  1.3};       // germanium, turns on at about 0.3 V
// Op-amps: gain-bandwidth, open-loop gain, how close the output gets to the + and - rails
constexpr OpAmpModel JRC4558 {"JRC4558", 3e6,  1e5, 1.0, 1.0};
constexpr OpAmpModel TL072   {"TL072",   3e6,  2e5, 1.5, 1.5};
constexpr OpAmpModel OPA2134 {"OPA2134", 8e6,  1e6, 1.2, 0.5};
constexpr OpAmpModel LM833   {"LM833",   15e6, 3e5, 1.0, 0.8};
// Transistors
constexpr JfetModel  J2N5457 {"2N5457", 1.125e-3, -1.372, 2.3e-3};
constexpr BjtModel   Q2N3904 {"2N3904", 6.7e-15, 300, 1};
}
