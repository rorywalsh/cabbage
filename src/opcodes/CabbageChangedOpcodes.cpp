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

#include "CabbageChangedOpcodes.h"

#include <algorithm>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace
{
struct ChannelSnapshot
{
    bool isString = false;
    double number = 0.0;
    std::string text;
};

struct ChangedState
{
    bool baselined = false;
    bool outputInitialized = false;
    std::unordered_map<std::string, ChannelSnapshot> channels;
};

struct ChangedStateRegistry
{
    std::mutex mutex;
    std::unordered_map<const void*, ChangedState> states;
};

ChangedStateRegistry& registry()
{
    static ChangedStateRegistry instance;
    return instance;
}

std::string stringDataToString(const STRINGDAT& data)
{
    if (data.data == nullptr || data.size <= 0)
        return {};
    const size_t maxLen = static_cast<size_t>(data.size) + 1;
    const size_t len = strnlen(data.data, maxLen);
    return std::string(data.data, len);
}

bool thresholdCrossed(double oldValue, double newValue, double threshold, int mode)
{
    const bool up = oldValue <= threshold && newValue > threshold;
    const bool down = oldValue >= threshold && newValue < threshold;
    switch (mode)
    {
        case 0:
            return up;
        case 1:
            return down;
        case 2:
        default:
            return up || down;
    }
}

void writeChannelNameOutput(csnd::Plugin<2, 3>& op, const std::string& name)
{
    auto& out = op.outargs.str_data(0);
    out.data = op.csound->strdup(const_cast<char*>(name.c_str()));
    out.size = static_cast<int>(name.size()) + 1;
}
}

namespace cabbage_opcodes
{
void resetCabbageChangedState(const void* instance)
{
    auto& reg = registry();
    std::lock_guard<std::mutex> lock(reg.mutex);
    reg.states.erase(instance);
}

void releaseCabbageChangedState(const void* instance)
{
    resetCabbageChangedState(instance);
}

int processCabbageChanged(csnd::Plugin<2, 3>& op, const void* instance, bool returnIndex)
{
    if (op.in_count() < 1)
        return NOTOK;

    csnd::Vector<STRINGDAT>& inputArgs = op.inargs.vector_data<STRINGDAT>(0);
    const bool hasThreshold = op.in_count() > 1;
    const double threshold = hasThreshold ? static_cast<double>(op.inargs[1]) : 0.0;
    int mode = op.in_count() > 2 ? static_cast<int>(op.inargs[2]) : 2;
    if (mode < 0 || mode > 2)
        mode = 2;

    auto* rawCsound = op.csound->get_csound();

    auto& reg = registry();
    std::lock_guard<std::mutex> lock(reg.mutex);
    ChangedState& state = reg.states[instance];

    const bool hadBaseline = state.baselined;
    bool changed = false;
    std::string changedName;
    int changedIndex = 0;
    std::unordered_set<std::string> seen;
    seen.reserve(static_cast<size_t>(inputArgs.len()));

    for (int i = 0; i < static_cast<int>(inputArgs.len()); ++i)
    {
        const std::string channelName = stringDataToString(inputArgs[i]);
        if (channelName.empty())
            continue;

        // Query the channel type without creating a missing channel. This
        // observer opcode must never claim an uncreated string channel as a
        // numeric control channel.
        const CS_TYPE* varType = csoundGetChannelVarType(rawCsound, channelName.c_str());
        if (varType == nullptr)
            continue;

        seen.insert(channelName);

        if (varType->varTypeName != nullptr && std::strcmp(varType->varTypeName, "S") == 0)
        {
            STRINGDAT* stringPtr = nullptr;
            if (rawCsound->GetChannelPtr(rawCsound, reinterpret_cast<void**>(&stringPtr), channelName.c_str(),
                                         CSOUND_STRING_CHANNEL | CSOUND_OUTPUT_CHANNEL) == CSOUND_SUCCESS &&
                stringPtr != nullptr)
            {
                const std::string current = stringDataToString(*stringPtr);
                const auto it = state.channels.find(channelName);
                bool channelChanged = false;
                if (hadBaseline && it != state.channels.end())
                {
                    channelChanged = !it->second.isString || it->second.text != current;
                }

                state.channels[channelName] = ChannelSnapshot{true, 0.0, current};
                if (channelChanged)
                {
                    changed = true;
                    changedName = channelName;
                    changedIndex = i;
                }
            }
            continue;
        }

        cs_float* controlPtr = nullptr;
        if (rawCsound->GetChannelPtr(rawCsound, reinterpret_cast<void**>(&controlPtr), channelName.c_str(),
                                     CSOUND_CONTROL_CHANNEL | CSOUND_OUTPUT_CHANNEL) == CSOUND_SUCCESS &&
            controlPtr != nullptr)
        {
            const double current = static_cast<double>(*controlPtr);
            const auto it = state.channels.find(channelName);
            bool channelChanged = false;
            if (hadBaseline && it != state.channels.end() && !it->second.isString)
            {
                if (hasThreshold)
                    channelChanged = thresholdCrossed(it->second.number, current, threshold, mode);
                else
                    channelChanged = current != it->second.number;
            }

            state.channels[channelName] = ChannelSnapshot{false, current, {}};
            if (channelChanged)
            {
                changed = true;
                changedName = channelName;
                changedIndex = i;
            }
        }
    }

    // Drop snapshots for channels no longer present in the input array so a
    // dynamic channel list behaves like a fresh baseline for newly added
    // channels and does not grow state indefinitely.
    for (auto it = state.channels.begin(); it != state.channels.end();)
    {
        if (seen.find(it->first) == seen.end())
            it = state.channels.erase(it);
        else
            ++it;
    }

    state.baselined = true;

    op.outargs[1] = changed ? 1.0 : 0.0;
    if (returnIndex)
    {
        if (changed)
            op.outargs[0] = static_cast<MYFLT>(changedIndex);
        else if (!state.outputInitialized)
            op.outargs[0] = 0.0;
    }
    else
    {
        if (changed)
            writeChannelNameOutput(op, changedName);
        else if (!state.outputInitialized)
            writeChannelNameOutput(op, "");
    }
    state.outputInitialized = true;

    return IS_OK;
}
}
