// Minimal AUv2 host used by tools/ci/run_au_midi_output.py.
//
// Loads an installed component by (manufacturer, type, subtype), registers an
// AU MIDI output callback, renders a few blocks, and fails unless a note-on
// and note-off for MIDI note 60 reach the host callback.

#include <AudioToolbox/AudioToolbox.h>
#include <AudioUnit/AudioUnit.h>
#include <CoreMIDI/CoreMIDI.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

typedef struct {
    int noteOn;
    int noteOff;
    int note;
    int events;
} MidiState;

static OSStatus midiOutputCallback(void *inRefCon,
                                   const AudioTimeStamp *inTimeStamp,
                                   UInt32 inBusNumber,
                                   const MIDIPacketList *inPacketList) {
    (void)inTimeStamp;
    (void)inBusNumber;
    MidiState *state = (MidiState *)inRefCon;
    const MIDIPacket *packet = &inPacketList->packet[0];
    for (UInt32 i = 0; i < inPacketList->numPackets; ++i) {
        for (UInt16 j = 0; j + 2 < packet->length; j += 3) {
            const unsigned char *b = packet->data + j;
            if (b[0] == 0xF0 || b[0] == 0xF7) {
                continue;
            }
            if ((b[0] & 0xF0) == 0x90 && b[2] > 0) {
                state->noteOn++;
                state->note = b[1];
                state->events++;
            } else if ((b[0] & 0xF0) == 0x80 || ((b[0] & 0xF0) == 0x90 && b[2] == 0)) {
                state->noteOff++;
                state->events++;
            }
        }
        packet = MIDIPacketNext(packet);
    }
    return noErr;
}

static FourCharCode fourCharCode(const char *s) {
    return ((FourCharCode)(unsigned char)s[0] << 24) |
           ((FourCharCode)(unsigned char)s[1] << 16) |
           ((FourCharCode)(unsigned char)s[2] << 8) |
           (FourCharCode)(unsigned char)s[3];
}

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: %s <manufacturer> <type> <subtype> [render_blocks]\n", argv[0]);
        return 2;
    }
    const FourCharCode manu = fourCharCode(argv[1]);
    const FourCharCode type = fourCharCode(argv[2]);
    const FourCharCode subtype = fourCharCode(argv[3]);
    const int blocks = argc > 4 ? atoi(argv[4]) : 120;

    AudioComponentDescription desc = {0};
    desc.componentType = type;
    desc.componentSubType = subtype;
    desc.componentManufacturer = manu;
    desc.componentFlags = 0;
    desc.componentFlagsMask = 0;

    // The Component Manager may need a moment to notice a freshly copied
    // bundle after AudioComponentRegistrar has been restarted.
    AudioComponent comp = NULL;
    for (int attempt = 0; attempt < 100 && !comp; ++attempt) {
        comp = AudioComponentFindNext(NULL, &desc);
        if (!comp) {
            usleep(100000);
        }
    }
    if (!comp) {
        fprintf(stderr, "component not found: %s/%s/%s\n", argv[2], argv[3], argv[1]);
        return 3;
    }

    AudioComponentInstance unit = NULL;
    OSStatus err = AudioComponentInstanceNew(comp, &unit);
    if (err != noErr) {
        fprintf(stderr, "AudioComponentInstanceNew failed: %d\n", (int)err);
        return 4;
    }

    AudioStreamBasicDescription fmt = {0};
    fmt.mSampleRate = 44100.0;
    fmt.mFormatID = kAudioFormatLinearPCM;
    fmt.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked | kAudioFormatFlagIsNonInterleaved;
    fmt.mFramesPerPacket = 1;
    fmt.mChannelsPerFrame = 2;
    fmt.mBitsPerChannel = 32;
    fmt.mBytesPerFrame = 4;
    fmt.mBytesPerPacket = 4;

    // Try both main scopes; a note-only plugin may not expose an input bus.
    AudioUnitSetProperty(unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &fmt, sizeof(fmt));
    err = AudioUnitSetProperty(unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0, &fmt, sizeof(fmt));
    if (err != noErr) {
        fprintf(stderr, "set output format failed: %d\n", (int)err);
    }

    MidiState state = {0};
    AUMIDIOutputCallbackStruct cb = {0};
    cb.midiOutputCallback = midiOutputCallback;
    cb.userData = &state;
    err = AudioUnitSetProperty(unit, kAudioUnitProperty_MIDIOutputCallback, kAudioUnitScope_Global, 0, &cb, sizeof(cb));
    if (err != noErr) {
        fprintf(stderr, "set MIDI callback failed: %d\n", (int)err);
    }

    err = AudioUnitInitialize(unit);
    if (err != noErr) {
        fprintf(stderr, "AudioUnitInitialize failed: %d\n", (int)err);
        AudioComponentInstanceDispose(unit);
        return 5;
    }

    const UInt32 frames = 512;
    float *left = (float *)calloc(frames, sizeof(float));
    float *right = (float *)calloc(frames, sizeof(float));
    // AudioBufferList has room for one AudioBuffer; allocate the second too.
    AudioBufferList *abl = (AudioBufferList *)calloc(1, sizeof(AudioBufferList) + sizeof(AudioBuffer));
    abl->mNumberBuffers = 2;
    abl->mBuffers[0].mNumberChannels = 1;
    abl->mBuffers[0].mDataByteSize = frames * sizeof(float);
    abl->mBuffers[0].mData = left;
    abl->mBuffers[1].mNumberChannels = 1;
    abl->mBuffers[1].mDataByteSize = frames * sizeof(float);
    abl->mBuffers[1].mData = right;

    AudioTimeStamp ts = {0};
    ts.mFlags = kAudioTimeStampSampleTimeValid;
    for (int i = 0; i < blocks; ++i) {
        AudioUnitRenderActionFlags flags = 0;
        ts.mSampleTime = (Float64)i * frames;
        err = AudioUnitRender(unit, &flags, &ts, 0, frames, abl);
        if (err != noErr) {
            fprintf(stderr, "AudioUnitRender failed at block %d: %d\n", i, (int)err);
            break;
        }
    }

    AudioUnitUninitialize(unit);
    AudioComponentInstanceDispose(unit);
    free(abl);
    free(left);
    free(right);

    printf("midi events=%d noteOn=%d noteOff=%d note=%d\n",
           state.events, state.noteOn, state.noteOff, state.note);
    return (state.noteOn > 0 && state.noteOff > 0 && state.note == 60) ? 0 : 1;
}
