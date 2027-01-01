// Pedals.h - the pedals in the drop-down. To add one: write dsp/pedals/YourPedal.h, include it here, append it to the list.
// Append only: a session stores the position in this list, so do not reorder or remove entries.
#pragma once
#include "Pedal.h"
#include "pedals/HighRollerOD.h"
#include "pedals/OD79.h"
#include "pedals/InfinityDrive.h"
#include "pedals/Klone.h"
#include "pedals/DaisyDrive.h"
#include "pedals/CyanScreamer.h"
#include "pedals/Nephrite.h"
#include "pedals/Euphony.h"

inline const PedalDef* const kPedals[] = {
    &HighRollerOD, &OD79, &InfinityDrive, &Klone, &DaisyDrive, &CyanScreamer, &Nephrite, &Euphony,
};
constexpr int kNumPedals = (int)(sizeof kPedals / sizeof *kPedals);
constexpr int kMaxPedals = 32;                              // size of the host's model parameter; leaves room without shifting automation
static_assert(kNumPedals <= kMaxPedals, "raise kMaxPedals");
constexpr double kAmpInput = 1e6;                           // every pedal drives a 1 M input, like the front of an amp
