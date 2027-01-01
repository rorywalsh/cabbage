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

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include "../src/opcodes/CabbageOpcodeManifest.h"

TEST_CASE("Opcode manifest reflects the registered Cabbage opcodes", "[opcodes]")
{
    const std::string manifestText = cabbage::buildCabbageOpcodeManifestJson();
    REQUIRE_FALSE(manifestText.empty());

    nlohmann::json manifest;
    REQUIRE_NOTHROW(manifest = nlohmann::json::parse(manifestText));

    REQUIRE(manifest["schemaVersion"] == 1);
    REQUIRE(manifest["version"].is_string());
    REQUIRE(manifest["gitCommit"].is_string());
    REQUIRE(manifest["buildDate"].is_string());
    REQUIRE(manifest["opcodes"].is_array());
    REQUIRE_FALSE(manifest["opcodes"].empty());

    bool foundKRate = false;
    bool foundIRate = false;
    bool foundChangedName = false;
    bool foundChangedIndex = false;
    bool foundChangedThreshold = false;
    for (const auto &opcode : manifest["opcodes"])
    {
        REQUIRE(opcode["name"].is_string());
        REQUIRE(opcode["outypes"].is_string());
        REQUIRE(opcode["intypes"].is_string());

        if (opcode["name"] == "cabbageGetValue" && opcode["outypes"] == "k" && opcode["intypes"] == "S")
            foundKRate = true;
        if (opcode["name"] == "cabbageGetValue" && opcode["outypes"] == "i" && opcode["intypes"] == "S")
            foundIRate = true;
        if (opcode["name"] == "cabbageChanged" && opcode["outypes"] == "Sk" && opcode["intypes"] == "S[]")
            foundChangedName = true;
        if (opcode["name"] == "cabbageChanged" && opcode["outypes"] == "kk" && opcode["intypes"] == "S[]")
            foundChangedIndex = true;
        if (opcode["name"] == "cabbageChanged" && opcode["outypes"] == "kk" && opcode["intypes"] == "S[]kk")
            foundChangedThreshold = true;
    }

    REQUIRE(foundKRate);
    REQUIRE(foundIRate);
    REQUIRE(foundChangedName);
    REQUIRE(foundChangedIndex);
    REQUIRE(foundChangedThreshold);

    REQUIRE(manifest["structs"].is_array());
    for (const auto &structDef : manifest["structs"])
    {
        REQUIRE(structDef["name"].is_string());
        REQUIRE(structDef["members"].is_array());
        for (const auto &member : structDef["members"])
        {
            REQUIRE(member.is_array());
            REQUIRE(member.size() == 2);
            REQUIRE(member[0].is_string());
            REQUIRE(member[1].is_string());
        }
    }
}
