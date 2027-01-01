/*
 * Copyright (c) 2026 Rory Walsh
 *
 * This file is part of Cabbage3
 *
 * Cabbage3 is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Cabbage3 is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Cabbage3.  If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once
#undef OK

#include <plugin.h>
#include "CabbageOpcodes.h"

namespace cabbage_opcodes
{
// Shared implementation for the cabbageChanged variants. The output kind
// selects whether outargs[0] receives the changed channel name or its index.
int processCabbageChanged(csnd::Plugin<2, 3>& op, const void* instance, bool returnIndex);

// Per-instance state is stored in a process-wide registry keyed by the
// opcode instance address because Csound allocates opcode instances as raw
// memory without running C++ constructors.
void resetCabbageChangedState(const void* instance);
void releaseCabbageChangedState(const void* instance);
}

// SChanged, kTrig cabbageChanged SChannels[], [kThreshold, [kMode]]
struct CabbageChanged : csnd::Plugin<2, 3>
{
    int init()
    {
        cabbage_opcodes::resetCabbageChangedState(this);
        return IS_OK;
    }
    int kperf() { return cabbage_opcodes::processCabbageChanged(*this, this, false); }
    int deinit()
    {
        cabbage_opcodes::releaseCabbageChangedState(this);
        return IS_OK;
    }
};

// kIndex, kTrig cabbageChanged SChannels[], [kThreshold, [kMode]]
struct CabbageChangedIndex : csnd::Plugin<2, 3>
{
    int init()
    {
        cabbage_opcodes::resetCabbageChangedState(this);
        return IS_OK;
    }
    int kperf() { return cabbage_opcodes::processCabbageChanged(*this, this, true); }
    int deinit()
    {
        cabbage_opcodes::releaseCabbageChangedState(this);
        return IS_OK;
    }
};
