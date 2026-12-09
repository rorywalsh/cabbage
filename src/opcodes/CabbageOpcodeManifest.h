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

#include <string>

#include "CabbageTrigStructs.h"

namespace cabbage
{

// Registers every Cabbage opcode (and the trigger struct types) on a Csound
// instance. This is the single source of truth for both the engine and the
// machine-readable opcode manifest.
CabbageTrigStructStatus registerCabbageOpcodes(CSOUND *cs);

// Serialises the opcodes that Csound actually registered to the JSON format
// consumed by editor tooling (csound-lsp / vscabbage). The returned string is
// pretty-printed with a trailing newline.
std::string buildCabbageOpcodeManifestJson();

// Writes buildCabbageOpcodeManifestJson() to outputPath. An empty path writes
// to stdout. Returns false if the manifest could not be written.
bool writeCabbageOpcodeManifest(const std::string &outputPath);

} // namespace cabbage
