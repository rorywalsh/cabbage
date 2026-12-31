<Cabbage>
{
    "pluginId": "cabbageauvalidator",
    "widgets": [
        {
            "type": "form",
            "caption": "AU MIDI Output Test",
            "size": { "width": 320, "height": 200 }
        }
    ],
    "channelConfig": [
        { "name": "Stereo", "ins": "2", "outs": "2" }
    ]
}
</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d -Q0
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
nchnls_i = 2
0dbfs = 1

; Emit a short MIDI note so the AU host's MIDI output callback receives
; note-on and note-off events.
instr 1
    noteondur 1, 60, 100, 0.05
endin
</CsInstruments>
<CsScore>
i1 0 0.12
</CsScore>
</CsoundSynthesizer>
