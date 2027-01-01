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

#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

#include <nlohmann/json.hpp>
#include <lattice/LatticeUtils.h>
#include <csound.hpp>

#include "CabbageOpcodeManifest.h"
#include "CabbageGetOpcodes.h"
#include "CabbageChangedOpcodes.h"
#include "CabbageSetOpcodes.h"
#include "CabbageCreateOpcode.h"
#include "CabbageStateOpcodes.h"
#include "CabbageFileOpcodes.h"
#include "CabbageSendMessageOpcode.h"
#include "CabbageGetWidgetIdsOpcodes.h"
#include "CabbageJsonOpcodes.h"
#include "CabbageARAOpcodes.h"

namespace cabbage
{

CabbageTrigStructStatus registerCabbageOpcodes(CSOUND *raw)
{
    CabbageTrigStructStatus trigStructs;
    if (raw == nullptr)
        return trigStructs;

    auto *csndCs = (csnd::Csound *)raw;

    // The order in which these are registered is important!

    // Plugin structs must be registered before any struct-typed opcode entry
    // and before Compile() resolves orchestra types. When unavailable (a
    // Csound older than csound PR #3356) the struct overloads are skipped and
    // only the legacy multi-output forms remain.
    CSOUND *cs = raw;
    lattice::logDebug << "Cabbage: RegisterStruct API present: "
                     << (cs != nullptr && cs->RegisterStruct != nullptr ? "yes" : "no");
    trigStructs = registerCabbageTrigStructs(cs);
    lattice::logDebug << "Cabbage: RegisterStruct CabbageNumTrig: "
                     << (trigStructs.numOk ? "ok" : "FAILED")
                     << ", CabbageStrTrig: " << (trigStructs.strOk ? "ok" : "FAILED");
    if (!trigStructs.numOk || !trigStructs.strOk)
    {
        lattice::logError << "Cabbage: struct trigger outputs partially/fully disabled - "
                            "legacy multi-output forms remain";
        if (cs != nullptr)
            cs->Message(cs, "Cabbage: RegisterStruct unavailable - struct trigger outputs disabled\n");
    }

    csnd::plugin<CabbageSetValue>(csndCs, "cabbageSetValue", "", "Si", csnd::thread::i);
    csnd::plugin<CabbageSetValue>(csndCs, "cabbageSetValue", "", "SkP", csnd::thread::k);
    csnd::plugin<CabbageSetValueString>(csndCs, "cabbageSetValue", "", "SS", csnd::thread::i);
    csnd::plugin<CabbageSetValueString>(csndCs, "cabbageSetValue", "", "kSS", csnd::thread::k);

    csnd::plugin<CabbageSetInitString>(csndCs, "cabbageSet", "", "SW", csnd::thread::i);
    csnd::plugin<CabbageSetPerfString>(csndCs, "cabbageSet", "", "kSSW", csnd::thread::k);

    csnd::plugin<CabbageSetInitMYFLT>(csndCs, "cabbageSet", "", "SSM", csnd::thread::i);
    csnd::plugin<CabbageSetPerfMYFLT>(csndCs, "cabbageSet", "", "kSSM", csnd::thread::k);


    csnd::plugin<CabbageSetInitMYFLTArray>(csndCs, "cabbageSet", "", "SSi[]", csnd::thread::i);
    csnd::plugin<CabbageSetPerfMYFLTArray>(csndCs, "cabbageSet", "", "kSSk[]", csnd::thread::k);
    csnd::plugin<CabbageSetInitStringArray>(csndCs, "cabbageSet", "", "SSS[]", csnd::thread::i);

    csnd::plugin<CabbageGetValue>(csndCs, "cabbageGetValue", "i", "S", csnd::thread::i);
    csnd::plugin<CabbageGetValue>(csndCs, "cabbageGetValue", "k", "S", csnd::thread::ik);
    csnd::plugin<CabbageGetValueString>(csndCs, "cabbageGetValue", "S", "S", csnd::thread::i);
    csnd::plugin<CabbageGetValueWithTrigger>(csndCs, "cabbageGetValue", "kk", "S", csnd::thread::ik);
    csnd::plugin<CabbageGetValueStringWithTrigger>(csndCs, "cabbageGetValue", "Sk", "S", csnd::thread::k);
    if (trigStructs.numOk)
    {
        const int32_t rc = csnd::plugin<CabbageGetValueStruct>(
            csndCs, "cabbageGetValue", ":CabbageNumTrig;", "S", csnd::thread::ik);
        lattice::logDebug << "Cabbage: cabbageGetValue :CabbageNumTrig; registration rc=" << rc;
    }
    if (trigStructs.strOk)
    {
        const int32_t rc = csnd::plugin<CabbageGetValueStringStruct>(
            csndCs, "cabbageGetValue", ":CabbageStrTrig;", "S", csnd::thread::k);
        lattice::logDebug << "Cabbage: cabbageGetValue :CabbageStrTrig; registration rc=" << rc;
    }

    csnd::plugin<CabbageGetStringArray>(csndCs, "cabbageGet", "S[]", "SS", csnd::thread::i);
    csnd::plugin<CabbageGetMYFLT>(csndCs, "cabbageGet", "k", "SW", csnd::thread::ik);
    csnd::plugin<CabbageGetMYFLT>(csndCs, "cabbageGet", "i", "SS", csnd::thread::i);
    csnd::plugin<CabbageGetString>(csndCs, "cabbageGet", "S", "SS", csnd::thread::i);

    csnd::plugin<CabbageGetStringWithTrigger>(csndCs, "cabbageGet", "Sk", "SS", csnd::thread::k);
    if (trigStructs.strOk)
    {
        const int32_t rc = csnd::plugin<CabbageGetStringStruct>(
            csndCs, "cabbageGet", ":CabbageStrTrig;", "SS", csnd::thread::k);
        lattice::logDebug << "Cabbage: cabbageGet :CabbageStrTrig; registration rc=" << rc;
    }

    csnd::plugin<CabbageWidgetHasKey>(csndCs, "cabbageHasKey", "i", "SS", csnd::thread::i);
    csnd::plugin<CabbageWidgetHasKey>(csndCs, "cabbageHasKey", "k", "SW", csnd::thread::ik);

    csnd::plugin<CabbageChanged>(csndCs, "cabbageChanged", "Sk", "S[]", csnd::thread::ik);
    csnd::plugin<CabbageChanged>(csndCs, "cabbageChanged", "Sk", "S[]k", csnd::thread::ik);
    csnd::plugin<CabbageChanged>(csndCs, "cabbageChanged", "Sk", "S[]kk", csnd::thread::ik);
    csnd::plugin<CabbageChangedIndex>(csndCs, "cabbageChanged", "kk", "S[]", csnd::thread::ik);
    csnd::plugin<CabbageChangedIndex>(csndCs, "cabbageChanged", "kk", "S[]k", csnd::thread::ik);
    csnd::plugin<CabbageChangedIndex>(csndCs, "cabbageChanged", "kk", "S[]kk", csnd::thread::ik);

    csnd::plugin<CabbageJsonGetString>(csndCs, "cabbageJsonGet", "S", "SS", csnd::thread::i);
    csnd::plugin<CabbageJsonGetString>(csndCs, "cabbageJsonGet", "S", "SS", csnd::thread::k);
    csnd::plugin<CabbageJsonGetStringWithTrigger>(csndCs, "cabbageJsonGet", "Sk", "SS", csnd::thread::k);
    if (trigStructs.strOk)
    {
        const int32_t rc = csnd::plugin<CabbageJsonGetStringStruct>(
            csndCs, "cabbageJsonGet", ":CabbageStrTrig;", "SS", csnd::thread::k);
        lattice::logDebug << "Cabbage: cabbageJsonGet :CabbageStrTrig; registration rc=" << rc;
    }
    csnd::plugin<CabbageJsonGetNumber>(csndCs, "cabbageJsonGet", "i", "SS", csnd::thread::i);
    csnd::plugin<CabbageJsonGetNumber>(csndCs, "cabbageJsonGet", "k", "SS", csnd::thread::ik);
    csnd::plugin<CabbageJsonGetStringArray>(csndCs, "cabbageJsonGet", "S[]", "SS", csnd::thread::i);
    csnd::plugin<CabbageJsonGetNumberArray>(csndCs, "cabbageJsonGet", "k[]", "SS", csnd::thread::i);
    csnd::plugin<CabbageJsonHas>(csndCs, "cabbageJsonHas", "i", "SS", csnd::thread::i);
    csnd::plugin<CabbageJsonHas>(csndCs, "cabbageJsonHas", "k", "SS", csnd::thread::ik);
    csnd::plugin<CabbageJsonLen>(csndCs, "cabbageJsonLen", "i", "SS", csnd::thread::i);
    csnd::plugin<CabbageJsonLen>(csndCs, "cabbageJsonLen", "k", "SS", csnd::thread::ik);
    csnd::plugin<CabbageJsonType>(csndCs, "cabbageJsonType", "S", "SS", csnd::thread::i);
    csnd::plugin<CabbageJsonType>(csndCs, "cabbageJsonType", "S", "SS", csnd::thread::k);
    csnd::plugin<CabbageJsonSetString>(csndCs, "cabbageJsonSet", "S", "SSS", csnd::thread::i);
    csnd::plugin<CabbageJsonSetString>(csndCs, "cabbageJsonSet", "S", "SSS", csnd::thread::k);
    csnd::plugin<CabbageJsonSetNumber>(csndCs, "cabbageJsonSet", "S", "SSM", csnd::thread::i);
    csnd::plugin<CabbageJsonSetNumber>(csndCs, "cabbageJsonSet", "S", "SSM", csnd::thread::k);

    csnd::plugin<CabbageCreate>(csndCs, "cabbageCreate", "", "S", csnd::thread::i);
    csnd::plugin<CabbageDump>(csndCs, "cabbageDump", "", "So", csnd::thread::i);
    csnd::plugin<CabbageDumpWithTrigger>(csndCs, "cabbageDump", "", "kSo", csnd::thread::ik);

    csnd::plugin<CabbageSaveState>(csndCs, "cabbageSaveState", "", "S", csnd::thread::i);
    csnd::plugin<CabbageSaveStateSelected>(csndCs, "cabbageSaveState", "", "SS[]", csnd::thread::i);
    csnd::plugin<CabbageLoadState>(csndCs, "cabbageLoadState", "", "S", csnd::thread::i);
    csnd::plugin<CabbageWriteStateData>(csndCs, "cabbageWriteStateData", "", "S", csnd::thread::i);
    csnd::plugin<CabbageReadStateData>(csndCs, "cabbageReadStateData", "S", "", csnd::thread::i);
    csnd::plugin<CabbageReadStateData>(csndCs, "cabbageReadStateData", "S", "", csnd::thread::k);

    csnd::plugin<CabbageSendMessage>(csndCs, "cabbageSendMessage", "", "S", csnd::thread::i);
    csnd::plugin<CabbageSendMessage>(csndCs, "cabbageSendMessage", "", "kS", csnd::thread::k);


    csnd::plugin<CabbageGetFiles>(csndCs, "cabbageGetFiles", "S[]", "SS", csnd::thread::i);
    csnd::plugin<CabbageCreateFileName>(csndCs, "cabbageCreateFileName", "S", "SS", csnd::thread::i);
    csnd::plugin<CabbageJoinPath>(csndCs, "cabbageJoinPath", "S", "SW", csnd::thread::i);

    csnd::plugin<CabbageGetWidgetIds>(csndCs, "cabbageGetWidgetIds", "S[]", "", csnd::thread::i);
    csnd::plugin<CabbageGetWidgetIdsFiltered>(csndCs, "cabbageGetWidgetIds", "S[]", "SS", csnd::thread::i);
    csnd::plugin<CabbageGetWidget>(csndCs, "cabbageGetWidget", "S", "S", csnd::thread::i);

#if LATTICE_HAS_ARA || defined(CabbageApp)
    csnd::plugin<CabbageAraGetNum>(csndCs, "cabbageAraGet", "i", "S", csnd::thread::i);
    csnd::plugin<CabbageAraGetNum>(csndCs, "cabbageAraGet", "i", "Si", csnd::thread::i);
    csnd::plugin<CabbageAraGetNum>(csndCs, "cabbageAraGet", "k", "S", csnd::thread::k);
    csnd::plugin<CabbageAraGetNum>(csndCs, "cabbageAraGet", "k", "Sk", csnd::thread::k);
    csnd::plugin<CabbageAraGetString>(csndCs, "cabbageAraGet", "S", "S", csnd::thread::i);
    csnd::plugin<CabbageAraGetString>(csndCs, "cabbageAraGet", "S", "Si", csnd::thread::i);
    csnd::plugin<CabbageAraGetUpdate>(csndCs, "cabbageAraGetUpdate", "k", "", csnd::thread::ik);

    csnd::plugin<CabbageAraGetUpdateEvent>(csndCs, "cabbageAraGetUpdateEvent", "Sk", "", csnd::thread::ik);
    if (trigStructs.strOk)
    {
        const int32_t rc = csnd::plugin<CabbageAraGetUpdateEventStruct>(
            csndCs, "cabbageAraGetUpdateEvent", ":CabbageStrTrig;", "", csnd::thread::ik);
        lattice::logDebug << "Cabbage: cabbageAraGetUpdateEvent :CabbageStrTrig; registration rc=" << rc;
    }
    csnd::plugin<CabbageAraGetSourceSamplesAudio>(csndCs, "cabbageAraGetSourceSamples", "a", "aii", csnd::thread::ia);
    csnd::plugin<CabbageAraGetSourceSamplesK>(csndCs, "cabbageAraGetSourceSamples", "k", "kii", csnd::thread::k);
    csnd::plugin<CabbageAraGetSourceSamplesArray>(csndCs, "cabbageAraGetSourceSamples", "k[]", "iiii", csnd::thread::i);
    csnd::plugin<CabbageAraGetSourceSamplesIArray>(csndCs, "cabbageAraGetSourceSamples", "i[]", "iiii", csnd::thread::i);
    csnd::plugin<CabbageAraGetStateJson>(csndCs, "cabbageAraGetStateJson", "S", "ko", csnd::thread::k);
    csnd::plugin<CabbageAraDump>(csndCs, "cabbageAraDump", "", "", csnd::thread::i);
    csnd::plugin<CabbageAraDump>(csndCs, "cabbageAraDump", "", "k", csnd::thread::k);
#endif

    return trigStructs;
}

namespace
{

nlohmann::json structToJson(const char *name, const CSOUND_STRUCT_MEMBER *members, int memberCount)
{
    nlohmann::json description;
    description["name"] = name;
    description["members"] = nlohmann::json::array();
    for (int i = 0; i < memberCount; ++i)
        description["members"].push_back(nlohmann::json::array({members[i].name, members[i].type}));
    return description;
}

} // namespace

std::string buildCabbageOpcodeManifestJson()
{
    nlohmann::json manifest;
    manifest["schemaVersion"] = 1;
#ifdef CABBAGE_VERSION
    manifest["version"] = CABBAGE_VERSION;
#else
    manifest["version"] = "unknown";
#endif
#ifdef CABBAGE_GIT_COMMIT
    manifest["gitCommit"] = CABBAGE_GIT_COMMIT;
#else
    manifest["gitCommit"] = "unknown";
#endif
#ifdef CABBAGE_BUILD_DATE
    manifest["buildDate"] = CABBAGE_BUILD_DATE;
#else
    manifest["buildDate"] = "unknown";
#endif
    manifest["opcodes"] = nlohmann::json::array();
    manifest["structs"] = nlohmann::json::array();

    // Register into a throwaway Csound instance so the manifest describes the
    // same set of opcodes the binary exposes at runtime, including overloads
    // and build-specific (ARA/Pro) entries.
    Csound cs;
    // Keep Csound's banner/stats out of the JSON stream.
    cs.CreateMessageBuffer(0);
    CSOUND *raw = cs.GetCsound();
    if (raw == nullptr)
        return manifest.dump(2) + "\n";

    const CabbageTrigStructStatus trigStructs = registerCabbageOpcodes(raw);

    opcodeListEntry *opcodes = nullptr;
    const int32_t count = csoundNewOpcodeList(raw, &opcodes);
    if (count > 0 && opcodes != nullptr)
    {
        for (int32_t i = 0; i < count; ++i)
        {
            const char *name = opcodes[i].opname;
            if (name == nullptr || std::strncmp(name, "cabbage", 7) != 0)
                continue;

            manifest["opcodes"].push_back({
                {"name", name},
                {"outypes", opcodes[i].outypes != nullptr ? opcodes[i].outypes : ""},
                {"intypes", opcodes[i].intypes != nullptr ? opcodes[i].intypes : ""},
            });
        }
        csoundDisposeOpcodeList(raw, opcodes);
    }

    if (trigStructs.numOk)
        manifest["structs"].push_back(
            structToJson("CabbageNumTrig", cabbageNumTrigMembers(), cabbageNumTrigMemberCount));

    if (trigStructs.strOk)
        manifest["structs"].push_back(
            structToJson("CabbageStrTrig", cabbageStrTrigMembers(), cabbageStrTrigMemberCount));

    return manifest.dump(2) + "\n";
}

bool writeCabbageOpcodeManifest(const std::string &outputPath)
{
    const std::string manifest = buildCabbageOpcodeManifestJson();

    if (outputPath.empty())
    {
        std::cout << manifest << std::flush;
        return std::cout.good();
    }

    std::ofstream output(outputPath, std::ios::binary | std::ios::trunc);
    if (!output)
    {
        std::cerr << "CabbageApp: could not write opcode manifest to " << outputPath << std::endl;
        return false;
    }

    output << manifest;
    return output.good();
}

} // namespace cabbage
