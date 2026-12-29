/*
 * Copyright (c) 2024 Rory Walsh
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

#include <fstream>
#include <string>
#include <array>
#include <algorithm>
#include <complex>
#include <cstring>
#include <iostream>
#include "CabbageOpcodes.h"
#include <plugin.h>

struct CabbageSaveState : csnd::InPlug<1>
{
    int init();
    int kperf();
    int writeDataToDisk();
};

struct CabbageSaveStateSelected : csnd::InPlug<2>
{
    int init();
};

struct CabbageLoadState : csnd::InPlug<1>
{
    int init();
    int kperf();
    int readDataFromDisk();
};

// cabbageWriteStateData SJson
// Stores arbitrary JSON data in the plugin's DAW session state.
struct CabbageWriteStateData : csnd::InPlug<1>
{
    int init();
};

// SJson cabbageReadStateData
// Returns the plugin's generic state data as JSON.
struct CabbageReadStateData : csnd::Plugin<1, 0>
{
    int init() { return readStateData(); };
    int kperf() { return readStateData(); };
    int readStateData();
};
