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

#include "Cabbage.h"
#include "CabbageSetOpcodes.h"
#include "CabbageStateOpcodes.h"
#include "../CabbageParser.h"
#include "CabbageUtils.h"
#include "../CabbageProcessor.h"

#include <cstring>

namespace
{
std::string safeStateString(const STRINGDAT &strData)
{
    if (strData.data == nullptr || strData.size <= 0)
        return {};
    const size_t maxLen = static_cast<size_t>(strData.size) + 1;
    const size_t len = strnlen(strData.data, maxLen);
    return std::string(strData.data, len);
}
}

//=====================================================================================
int CabbageSaveState::init()
{
    return writeDataToDisk();
}

int CabbageSaveState::kperf()
{
    return writeDataToDisk();
};

int CabbageSaveState::writeDataToDisk()
{
    const std::string stateFile = args.str_data(0).data;
    auto *hostData = static_cast<cabbage::Engine *>(csound->host_data());

    std::thread([hostData, stateFile]() {
        // Preset files use persistence.preset.
        nlohmann::json stateJson = hostData->saveWidgetChannelData({}, true, true);
        cabbage::File::writeToFile(stateFile, stateJson.dump(4));
        lattice::logDebug << "Widget channel data saved to: " << stateFile;
    }).detach();

    return IS_OK;
}


//=====================================================================================
int CabbageSaveStateSelected::init()
{
    const std::string stateFile = args.str_data(0).data;
    auto *hostData = static_cast<cabbage::Engine *>(csound->host_data());

    // Extract widget IDs from the string array argument (those that get full JSON stored)
    std::unordered_set<std::string> fullJsonIds;
    csnd::Vector<STRINGDAT>& idArray = args.template vector_data<STRINGDAT>(1);
    for (size_t i = 0; i < idArray.len(); ++i)
    {
        if (idArray[i].data != nullptr && idArray[i].data[0] != '\0')
            fullJsonIds.insert(std::string(idArray[i].data));
    }

    std::thread([hostData, stateFile, fullJsonIds]() {
        // Preset files use persistence.preset.
        nlohmann::json stateJson = hostData->saveWidgetChannelData(fullJsonIds, false, true);
        cabbage::File::writeToFile(stateFile, stateJson.dump(4));
        lattice::logDebug << "Widget state saved to: " << stateFile;
    }).detach();

    return IS_OK;
}

//=====================================================================================
int CabbageLoadState::init()
{
    return readDataFromDisk();
}

int CabbageLoadState::kperf()
{
    return readDataFromDisk();
};

int CabbageLoadState::readDataFromDisk()
{
    const std::string stateFile = args.str_data(0).data;
    auto *hostData = static_cast<cabbage::Engine *>(csound->host_data());
    
    // Read asynchronously to avoid blocking audio thread
    cabbage::File::readFromFileAsync(stateFile, [hostData, stateFile](const std::string& fileContents) {
        if (fileContents.empty()) {
            lattice::logError << "Failed to read state file: " << stateFile;
            return;
        }
        
        try {
            // Parse the JSON
            nlohmann::json stateJson = nlohmann::json::parse(fileContents);
            
            // Use the utility function to load the widget state
            // This handles: widgets array update, Csound channels, parameters, and UI queue
            // true = preset load, checks persistence.preset
            hostData->loadWidgetState(stateJson, true);
            
            lattice::logDebug << "State loaded successfully from: " << stateFile;
            
        } catch (const nlohmann::json::exception &e) {
            lattice::logError << "Failed to parse state file: " << e.what();
        }
    });
    
    return IS_OK;
}

//=====================================================================================
int CabbageWriteStateData::init()
{
    auto *hostData = static_cast<cabbage::Engine *>(csound->host_data());
    if (hostData == nullptr || in_count() < 1)
        return IS_OK;

    const std::string jsonText = safeStateString(args.str_data(0));
    std::string error;
    if (!hostData->writeStateData(jsonText, &error))
    {
        const std::string message = "cabbageWriteStateData: invalid JSON: " + error;
        lattice::logError << message;
        csound->message(message);
    }

    return IS_OK;
}

//=====================================================================================
int CabbageReadStateData::readStateData()
{
    auto *hostData = static_cast<cabbage::Engine *>(csound->host_data());
    std::string jsonText = "{}";
    if (hostData != nullptr)
        jsonText = hostData->readStateData();

    outargs.str_data(0).size = int(jsonText.size()) + 1;
    outargs.str_data(0).data = csound->strdup(const_cast<char *>(jsonText.c_str()));
    return IS_OK;
}
