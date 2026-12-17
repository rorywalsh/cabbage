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

#include "CabbageAudioApp.h"
#include <iostream>
#include <algorithm>
#include <fstream>
#include <sstream>
#include "argparse.hpp"
#include <filesystem>

#if defined(__APPLE__)
#include <CoreMIDI/CoreMIDI.h>
#endif

//==============================================================================
// Constructor - responsible for creating processor and initialising audio/midi
// and stdin/stdout connection to vscode
//==============================================================================
CabbageAudioApp::CabbageAudioApp(int argc, char *argv[]) : bufferSize(512)
{
    // Parse command line flags. If not valid file is passed, we wait
    // for stdin message to load a file instead. In this way we can debug
    // the app without having to pass a file from vscode on startup.
    parseComandLineArgs(argc, argv);
}
//==============================================================================
CabbageAudioApp::~CabbageAudioApp()
{
    closeAudioDevice();

    // Stop stdin thread
    shouldStopStdinThread = true;
    if (stdinThread.joinable())
    {
        stdinThread.join();
    }
}

void CabbageAudioApp::closeAudioDevice()
{
    // Check if audioDevice exists before trying to use it
    if (!audioDevice)
    {
        return;
    }

    try
    {
        if (audioDevice->isStreamOpen())
            audioDevice->stopStream();
    }
    catch (const std::runtime_error &e)
    {
        lattice::logDebug << "Error: " << e.what();
    }
    if (audioDevice->isStreamOpen())
    {
        lattice::logDebug << "Closing rtaudio stream";
        audioDevice->closeStream();
    }

    if (emptyInputBufferInitialised)
    {
        // Clean up the preallocated empty input buffer
        for (unsigned int ch = 0; ch < numInputChannels; ++ch)
        {
            delete[] emptyInputBuffer[ch];
        }

        delete[] emptyInputBuffer;
        emptyInputBufferInitialised = false;
    }
}

//==============================================================================
// Parse command line arguments
//==============================================================================
bool CabbageAudioApp::parseComandLineArgs(int argc, char *argv[])
{
    argparse::ArgumentParser program("CabbageApp");

    // Define the --file argument (required string)
    program.add_argument("--file")
        .help("Path to the CSD file")
        .default_value(std::string("null")); // Default to empty string if not provided

    // Define the --portNumber argument (integer)
    program.add_argument("--portNumber")
        .help("Port number for the server")
        .default_value(9991)
        .action(
            [](const std::string &value)
            {
                return std::stoi(value); // Convert the string to an integer
            });

    try
    {
        // Parse command-line arguments
        program.parse_args(argc, argv);
    }
    catch (const std::runtime_error &err)
    {
        // If an error occurs, print it and exit
        lattice::logDebug << err.what();
    }

    // Retrieve the parsed arguments. If no file is given, launch anyway and listen for a file
    // to be sent via stdin from VS Code extension
    if (program.get<std::string>("--file") != "null")
        csdFileAndPath = std::filesystem::absolute(program.get<std::string>("--file")).string();

    portNumber = program.get<int>("--portNumber");
    return true;
}

//==============================================================================
// Scan available audio/MIDI devices and populate settings file
//==============================================================================
void CabbageAudioApp::scanAudioDevices()
{
    // quickly init/deinit audio in order to query devices..
    initialiseAudio(false);
    initialiseMidi();
    deinitAudioAndMidi();
}

//==============================================================================
// Initialize Cabbage if CSD file exists - for debug purposes
//==============================================================================
void CabbageAudioApp::initialiseCabbage()
{
    if (lattice::File::exists(csdFileAndPath))
    {
        createCabbageProcessor();
    }
}

//==============================================================================
// This method gets call via the processor - whenever Csound updates some widgets
// through calls to cabbageSet opcodes it will send the data to the vscode frontend
//==============================================================================
void CabbageAudioApp::hostCallback(CabbageOpcodeData data)
{
    // Handle generic messages from cabbageSendMessage - send directly to frontend
    if (data.type == CabbageOpcodeData::MessageType::Generic)
    {
        sendJsonMessage(data.cabbageJson);
        return;
    }

    // Handle batch updates from loadWidgetState (special case for standalone mode)
    if (data.channel == "BATCH-UPDATE-7f3d2a" && data.cabbageJson.contains("command") &&
        data.cabbageJson["command"] == "batchWidgetUpdate" && data.cabbageJson.contains("widgets"))
    {
        lattice::logDebug << "Processing batch widget update with " << data.cabbageJson["widgets"].size()
                         << " widgets in standalone mode";

        // Send individual widgetUpdate messages for each widget in the batch
        for (const auto &widget : data.cabbageJson["widgets"])
        {
            if (widget.contains("id") && widget.contains("widgetJson"))
            {
                nlohmann::json msg;
                msg["command"] = "widgetUpdate";
                msg["id"] = widget["id"];
                msg["widgetJson"] = widget["widgetJson"];
                sendJsonMessage(msg);

                // Small delay to prevent stdout buffer overflow
                std::this_thread::sleep_for(std::chrono::microseconds(50));
            }
        }
        return; // Don't process further
    }

    auto updatedOpt = processor->processOpcodeData(data);
    if (updatedOpt.has_value())
    {
        auto &j = updatedOpt.value();
        nlohmann::json msg;
        msg["command"] = "widgetUpdate";
        msg["id"] = data.channel;

        if (data.type == CabbageOpcodeData::MessageType::Value)
        {
            // Prefer the queued payload as the source of truth (mirrors the
            // plugin path, which forwards the value directly). Fall back to
            // the merged widget copy. is_number() guards keep this no-throw.
            float value = 0.0f;
            if (data.cabbageJson.contains("value") && data.cabbageJson["value"].is_number())
            {
                value = data.cabbageJson["value"].get<float>();
            }
            else if (j.contains("value") && j["value"].is_number())
            {
                value = j["value"].get<float>();
            }
            msg["value"] = value;
            sendJsonMessage(msg);
        }
        else if (data.type == CabbageOpcodeData::MessageType::Widget)
        {
            msg["widgetJson"] = j.dump();
            sendJsonMessage(msg);
            // Small delay only for widget creation to prevent stdout buffer overflow
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
        else
        {
            msg["widgetJson"] = j.dump();
            sendJsonMessage(msg);
        }
    }
}

//==============================================================================
// Send JSON message to stdout (to be read by VS Code extension)
//==============================================================================
void CabbageAudioApp::sendJsonMessage(const nlohmann::json &msg)
{
    std::lock_guard<std::mutex> lock(stdoutMutex);

    // Ensure stdout is unbuffered for immediate delivery
    std::cout << "CABBAGE_JSON:" << msg.dump() << std::endl;
    std::cout.flush(); // Explicit flush to ensure message is sent immediately
}

//==============================================================================
// Sets up stdin/stdout communication with VS Code extension
//==============================================================================
bool CabbageAudioApp::initialiseStdioConnection()
{
    lattice::logDebug << "Initializing stdin/stdout communication with VS Code";

#ifdef CabbageTests
    // In unit tests there is no VS Code stdin pipe to close, so a blocking
    // std::getline thread can hang shutdown. Skip stdin thread creation.
    if (!csdFileAndPath.empty())
    {
        sendWidgetDataToVscode();
    }
    return true;
#else
    // Start a thread to read from stdin
    stdinThread = std::thread(
        [this]()
        {
            std::string line;
            while (!shouldStopStdinThread && std::getline(std::cin, line))
            {
                if (!line.empty())
                {
                    processIncomingMessage(line);
                }
            }
        });

    // If we have a CSD file at startup, send widget data
    if (!csdFileAndPath.empty())
    {
        sendWidgetDataToVscode();
    }

    return true;
#endif
}

//==============================================================================
// Process incoming JSON message from stdin
//==============================================================================
void CabbageAudioApp::processIncomingMessage(const std::string &message)
{
    // Silently ignore empty/whitespace keepalive lines: without this they hit
    // the JSON parser below and log a parse error every time.
    if (message.find_first_not_of(" \t\r\n") == std::string::npos)
        return;

    try
    {
        auto json = nlohmann::json::parse(message, nullptr, false);
        const std::string command = json["command"];

        nlohmann::json jsonObj;

        // Handle both old obj wrapper format and new direct properties format.
        // Note: the extension sends some messages (e.g. cabbageIsReadyToLoad)
        // with an explicitly EMPTY text/obj string. Parsing "" throws
        // parse_error.101 and would drop the whole message, so empty strings
        // map to an empty object instead.
        if (json.contains("obj"))
        {
            //"obj" can be a string when coming from vscode - but will always be
            // an object when testing outside vscode
            if (json["obj"].is_string())
            {
                const std::string objStr = json["obj"].get<std::string>();
                jsonObj = objStr.empty() ? nlohmann::json::object() : nlohmann::json::parse(objStr);
            }
            else
                jsonObj = json["obj"];
        }
        else if (json.contains("text"))
        {
            // Handle "text" wrapper format (used by fileOpenFromVSCode and similar)
            if (json["text"].is_string())
            {
                const std::string textStr = json["text"].get<std::string>();
                jsonObj = textStr.empty() ? nlohmann::json::object() : nlohmann::json::parse(textStr);
            }
            else
                jsonObj = json["text"];
        }
        else
        {
            // New format: properties are directly on the message
            jsonObj = json;
            jsonObj.erase("command"); // Remove command field from the object
        }

        // Add command back to jsonObj for Engine processing
        jsonObj["command"] = command;

        // Try to handle with Engine first (only if processor exists)
        if (processor && processor->getCabbageEngine().processWebViewCommand(jsonObj))
        {
            //            lattice::logDebug << "Command handled by Engine: " << command;
            return;
        }

        // Handle environment-specific commands
        if (command == "cabbageIsReadyToLoad")
        {
            if (!processor)
            {
                // Webview loaded before processor was created - this is normal on initial load.
                // Webview will send cabbageIsReadyToLoad again after widgets are received.
                lattice::logDebug << "Received cabbageIsReadyToLoad but processor not ready yet - ignoring";
                return;
            }
            lattice::logDebug << "Received cabbageIsReadyToLoad - enabling message dequeuing";
            // Signal that webview is ready - this enables message dequeuing
            // Now queued table data and other updates will be processed and sent
            processor->setCabbageIsReady();
            // Late joiner (e.g. webview finished booting after the post-compile
            // dump was already sent): re-send the full widget state and re-arm
            // the backendReady gate, so the UI converges instead of sticking on
            // stale or blank content. Idempotent - boot sends this once.
            sendWidgetDataToVscode();
            backendReadySent = false;
        }

        else if (command == "parameterChange")
        {
            if (!processor)
            {
                lattice::logError << "Processor is null! Cannot process parameterChange.";
                return;
            }
            auto &cabbage = processor->getCabbageEngine();
            cabbage.handleParameterUpdate(jsonObj);
            // Engine handles everything for standalone (no gesture handling needed)
        }

        else if (command == "fileOpenFromVSCode")
        {

            if (!processor)
            {
                lattice::logError << "Processor is null! Cannot process fileOpenFromVSCode.";
                return;
            }

            auto &cabbage = processor->getCabbageEngine();
            if (jsonObj.contains("fileName") && jsonObj.contains("channel"))
            {
                std::string channel = jsonObj["channel"].get<std::string>();
                std::string fileName = jsonObj["fileName"].get<std::string>();
                cabbage.setStringChannel(channel, fileName);
            }
            else
            {
                lattice::logError << "fileOpenFromVSCode missing required fields. Has fileName: "
                                 << jsonObj.contains("fileName") << ", Has channel: " << jsonObj.contains("channel");
            }
        }

        else if (command == "onFileChanged")
        {

            csdFileAndPath = json["lastSavedFileName"].get<std::string>();
            if (lattice::File::exists(csdFileAndPath))
            {
                lattice::logDebug << "File exists, adding InitCabbage to queue";
                // push this to FIFO queue on main thread..
                addMessageToQueue(CabbageAudioApp::CommandType::InitCabbage);
            }
            else
            {
                lattice::logDebug << "File does not exist";
            }
        }

        else if (command == "midiMessage")
        {
            if (!processor)
            {
                lattice::logError << "Processor is null! Cannot process midiMessage.";
                return;
            }

            processor->addNoteEventFromJson(jsonObj);
        }

        else if (command == "stopAudio")
        {
            // when VS Code tries to end the process, it first send a stopAudio message..
            // push this to FIFO queue on main thread..
            addMessageToQueue(CabbageAudioApp::CommandType::StopAudio);
            addMessageToQueue(CabbageAudioApp::CommandType::KillProcessor);
        }

        else if (command == "startRecording")
        {
            if (!recorder)
            {
                recorder = std::make_unique<cabbage::AudioRecorder>();
            }

            std::string filepath = jsonObj["filepath"];
            std::string bitDepthStr = jsonObj.value("bitDepth", "float32");

            // Parse bit depth (currently only supporting float32, but extensible)
            choc::audio::BitDepth bitDepth = choc::audio::BitDepth::float32;
            if (bitDepthStr == "int16")
                bitDepth = choc::audio::BitDepth::int16;
            else if (bitDepthStr == "int24")
                bitDepth = choc::audio::BitDepth::int24;
            else if (bitDepthStr == "int32")
                bitDepth = choc::audio::BitDepth::int32;

            if (recorder->startRecording(filepath, audioConfig.audioSR, numOutputChannels, bitDepth))
            {
                nlohmann::json response;
                response["status"] = "recording";
                response["filepath"] = filepath;
                sendJsonMessage(response);
            }
            else
            {
                nlohmann::json response;
                response["status"] = "error";
                response["message"] = "Failed to start recording";
                sendJsonMessage(response);
                lattice::logError << "Failed to start recording to: " << filepath;
            }
        }

        else if (command == "stopRecording")
        {
            if (recorder)
            {
                recorder->stopRecording();
                recorder.reset(); // Destroy the recorder object completely
                nlohmann::json response;
                response["status"] = "stopped";
                sendJsonMessage(response);
            }
        }

        else
        {
            // lattice::logDebug << "received message: " << message;
        }
    }
    catch (nlohmann::json::exception &e)
    {
        lattice::logDebug << "Error:" << e.what() << " - ";
        lattice::logDebug << message;
    }
}

//==============================================================================
void CabbageAudioApp::sendWidgetDataToVscode()
{
    if (!processor)
        return;

    auto &cabbage = processor->getCabbageEngine();

    for (auto &w : cabbage.getWidgets())
    {
        // Skip genTable widgets - they will be sent via opcode queue with samples
        if (w.contains("type") && w["type"] == "genTable")
        {
            continue;
        }

        nlohmann::json msg;
        msg["command"] = "widgetUpdate";
        // Use id if available, otherwise fallback to channel
        if (w.contains("id") && w["id"].is_string())
        {
            msg["id"] = w["id"];
        }
        else if (w.contains("channels") && w["channels"].is_array() && !w["channels"].empty() &&
                 w["channels"][0].contains("id"))
        {
            msg["id"] = w["channels"][0]["id"];
        }
        else
        {
            msg["id"] = w["channel"];
        }
        msg["widgetJson"] = w.dump();
        sendJsonMessage(msg);
    }

    // Note: Don't call setCabbageIsReady() here.
    // It should only be called when webview explicitly sends cabbageIsReadyToLoad,
    // otherwise queued messages (like table data) will be sent before webview is connected.
}

#if defined(__APPLE__)
// Probes CoreMIDI directly with the raw client-creation call that RtMidi
// itself performs. This must NOT go through RtMidi: the vendored RtMidi
// declares its CoreMIDI singleton creator throw() (RtMidi.cpp:
// MidiInCore/MidiOutCore::getCoreMidiClientSingleton), so a failed
// MIDIClientCreate leaves that function via an exception, which is an
// immediate std::terminate()/SIGABRT — no try/catch in our code can
// intercept it. Seen on macOS CI runners as:
//   "MidiInCore::initialize: error creating OS-X MIDI client object (-304)."
//   "libc++abi: terminating due to uncaught exception of type rt::midi::RtMidiError"
// Probing with our own call lets us degrade gracefully (MIDI unavailable)
// instead of aborting the whole process.
static bool coreMidiClientAvailable()
{
    MIDIClientRef client = 0;
    const OSStatus status = MIDIClientCreate(CFSTR("CabbageMidiProbe"), nullptr, nullptr, &client);
    if (status == noErr && client != 0)
    {
        MIDIClientDispose(client);
        return true;
    }
    return false;
}
#endif

//==============================================================================
// This method is called from the RtMidiIn callback
//==============================================================================
void CabbageAudioApp::initialiseMidi(bool openPorts)
{
    midiAvailable = false;

#if defined(__APPLE__)
    // See coreMidiClientAvailable() above: never hand a broken CoreMIDI to
    // RtMidi, it would terminate the process instead of throwing.
    if (!coreMidiClientAvailable())
    {
        lattice::logError << "CoreMIDI client unavailable - MIDI disabled for this session";
        return;
    }
#endif

    try
    {
#if defined(LATTICE_LINUX)
        midiInDevice = std::make_unique<RtMidiIn>(RtMidi::LINUX_ALSA);
#else
        midiInDevice = std::make_unique<RtMidiIn>();
#endif
    }
    catch (RtMidiError &error)
    {
        midiInDevice = nullptr;
        error.printMessage();
        return;
    }

    try
    {
#if defined(LATTICE_LINUX)
        midiOutDevice = std::make_unique<RtMidiOut>(RtMidi::LINUX_ALSA);
#else
        midiOutDevice = std::make_unique<RtMidiOut>();
#endif
    }
    catch (RtMidiError &error)
    {
        midiOutDevice = nullptr;
        error.printMessage();
        return;
    }

    // Port setup is outside the try blocks above, so its RtMidi errors would
    // otherwise escape initialiseMidi. Catch them and degrade to no-MIDI.
    try
    {
        midiInDevice->setCallback(&midiCallback, this);
        midiInDevice->ignoreTypes(false, true, false);

        if (openPorts)
        {
            if (!audioConfig.midiInDev.empty() && audioConfig.midiInDev != "no input")
            {
                unsigned int portCount = midiInDevice->getPortCount();
                for (unsigned int i = 0; i < portCount; i++)
                {
                    if (midiInDevice->getPortName(i) == audioConfig.midiInDev)
                    {
                        midiInDevice->openPort(i);
                        lattice::logDebug << "Opened MIDI input: " << midiInDevice->getPortName(i);
                        break;
                    }
                }
            }

            if (!audioConfig.midiOutDev.empty() && audioConfig.midiOutDev != "no output")
            {
                unsigned int portCount = midiOutDevice->getPortCount();
                for (unsigned int i = 0; i < portCount; i++)
                {
                    if (midiOutDevice->getPortName(i) == audioConfig.midiOutDev)
                    {
                        midiOutDevice->openPort(i);
                        lattice::logDebug << "Opened MIDI output: " << midiOutDevice->getPortName(i);
                        break;
                    }
                }
            }
        }
    }
    catch (const std::exception &e)
    {
        lattice::logError << "MIDI port setup failed (" << e.what() << ") - MIDI disabled for this session";
        midiInDevice = nullptr;
        midiOutDevice = nullptr;
        return;
    }
    catch (...)
    {
        lattice::logError << "MIDI port setup failed - MIDI disabled for this session";
        midiInDevice = nullptr;
        midiOutDevice = nullptr;
        return;
    }

    midiAvailable = true;
}

int CabbageAudioApp::getAudioDeviceId(const std::string &deviceName) const
{
    const auto ids = audioDevice->getDeviceIds();
    for (const auto &id : ids)
    {
        const auto name = audioDevice->getDeviceInfo(id).name;
        if (deviceName == name)
            return id;
    }

    return -1;
}

//==============================================================================
// Hot-swap decision for createCabbageProcessor(): true when the live audio
// stream can stay open across this recompile. Compares a fresh settings
// snapshot plus the requested channel counts against the live configuration.
// Reads + parses the settings file only - no device enumeration, no stream
// calls - so it is cheap enough to run on every save.
//==============================================================================
bool CabbageAudioApp::canHotSwapAudio(unsigned int reqInputs, unsigned int reqOutputs)
{
    // First load, previous teardown, or no live stream: nothing to preserve.
    if (!processor || !audioDevice || !audioDevice->isStreamRunning())
        return false;

    AudioConfig freshConfig;
    if (!freshConfig.loadFromJson(cabbage::File::getSettingsFile()))
    {
        lattice::logDebug << "Hot-swap check: settings unreadable - full audio stack restart";
        return false;
    }

    const bool match =
        freshConfig.audioSR == audioConfig.audioSR &&
        freshConfig.bufferSize == audioConfig.bufferSize &&
        freshConfig.audioDriverType == audioConfig.audioDriverType &&
        freshConfig.audioInDev == audioConfig.audioInDev &&
        freshConfig.audioOutDev == audioConfig.audioOutDev &&
        freshConfig.audioInChanL == audioConfig.audioInChanL &&
        freshConfig.audioInChanR == audioConfig.audioInChanR &&
        freshConfig.audioOutChanL == audioConfig.audioOutChanL &&
        freshConfig.audioOutChanR == audioConfig.audioOutChanR &&
        reqInputs == numInputChannels &&
        reqOutputs == numOutputChannels;

    if (!match)
    {
        lattice::logDebug << "Audio config changed since last compile - full audio stack restart";
        return false;
    }

    // Adopt the fresh snapshot so future comparisons (and ancillary fields
    // such as jsSourceDir) stay current even though initialiseAudio() - which
    // normally reloads settings - is skipped on the hot-swap path.
    audioConfig = freshConfig;
    return true;
}

//==============================================================================
// Initialise Cabbage - create processor and set up audio and midi
//==============================================================================
bool CabbageAudioApp::createCabbageProcessor()
{
    canProcessAudio.store(false);
    canDestroyProcessor.store(false);

    // Capture old channel count before anything changes so we can free
    // the old emptyInputBuffer using the correct size.
    const unsigned int prevNumInputChannels = numInputChannels;

    // Channel counts are authoritative from the channelConfig JSON property,
    // not from nchnls/nchnls_i in the CSD orchestra section.
    // Parsed into locals first: the hot-swap decision below compares the
    // requested counts against the live stream before adopting them.
    const auto channelConfigStr = cabbage::Utils::getChannelConfig(csdFileAndPath);
    unsigned int reqNumInputs = 2u, reqNumOutputs = 2u;
    {
        // Parse the first entry "Name:ins|outs" to get the RtAudio stream width.
        // ins/outs may be '+'-separated bus counts (e.g. "2+1" → 3).
        const auto colon = channelConfigStr.find(':');
        const auto semi  = channelConfigStr.find(';');
        const auto io    = (colon != std::string::npos)
                           ? channelConfigStr.substr(colon + 1,
                               semi == std::string::npos ? std::string::npos : semi - colon - 1)
                           : std::string("2|2");
        const auto pipe  = io.find('|');
        auto sumBuses = [](const std::string& part) -> unsigned int {
            unsigned int total = 0;
            std::istringstream ss(part);
            std::string tok;
            while (std::getline(ss, tok, '+'))
                if (!tok.empty()) total += static_cast<unsigned int>(std::stoi(tok));
            return total > 0 ? total : 2u;
        };
        reqNumInputs  = (pipe != std::string::npos) ? sumBuses(io.substr(0, pipe)) : 2u;
        reqNumOutputs = (pipe != std::string::npos) ? sumBuses(io.substr(pipe + 1)) : 2u;
    }

    // Hot-swap decision: when a stream is already running with identical audio
    // config, keep it open across the processor swap. Closing and reopening
    // the OS stream on every save costs seconds of dead audio (measured: first
    // callback ~2.2s after startStream on WASAPI) while the UI already looks
    // ready. First load, or any config change, takes the full restart below.
    const bool hotSwapAudio = canHotSwapAudio(reqNumInputs, reqNumOutputs);
    if (hotSwapAudio)
    {
        lattice::logDebug << "Audio config unchanged - hot-swapping processor, stream stays open";
    }
    else
    {
        numInputChannels = reqNumInputs;
        numOutputChannels = reqNumOutputs;
    }

    if (!hotSwapAudio)
    {
        // Phase 1 (full restart): stop the existing stream (if any) WITHOUT
        // starting a new one. Passing false skips openStream/startStream, so
        // the callback cannot run while we free the old buffer and destroy
        // the old Csound instance.
        // NOTE: initialiseAudio() re-scans devices and rewrites settings.json
        // on every call (see addDevicesToSettings) - this shows up in
        // [TIMING] logs.
        {
            cabbage::ScopedPhaseTimer teardownTimer("createCabbageProcessor teardown");
            initialiseAudio(false);
            initialiseMidi(true);

            // Stream is now guaranteed stopped — safe to free the old input buffer.
            if (emptyInputBufferInitialised)
            {
                for (unsigned int ch = 0; ch < prevNumInputChannels; ++ch)
                    delete[] emptyInputBuffer[ch];
                delete[] emptyInputBuffer;
                emptyInputBuffer = nullptr;
                emptyInputBufferInitialised = false;
            }

            // Clear the hostCallback before destroying the processor to prevent
            // the idle thread from calling it during shutdown. The idle thread might
            // still be executing onIdle() even after isIdleRunning is set to false,
            // and if it calls hostCallback while the processor is being destroyed,
            // it will try to access destroyed members (cabbage.widgetsMutex) causing a crash.
            if (processor)
            {
                processor->hostCallback = nullptr;
            }

            // Fully destroy the old processor (and its Csound instance) before creating
            // a new one. Csound has process-global state; overlapping two instances
            // causes STATUS_HEAP_CORRUPTION on Windows. reset() joins all threads
            // (idle + araTestThread) and destroys Csound so we start clean.
            processor.reset();

            processor = std::make_unique<CabbageProcessor>(csdFileAndPath, channelConfigStr);
        }
    }
    else
    {
        // Phase 1 (hot-swap): the stream keeps running (emitting silence while
        // canProcessAudio is false). Destroy the old processor and build the
        // new shell under the swap mutex so the audio callback can never touch
        // a half-built processor. NOTE: the old instance is still destroyed
        // BEFORE creating the new one - overlapping two live Csound instances
        // corrupts the heap on Windows (see above).
        initialiseMidi(true);
        {
            cabbage::ScopedPhaseTimer hotSwapTimer("createCabbageProcessor hotSwap");
            std::lock_guard<std::mutex> swapLock(processorSwapMutex);
            if (processor)
            {
                processor->hostCallback = nullptr;
            }
            processor.reset();
            processor = std::make_unique<CabbageProcessor>(csdFileAndPath, channelConfigStr);
        }
    }

    // CRITICAL: Set sample rate BEFORE setupCsound() so Csound compiles with correct SR.
    // prepareToPlay() calls initialiseAudioEngine() internally, which runs setupCsound(),
    // addChannels(), addParameters(), editor-size setup and startOnIdle().
    {
        cabbage::ScopedPhaseTimer compileTimer("createCabbageProcessor csoundCompile");
        processor->prepareToPlay(audioConfig.audioSR, bufferSize, bufferSize);
    }

    if (!processor->getCabbageEngine().csdCompiledWithoutError())
    {
        lattice::logError << "Couldn't compile Csound...";
        return false;
    }

    lattice::logDebug << "Num widgets : " << processor->getCabbageEngine().getWidgets().size();

    // Register callback - will be triggered from CabbageProcessor
    processor->hostCallback = [&](CabbageOpcodeData data) {
        try {
            hostCallback(data);
        } catch (const std::exception &e) {
            lattice::logError << "hostCallback failed for channel '" << data.channel << "': " << e.what();
            CabbageProcessor::logCorruptOpcodePayload(data);
        } catch (...) {
            lattice::logError << "hostCallback failed for channel '" << data.channel << "' (unknown exception)";
            CabbageProcessor::logCorruptOpcodePayload(data);
        }
    };

    if (!hotSwapAudio)
    {
        // Phase 2 (full restart): open and start the new stream. openStream may negotiate a
        // different buffer size than requested (e.g. WASAPI format negotiation),
        // so we must call it BEFORE allocating emptyInputBuffer so that bufferSize
        // reflects the actual hardware value.  canProcessAudio is still false here,
        // so the callback cannot call process() and will not dereference the buffer.
        {
            cabbage::ScopedPhaseTimer audioStartTimer("createCabbageProcessor audioStart");
            initialiseAudio(true);

            // After initialiseAudio, numInputChannels/numOutputChannels reflect the actual
            // hardware capabilities. Update the processor to use these clamped values so
            // process() doesn't try to access more channels than are in the buffers.
            processor->setActualChannelCounts(numInputChannels, numOutputChannels);

            // Allocate emptyInputBuffer using the actual bufferSize that openStream
            // confirmed (updated inside initialiseAudio).  The callback may already be
            // running at this point but it only reads this buffer when canProcessAudio
            // is true (set below), so there is no race.
            emptyInputBuffer = new float *[numInputChannels];
            for (unsigned int ch = 0; ch < numInputChannels; ++ch)
            {
                emptyInputBuffer[ch] = new float[bufferSize];
                std::fill(emptyInputBuffer[ch], emptyInputBuffer[ch] + bufferSize, 0.0f);
            }
        }
        emptyInputBufferInitialised = true;
    }
    else
    {
        // Phase 2 (hot-swap): stream, buffers and counts are untouched - the
        // live stream resumes processing on the new processor below.
        lattice::logDebug << "Hot-swap complete - resuming on live stream";
    }

    // Initial populate: static CSD populate configs never flow through the
    // opcode queue, so without this they would only ever run via runtime
    // cabbageSet refreshes. Shared trigger with the plugin updateUI() path;
    // results arrive asynchronously and the webview merges them like any
    // other items update.
    {
        cabbage::ScopedPhaseTimer populateTimer("createCabbageProcessor initialPopulate");
        processor->triggerInitialPopulate();
    }

    canProcessAudio.store(true);

    return processor->getCabbageEngine().csdCompiledWithoutError();
}

//==============================================================================
// Initialise rtaudio - set up divers, etc
//==============================================================================
#ifdef LATTICE_WINDOWS
RtAudio::Api CabbageAudioApp::windowsDriverIndexToApi(int driverIndex)
{
    switch (driverIndex)
    {
    case 0:
        return RtAudio::Api::WINDOWS_WASAPI;
    case 2:
        return RtAudio::Api::WINDOWS_ASIO;
    case 1:
    default:
        return RtAudio::Api::WINDOWS_DS;
    }
}

const char *CabbageAudioApp::windowsApiToDisplayName(RtAudio::Api api)
{
    switch (api)
    {
    case RtAudio::Api::WINDOWS_WASAPI:
        return "WASAPI";
    case RtAudio::Api::WINDOWS_ASIO:
        return "ASIO";
    case RtAudio::Api::WINDOWS_DS:
    default:
        return "DirectSound";
    }
}
#endif

void CabbageAudioApp::initialiseAudio(bool startStream)
{
    // Create an instance of RtAudio
    canProcessAudio.store(false);

    if (!audioDevice)
    {
#if defined LATTICE_WINDOWS
        std::vector<RtAudio::Api> compiledApis;
        RtAudio::getCompiledApi(compiledApis);
        std::string compiledList;
        for (auto api : compiledApis)
            compiledList += std::string(RtAudio::getApiName(api)) + " ";
        lattice::logDebug << "RtAudio compiled APIs: " << compiledList;

        RtAudio::Api requestedApi = windowsDriverIndexToApi(audioConfig.audioDriverType);
        if (!compiledApis.empty() &&
            std::find(compiledApis.begin(), compiledApis.end(), requestedApi) == compiledApis.end())
        {
            lattice::logDebug << "Requested audio driver '" << windowsApiToDisplayName(requestedApi)
                             << "' was not compiled in, falling back to '"
                             << windowsApiToDisplayName(compiledApis[0]) << "'.";
            requestedApi = compiledApis[0];
        }
        else if (audioConfig.audioDriverType < 0 || audioConfig.audioDriverType > 2)
        {
            lattice::logDebug << "Stale audio driver index " << audioConfig.audioDriverType
                             << ", migrating to WASAPI (index 0).";
        }
        lattice::logDebug << "Using audio driver: " << windowsApiToDisplayName(requestedApi);
        try
        {
            audioDevice = std::make_unique<RtAudio>(requestedApi, errorCallback);
        }
        catch (const std::exception &e)
        {
            lattice::logDebug << "Failed to open requested audio driver (" << e.what()
                              << "), falling back to default API.";
            audioDevice = std::make_unique<RtAudio>(RtAudio::Api::UNSPECIFIED, errorCallback);
        }
#elif defined LATTICE_MACOS
        audioDevice = std::make_unique<RtAudio>(RtAudio::Api::MACOSX_CORE, errorCallback);
#else
        // Linux driver order matches {"Pulse", "Alsa", "Jack"} in settings
        if (audioConfig.audioDriverType == 0)
            audioDevice = std::make_unique<RtAudio>(RtAudio::LINUX_PULSE, errorCallback);
        else if (audioConfig.audioDriverType == 2)
            audioDevice = std::make_unique<RtAudio>(RtAudio::UNIX_JACK, errorCallback);
        else
            audioDevice = std::make_unique<RtAudio>(RtAudio::LINUX_ALSA, errorCallback);
#endif
    }
    else
    {
        if (audioDevice->isStreamRunning())
            audioDevice->stopStream();
        if (audioDevice->isStreamOpen())
            audioDevice->closeStream();
        // Stream torn down: UI must re-gate until a new stream proves live.
        audioStreamLive.store(false);
    }

    auto settingsFilePath = cabbage::File::getSettingsFile();
    lattice::logDebug << "Cabbage settings file: " << settingsFilePath;
    // Log the configured JS source dir(s) and the resolved widget path so that
    // "Unknown widget type" reports are self-diagnosing.
    {
        cabbage::ScopedPhaseTimer settingsTimer("initialiseAudio settingsAndDeviceScan");
        try
        {
            std::ifstream settingsStream(settingsFilePath, std::ios::binary);
            if (settingsStream.is_open())
            {
                std::ostringstream oss;
                oss << settingsStream.rdbuf();
                const auto settingsJson = nlohmann::json::parse(oss.str());
                if (settingsJson.contains("currentConfig") && settingsJson["currentConfig"].contains("jsSourceDir"))
                    lattice::logDebug << "Cabbage jsSourceDir: " << settingsJson["currentConfig"]["jsSourceDir"].dump();
                else
                    lattice::logDebug << "Cabbage jsSourceDir: <not set>";
            }
            else
            {
                lattice::logDebug << "Cabbage settings file not found, using defaults";
            }
        }
        catch (const std::exception &e)
        {
            lattice::logError << "Cabbage settings could not be parsed: " << e.what();
        }
        lattice::logDebug << "Cabbage widget sources: " << cabbage::File::findCabbageJSWidgetPath();
        addDevicesToSettings(settingsFilePath);
        audioConfig.loadFromJson(settingsFilePath);
    }

    // Check if audio devices are available
    if (audioDevice->getDeviceCount() < 1)
    {
        lattice::logError << "No audio devices found - audio unavailable.";
        return;
    }

    // Set up output stream parameters

    RtAudio::StreamParameters outputParameters;
    const int outputDeviceId = getAudioDeviceId(audioConfig.audioOutDev);
    ;
    outputParameters.deviceId = outputDeviceId != -1 ? outputDeviceId : audioDevice->getDefaultOutputDevice();

    // the outputs are set by the Csound header..
    const int availableOutputs = audioDevice->getDeviceInfo(outputParameters.deviceId).outputChannels;
    outputParameters.nChannels = getNumOutputChannels() > availableOutputs ? availableOutputs : getNumOutputChannels();
    outputParameters.firstChannel = 0;
    numOutputChannels = outputParameters.nChannels;

    // (Re-)initialise VU level atomics for the actual output channel count
    vuPeakLevels = std::make_unique<std::atomic<float>[]>(numOutputChannels);
    vuRmsLevels = std::make_unique<std::atomic<float>[]>(numOutputChannels);
    for (unsigned int ch = 0; ch < numOutputChannels; ++ch)
    {
        vuPeakLevels[ch].store(0.f, std::memory_order_relaxed);
        vuRmsLevels[ch].store(0.f, std::memory_order_relaxed);
    }

    // Set up input stream parameters
    RtAudio::StreamParameters inputParameters;
    const int inputDeviceId = getAudioDeviceId(audioConfig.audioInDev);
    ;
    inputParameters.deviceId = inputDeviceId != -1 ? inputDeviceId : audioDevice->getDefaultInputDevice();

    // the inputs are set by the Csound header..
    const int availableInputs = audioDevice->getDeviceInfo(inputParameters.deviceId).inputChannels;
    inputParameters.nChannels = getNumInputChannels() > availableInputs ? availableInputs : getNumInputChannels();
    inputParameters.firstChannel = 0;
    numInputChannels = inputParameters.nChannels;

    unsigned int sampleRate = audioConfig.audioSR;
    unsigned int bufferFrames = audioConfig.bufferSize;

    if (startStream)
    {
        cabbage::ScopedPhaseTimer streamTimer("initialiseAudio openAndStartStream");
        // NOTE: one log call per line. The frontend splits stdout on
        // newlines and only recognises the level prefix on the first
        // line, so embedded '\n' would leak settings lines into
        // non-verbose output.
        lattice::logDebug << "Attempting to start audio with the following settings:";
        lattice::logDebug << "SR: " << audioConfig.audioSR;
        lattice::logDebug << "Buffer Size: " << audioConfig.bufferSize;
        lattice::logDebug << "Input device: " << audioConfig.audioInDev;
        lattice::logDebug << "Number of input channels: " << inputParameters.nChannels;
        lattice::logDebug << "Output device: " << audioConfig.audioOutDev;
        lattice::logDebug << "Number of output channels: " << outputParameters.nChannels;

        try
        {
            // Open the audio stream. If the selected audio input device has no
            // channels, i.e., it's not valid, pass nullptr for input stream
            audioDevice->openStream(&outputParameters, inputParameters.nChannels == 0 ? nullptr : &inputParameters,
                                    RTAUDIO_FLOAT32, sampleRate, &bufferFrames, &CabbageAudioApp::audioCallback,
                                    this); // Pass 'this' as userData

            // RtAudio / WASAPI may negotiate a different buffer size than requested.
            // Sync the member so emptyInputBuffer is always sized correctly.
            bufferSize = bufferFrames;

            audioDevice->startStream();
            loggedFirstCallbackAfterStart.store(false);
        }
        catch (const std::runtime_error &e)
        {
            lattice::logDebug << "Error: " << e.what();
            return;
        }
    }
}

//==============================================================================
// Clean up audio and MIDI resources
//==============================================================================
void CabbageAudioApp::deinitAudioAndMidi()
{
    // Stop and close audio stream if running
    try
    {
        audioDevice->stopStream();
    }
    catch (const std::runtime_error &e)
    {
        lattice::logDebug << "Error stopping audio stream: " << e.what();
    }

    if (audioDevice->isStreamOpen())
    {
        lattice::logDebug << "Closing audio stream...";
        audioDevice->closeStream();
    }
    // Stream torn down: UI must re-gate until a new stream proves live.
    audioStreamLive.store(false);

    // Clean up MIDI devices
    if (midiInDevice)
    {
        midiInDevice->cancelCallback();
        midiInDevice->closePort();
        midiInDevice = nullptr;
    }

    if (midiOutDevice)
    {
        midiOutDevice->closePort();
        midiOutDevice = nullptr;
    }

    midiAvailable = false;

    // Clean up empty input buffer if it was initialised
    if (emptyInputBufferInitialised)
    {
        lattice::logDebug << "Cleaning up empty input buffer...";
        for (unsigned int ch = 0; ch < numInputChannels; ++ch)
        {
            delete[] emptyInputBuffer[ch];
        }
        delete[] emptyInputBuffer;
        emptyInputBufferInitialised = false;
    }

    // Reset audio device
    audioDevice = nullptr;

    lattice::logDebug << "Audio and MIDI devices successfully deinitialised";
}

//============================================================================
void CabbageAudioApp::errorCallback(RtAudioErrorType type, const std::string &errorText)
{
    lattice::logDebug << errorText;
}

float **CabbageAudioApp::getEmptyInputBuffer() const
{
    return emptyInputBuffer;
}

unsigned int CabbageAudioApp::getNumInputChannels() const
{
    return numInputChannels;
}

unsigned int CabbageAudioApp::getNumOutputChannels() const
{
    return numOutputChannels;
}

void CabbageAudioApp::midiCallback(double deltatime, std::vector<uint8_t> *msg, void *userData)
{
    CabbageAudioApp *app = static_cast<CabbageAudioApp *>(userData);

    // Ensure the MIDI message is not empty
    if (msg->empty())
    {
        lattice::logDebug << "Empty MIDI message received!";
        return;
    }

    // Extract the MIDI status byte (first byte)
    uint8_t status = (*msg)[0];

    // Determine the MIDI message type (note on, note off, etc.)
    lattice::NoteEvent::Type type = lattice::NoteEvent::Type::undefined;
    int16_t key = -1;          // MIDI note number
    double velocity = 0.0;     // MIDI velocity (normalized to 0.0-1.0)
    int32_t noteId = -1;       // Unique note ID (you can generate this if needed)
    uint32_t sampleOffset = 0; // Sample offset (you can calculate this if needed)

    // Handle Note On and Note Off messages
    if ((status & 0xF0) == 0x90 || (status & 0xF0) == 0x80) // Note On (0x90) or Note Off (0x80)
    {
        if (msg->size() >= 2)
        {
            key = static_cast<int16_t>((*msg)[1]);             // MIDI note number
            velocity = static_cast<double>((*msg)[2]) / 127.0; // Normalize velocity to 0.0-1.0

            // For Note Off messages with velocity 0, treat them as Note On with velocity 0
            if ((status & 0xF0) == 0x80 || velocity == 0.0)
            {
                type = lattice::NoteEvent::Type::noteOff; // Mark as Note Off
                velocity = 0.0;                           // Force velocity to 0 for Note Off
            }
            else
            {
                type = lattice::NoteEvent::Type::noteOn; // Mark as Note On
            }

            // Generate a unique note ID (you can use a counter or another method)
            static int32_t nextNoteId = 0;
            noteId = nextNoteId++;

            // Calculate sample offset (if needed)
            // Note: sampleOffset is currently unused by the standalone MIDI-in
            // path (ReadMidiData drains noteEvents without it); kept for host
            // forwarding, using the actual sample rate rather than a fixed 44.1k.
            sampleOffset = static_cast<uint32_t>(deltatime * app->processor->getSampleRate());
        }
    }

    // Add the NoteEvent to the processor
    app->processor->addNoteEvent({type, key, velocity, noteId, sampleOffset});
}

// The stdin thread picks up messages, some of which require action
// on the main thread, i.e, resetting Csound. Hence the onIdle() callback
void CabbageAudioApp::onIdle()
{
    CabbageAudioApp::CommandType command;

    while (messageQueue.try_dequeue(command))
    {
        if (command == CabbageAudioApp::CommandType::InitCabbage)
        {
            // Clear before compiling: a save arriving mid-compile must still
            // queue a follow-up compile (see addMessageToQueue()).
            initCabbagePending.store(false);
            // A new backend generation is starting: the UI must re-gate until
            // it proves playable again (see backendReady emit below).
            backendReadySent = false;
        }

        switch (command)
        {
        case CommandType::KillProcessor:
            if (processor.get())
            {
                processor.reset();
            }
            break;

        case CommandType::InitCabbage:
        {
            cabbage::ScopedPhaseTimer initCabbageTimer("InitCabbage total (save to ready)");
            lattice::logDebug << "Processing InitCabbage command";
            bool created = false;
            {
                cabbage::ScopedPhaseTimer createTimer("InitCabbage createCabbageProcessor");
                created = createCabbageProcessor();
            }
            if (created)
            {
                cabbage::ScopedPhaseTimer readyTimer("InitCabbage ready+dump");
                lattice::logDebug << "Cabbage processor created successfully";
                // If this is a recompile (UI already open), enable dequeuing immediately
                // so that queued genTable updates are sent
                processor->setCabbageIsReady();
                sendWidgetDataToVscode();
                // Signal that signal handlers need re-registration (Csound overwrites them)
                needsSignalHandlerReset.store(true);
            }
            else
            {
                lattice::logError << "Failed to create Cabbage processor";
                nlohmann::json msg;
                msg["command"] = "failedToCompile";
                sendJsonMessage(msg);
            }
            break;
        }

        case CommandType::StopAudio:
            // Stop recording if active
            if (recorder && recorder->isRecording())
            {
                recorder->stopRecording();
                recorder.reset();
            }

            canProcessAudio.store(false);

            // If no audio device is running, set canDestroyProcessor to true immediately
            // This prevents deadlock in test environments where audio callback never runs
            if (!audioDevice || !audioDevice->isStreamRunning())
            {
                canDestroyProcessor.store(true);
            }
            else
            {
                // Wait for canDestroyProcessor with timeout to prevent deadlock.
                // Skipped entirely when audio is not processing (e.g. after a
                // failed compile): no callback will ever set the flag, so
                // waiting would burn the full timeout for nothing.
                auto startWait = std::chrono::steady_clock::now();
                auto timeout = std::chrono::milliseconds(1000); // 1 second timeout
                while (!canDestroyProcessor.load() && canProcessAudio.load() &&
                       (std::chrono::steady_clock::now() - startWait) < timeout)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                }
                if (!canDestroyProcessor.load() && canProcessAudio.load())
                {
                    lattice::logError << "Timeout waiting for canDestroyProcessor!";
                }
            }

            // ensure idle thread has stopped..
            if (processor)
            {
                processor->stopIdleThread();
            }

            if (audioDevice)
            {
                audioDevice->stopStream();
                audioDevice->closeStream();
            }
            // Stream torn down: UI must re-gate until a new stream proves live.
            audioStreamLive.store(false);
            break;
        }
    }

    // Backend-ready gate: ungate the UI exactly when audio provably flows.
    // Sent once per backend generation (backendReadySent resets on every
    // InitCabbage): after a hot-swap the still-live stream qualifies
    // immediately; after a full restart the first audio callback qualifies;
    // with no audio device the stream can never start, so ungate right away
    // and keep the UI editable. Requires a processor so the boot overlay
    // (no instrument loaded yet) keeps its existing dump-driven behaviour.
    if (!backendReadySent && processor &&
        (audioStreamLive.load() || !audioDevice || !audioDevice->isStreamOpen()))
    {
        backendReadySent = true;
        lattice::logDebug << "Backend ready - audio live, ungating UI";
        nlohmann::json readyMsg;
        readyMsg["command"] = "backendReady";
        sendJsonMessage(readyMsg);
    }

    // Send VU meter peak + RMS levels to the webview on every idle tick (~20 Hz)
    if (canProcessAudio.load() && vuPeakLevels)
    {
        nlohmann::json vuMsg;
        vuMsg["command"] = "vuMeter";
        vuMsg["levels"] = nlohmann::json::array();
        for (unsigned int ch = 0; ch < numOutputChannels; ++ch)
            vuMsg["levels"].push_back(vuPeakLevels[ch].exchange(0.f, std::memory_order_relaxed));
        if (vuRmsLevels)
        {
            vuMsg["rms"] = nlohmann::json::array();
            for (unsigned int ch = 0; ch < numOutputChannels; ++ch)
                vuMsg["rms"].push_back(vuRmsLevels[ch].load(std::memory_order_relaxed));
        }
        sendJsonMessage(vuMsg);
    }
}

int CabbageAudioApp::audioCallback(void *outputBuffer, void *inputBuffer, unsigned int nBufferFrames,
                                   double /*streamTime*/, RtAudioStreamStatus /*status*/, void *userData)
{
    // Cast userData to CabbageAudioApp*
    CabbageAudioApp *app = static_cast<CabbageAudioApp *>(userData);

    // Verbose one-shot per stream start: proves the RT stream is delivering
    // callbacks. Correlate t+ with controlData arrival/applied lines to tell
    // a "stream not delivering" stall from a "clicks never applied" stall.
    if (!app->loggedFirstCallbackAfterStart.exchange(true))
    {
        lattice::logDebug << "first audioCallback: t+" << cabbage::millisSinceStart()
                          << "ms canProcessAudio=" << (app->canProcessAudio.load() ? 1 : 0)
                          << " processor=" << (app->processor ? "live" : "null");
        // The stream is provably delivering: UI may ungate (see onIdle).
        app->audioStreamLive.store(true);
    }

    // Cast buffers to float*
    float *myfltInputBuffer = static_cast<float *>(inputBuffer);
    float *myfltOutputBuffer = static_cast<float *>(outputBuffer);

    // Get the number of input and output channels
    unsigned int numInputChannels = app->getNumInputChannels();
    unsigned int numOutputChannels = app->getNumOutputChannels();

    // Deinterleave the input buffer into separate channels
    float **deinterleavedInput = nullptr;
    if (myfltInputBuffer && numInputChannels > 0)
    {
        deinterleavedInput = new float *[numInputChannels];
        for (unsigned int ch = 0; ch < numInputChannels; ++ch)
        {
            deinterleavedInput[ch] = new float[nBufferFrames];
            for (unsigned int i = 0; i < nBufferFrames; ++i)
            {
                deinterleavedInput[ch][i] = myfltInputBuffer[i * numInputChannels + ch];
            }
        }
    }
    else
    {
        // Use the preallocated empty input buffer
        deinterleavedInput = app->getEmptyInputBuffer();
    }

    // Deinterleave the output buffer into separate channels
    float **deinterleavedOutput = new float *[numOutputChannels];
    for (unsigned int ch = 0; ch < numOutputChannels; ++ch)
    {
        deinterleavedOutput[ch] = new float[nBufferFrames];
        // Initialize to silence
        memset(deinterleavedOutput[ch], 0, nBufferFrames * sizeof(float));
    }

    // Pass the deinterleaved buffers to the process method.
    // Hot-swap guard: during a recompile the processor is briefly half-built
    // (old instance destroyed, new one compiling). try_to_lock lets the swap
    // proceed without blocking the RT thread - skipped blocks emit the
    // zeroed buffers as silence. canProcessAudio covers the normal stop path.
    if (app->canProcessAudio.load())
    {
        std::unique_lock<std::mutex> swapLock(app->processorSwapMutex, std::try_to_lock);
        if (swapLock.owns_lock() && app->processor)
        {
            app->canDestroyProcessor.store(true);
            app->processor->process(deinterleavedInput, deinterleavedOutput, nBufferFrames);

            // Update per-channel peak levels for the VU meter (lock-free atomic max)
            if (app->vuPeakLevels)
            {
                for (unsigned int ch = 0; ch < numOutputChannels; ch++)
                {
                    float peak = 0.f;
                    for (unsigned int i = 0; i < nBufferFrames; i++)
                        peak = std::max(peak, std::abs(deinterleavedOutput[ch][i]));
                    float prev = app->vuPeakLevels[ch].load(std::memory_order_relaxed);
                    while (peak > prev &&
                           !app->vuPeakLevels[ch].compare_exchange_weak(prev, peak, std::memory_order_relaxed))
                    { /* retry CAS */
                    }
                }
            }

            // Compute per-channel RMS for the hold indicator
            if (app->vuRmsLevels)
            {
                for (unsigned int ch = 0; ch < numOutputChannels; ch++)
                {
                    float sumSq = 0.f;
                    for (unsigned int i = 0; i < nBufferFrames; i++)
                        sumSq += deinterleavedOutput[ch][i] * deinterleavedOutput[ch][i];
                    app->vuRmsLevels[ch].store(std::sqrt(sumSq / static_cast<float>(nBufferFrames)),
                                               std::memory_order_relaxed);
                }
            }

            // Record processed output if recording is active
            if (app->recorder && app->recorder->isRecording())
            {
                app->recorder->pushSamples(deinterleavedOutput, nBufferFrames, numOutputChannels);
            }
        }
    }

    // Interleave the processed output back into the RtAudio buffer
    for (unsigned int ch = 0; ch < numOutputChannels; ++ch)
    {
        for (unsigned int i = 0; i < nBufferFrames; ++i)
        {
            myfltOutputBuffer[i * numOutputChannels + ch] = deinterleavedOutput[ch][i];
        }
    }

    // Clean up the deinterleaved buffers (except the preallocated empty input buffer)
    if (myfltInputBuffer && numInputChannels > 0)
    {
        for (unsigned int ch = 0; ch < numInputChannels; ++ch)
        {
            delete[] deinterleavedInput[ch];
        }
        delete[] deinterleavedInput;
    }
    for (unsigned int ch = 0; ch < numOutputChannels; ++ch)
    {
        delete[] deinterleavedOutput[ch];
    }
    delete[] deinterleavedOutput;

    return 0;
}

//============================================================================================
void CabbageAudioApp::addDevicesToSettings(const std::string &settingsPath)
{
    nlohmann::json settingsJson;
    const auto defaultSettings = nlohmann::json{
        {"currentConfig",
         {{"audio",
           {{"driver", 0},
            {"inputDevice", "Built-in Input"},
            {"outputDevice", "Built-in Output"},
            {"in1", 1},
            {"in2", 2},
            {"out1", 1},
            {"out2", 2},
            {"bufferSize", 512},
            {"sr", 44100}}},
          {"midi", {{"inputDevice", "no input"}, {"outputDevice", "no output"}, {"inChan", 0}, {"outChan", 0}}},
          {"jsSourceDir", "add path to JS src directory"}}}};

    // Ensure the directory exists
    try
    {
        std::filesystem::path filePath(settingsPath);
        std::filesystem::path dirPath = filePath.parent_path();
        if (!dirPath.empty() && !std::filesystem::exists(dirPath))
        {
            std::filesystem::create_directories(dirPath);
            lattice::logDebug << "Created settings directory: " << dirPath.string();
        }
    }
    catch (const std::filesystem::filesystem_error &e)
    {
        lattice::logDebug << "Error creating settings directory: " << e.what();
        return;
    }

    // Try to open existing file
    std::ifstream file(settingsPath);
    if (file)
    {
        // File exists, try to parse it
        if (file.peek() != std::ifstream::traits_type::eof())
        {
            try
            {
                file >> settingsJson; // Parse existing JSON
            }
            catch (nlohmann::json::exception &e)
            {
                lattice::logDebug << "Error parsing existing JSON (file may be corrupted): " << e.what();
                lattice::logDebug << "Starting with default settings.";
                settingsJson = defaultSettings;
            }
        }
        else
        {
            lattice::logDebug << "Settings file is empty. Starting with a blank JSON object.";
        }
        file.close();
    }
    else
    {
        // File doesn't exist, create a new one with default structure
        lattice::logDebug << "Settings file not found. Creating new settings file: " << settingsPath;
        settingsJson = defaultSettings;
    }

    // If the existing file was partial (e.g. a previous failed write), fill in
    // any missing top-level sections before serialising.
    if (!settingsJson.contains("currentConfig") || !settingsJson["currentConfig"].is_object())
    {
        settingsJson["currentConfig"] = defaultSettings["currentConfig"];
    }

    try
    {
        // Make sure the listing object exists even if the existing file was
        // missing it or had a malformed value.
        if (!settingsJson.contains("systemAudioMidiIOListing") ||
            !settingsJson["systemAudioMidiIOListing"].is_object())
        {
            settingsJson["systemAudioMidiIOListing"] = nlohmann::json::object();
        }
        auto &listing = settingsJson["systemAudioMidiIOListing"];
        for (const auto *section : {"audioInputDevices", "audioOutputDevices",
                                    "midiInputDevices", "midiOutputDevices"})
        {
            if (!listing.contains(section) || !listing[section].is_object())
                listing[section] = nlohmann::json::object();
        }

        RtAudio::DeviceInfo info;
        int inputCnt = 0;
        int outputCnt = 0;

        auto listOfCurrentDevices = audioDevice->getDeviceIds();

        for (unsigned int i = 0; i < listOfCurrentDevices.size(); i++)
        {
            info = audioDevice->getDeviceInfo(listOfCurrentDevices[i]);

            if (info.outputChannels > 0)
            {
                const std::string outputDevice = info.name;
                nlohmann::json j;
                j["deviceId"] = info.ID;
                j["numChannels"] = info.outputChannels;
                j["sampleRates"] = info.sampleRates;

                listing["audioOutputDevices"][outputDevice] = j;
                outputCnt++;
            }

            if (info.inputChannels > 0)
            {
                const std::string inputDevice = info.name;
                nlohmann::json j;
                j["deviceId"] = info.ID;
                j["numChannels"] = info.inputChannels;

                listing["audioInputDevices"][inputDevice] = j;
                inputCnt++;
            }
        }

        // Enumerate MIDI devices. On macOS, never hand a broken CoreMIDI to
        // RtMidi: the vendored RtMidi declares its CoreMIDI singleton creator
        // throw(), so a failed MIDIClientCreate (-304 on headless CI runners)
        // terminates the process via std::terminate()/SIGABRT instead of
        // throwing a catchable RtMidiError. Probe first and skip MIDI
        // enumeration gracefully when CoreMIDI is unavailable.
#if defined(__APPLE__)
        const bool midiEnumerationAllowed = coreMidiClientAvailable();
        if (!midiEnumerationAllowed)
        {
            lattice::logWarning << "CoreMIDI client unavailable - skipping MIDI device enumeration";
        }
        else
        {
#endif
        try
        {
            RtMidiIn tempMidiIn;
            unsigned int inputCount = tempMidiIn.getPortCount();
            for (unsigned int i = 0; i < inputCount; ++i)
            {
                nlohmann::json j;
                j["deviceId"] = i;
                listing["midiInputDevices"][tempMidiIn.getPortName(i)] = j;
            }
        }
        catch (RtMidiError &error)
        {
            error.printMessage();
        }

        try
        {
            RtMidiOut tempMidiOut;
            unsigned int outputCount = tempMidiOut.getPortCount();
            for (unsigned int i = 0; i < outputCount; ++i)
            {
                nlohmann::json j;
                j["deviceId"] = i;
                listing["midiOutputDevices"][tempMidiOut.getPortName(i)] = j;
            }
        }
        catch (RtMidiError &error)
        {
            error.printMessage();
        }
#if defined(__APPLE__)
        }
#endif

#ifdef LATTICE_WINDOWS
        // Canonical order: 0 = WASAPI (default), 1 = DirectSound, 2 = ASIO.
        // Only advertise APIs that were actually compiled into RtAudio.
        {
            std::vector<RtAudio::Api> compiledApis;
            RtAudio::getCompiledApi(compiledApis);
            nlohmann::json drivers = nlohmann::json::array();
            const RtAudio::Api canonicalOrder[] = {RtAudio::Api::WINDOWS_WASAPI, RtAudio::Api::WINDOWS_DS,
                                                   RtAudio::Api::WINDOWS_ASIO};
            for (auto api : canonicalOrder)
            {
                if (std::find(compiledApis.begin(), compiledApis.end(), api) != compiledApis.end())
                    drivers.push_back(windowsApiToDisplayName(api));
            }
            if (drivers.empty())
                drivers = {"WASAPI", "DirectSound", "ASIO"};
            listing["audioDrivers"] = drivers;
        }
#elif defined LATTICE_MACOS
        listing["audioDrivers"] = nlohmann::json::array({"CoreAudio"});
#else
        listing["audioDrivers"] = {"Pulse", "Alsa", "Jack"};
#endif

        // Serialize before touching the target file. replace is a last line of
        // defence against invalid UTF-8 in a device name or MIDI port name:
        // operator<< validates while streaming, so an exception mid-write
        // would leave settings.json truncated.
        const std::string serialized = settingsJson.dump(
            4, ' ', false, nlohmann::json::error_handler_t::replace);

        // Write to a temporary file and rename it over the target atomically,
        // so a failed or interrupted write never destroys the existing file.
        const std::filesystem::path targetPath(settingsPath);
        std::filesystem::path tempPath = targetPath;
        tempPath += ".tmp";
        {
            std::ofstream outFile(tempPath, std::ios::binary | std::ios::trunc);
            if (!outFile)
            {
                lattice::logDebug << "Error: Could not open temporary settings file for writing: "
                                  << tempPath.string();
                return;
            }
            outFile.write(serialized.data(), static_cast<std::streamsize>(serialized.size()));
            outFile.flush();
            if (!outFile.good())
            {
                outFile.close();
                std::error_code removeError;
                std::filesystem::remove(tempPath, removeError);
                lattice::logDebug << "Error: Failed to write settings file: " << tempPath.string();
                return;
            }
        } // File is automatically closed here via RAII

        std::error_code renameError;
        std::filesystem::rename(tempPath, targetPath, renameError);
        if (renameError)
        {
            // Windows refuses to overwrite an existing file on rename.
            std::error_code removeError;
            std::filesystem::remove(targetPath, removeError);
            renameError.clear();
            std::filesystem::rename(tempPath, targetPath, renameError);
            if (renameError)
            {
                std::filesystem::remove(tempPath, removeError);
                lattice::logDebug << "Error: Failed to replace settings file: "
                                  << renameError.message();
                return;
            }
        }

        lattice::logDebug << "Devices successfully added to settings file.";
    }
    catch (nlohmann::json::exception &e)
    {
        lattice::logDebug << "Error processing JSON: " << e.what();
    }
    catch (std::exception &e)
    {
        lattice::logDebug << "Error adding devices to settings: " << e.what();
    }
}
