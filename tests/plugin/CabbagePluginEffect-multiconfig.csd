<Cabbage>
{
    "pluginId": "cabbagevalidator",
    "widgets": [
        {
            "type": "form",
            "caption": "Cabbage Validator",
            "size": { "width": 400, "height": 300 }
        }
    ],
    "channelConfig": [
        { "name": "Quad", "ins": "4", "outs": "4" },
        { "name": "Stereo", "ins": "2", "outs": "2" }
    ]
}
</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 4
nchnls_i = 4
0dbfs = 1

; Minimal four-channel pass-through used by the plugin validators.
instr 1
    a1 inch 1
    a2 inch 2
    a3 inch 3
    a4 inch 4
    out a1, a2, a3, a4
endin
</CsInstruments>
<CsScore>
i1 0 3600
</CsScore>
</CsoundSynthesizer>
