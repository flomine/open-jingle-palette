// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "audio/Engine.h"

#include <QString>

#include <array>

namespace ojp {

// How the user set up an output of this computer. The palettes only say "output 3": which sound
// card that is changes from one computer to the next.
struct OutputSetup {
    QString name;         // free text; empty: "Output 3"
    QString device;       // empty: not used (main output: the default device of the system)
    int firstChannel = 0; // left channel, from 0; the right one is the next
    bool fallback = true; // without its device, its sounds go to the main output
    double ceilingDb = -0.1; // of its limiter; 0 turns it off
    int volume = 100;     // percent
    int delayMs = 0;      // held back to be heard with the other outputs
};

// The main output, the seven others, and the pre-listen output (Engine::kPreListen).
using OutputSetups = std::array<OutputSetup, Engine::kBuses>;

} // namespace ojp
