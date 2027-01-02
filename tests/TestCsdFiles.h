#pragma once
#include <string>

namespace TestCsdFiles {

const std::string quadPassThrough = R"(
<Cabbage>
{
    "widgets": [
        {"type": "form", "caption": "Quad Pass Through", "size": {"width": 320.0, "height": 200.0}}
    ],
    "channelConfig": [
        {"name": "Quad", "ins": "4", "outs": "4"}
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
)";

const std::string basicOscillator = R"(
<Cabbage>[
{"type": "form", "caption": "Dummy Example", "size": {"width": 360.0, "height": 460.0}, "guiMode": "queue", "pluginId": "def1"}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    aout oscili 0.1, 440
    outs aout, aout
endin
</CsInstruments>
<CsScore>
i 1 0 10
</CsScore>
</CsoundSynthesizer>
)";

const std::string rotarySliders = R"(
<Cabbage>[
{"type": "form", "caption": "Slider Example", "size": {"width": 360.0, "height": 460.0}, "guiMode": "queue", "pluginId": "def1"},
{"type": "rotarySlider", "bounds": {"left": 20.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "harmonic1", "range": {"min": 0.0, "max": 1.0,  "defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "rotarySlider", "bounds": {"left": 100.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "harmonic2", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "rotarySlider", "bounds": {"left": 180.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "harmonic3", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "rotarySlider", "bounds": {"left": 260.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "harmonic4", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "rotarySlider", "bounds": {"left": 20.0, "top": 100.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "harmonic5", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "rotarySlider", "bounds": {"left": 100.0, "top": 100.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "harmonic6", "range": {"min": 0.0, "max": 1.0,"defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "rotarySlider", "bounds": {"left": 180.0, "top": 100.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "harmonic7", "range": {"min": 0.0, "max": 1.0,"defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "rotarySlider", "bounds": {"left": 260.0, "top": 100.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "harmonic8", "range": {"min": 0.0, "max": 1.0,"defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
; Initialize the global variables. 
ksmps = 1
nchnls = 2
0dbfs = 1

; Rory Walsh 2021 
;
; License: CC0 1.0 Universal
; You can copy, modify, and distribute this file, 
; even for commercial purposes, all without asking permission. 

instr 1   
    printf("Harmonic1 value: %f\n", cabbageGetValue:k("harmonic1"), cabbageGetValue:k("harmonic1"))
    printf("Harmonic2 value: %f\n", cabbageGetValue:k("harmonic2"), cabbageGetValue:k("harmonic2"))
    printf("Harmonic3 value: %f\n", cabbageGetValue:k("harmonic3"), cabbageGetValue:k("harmonic3"))
    printf("Harmonic4 value: %f\n", cabbageGetValue:k("harmonic4"), cabbageGetValue:k("harmonic4"))
    printf("Harmonic5 value: %f\n", cabbageGetValue:k("harmonic5"), cabbageGetValue:k("harmonic5"))
    printf("Harmonic6 value: %f\n", cabbageGetValue:k("harmonic6"), cabbageGetValue:k("harmonic6"))
    printf("Harmonic7 value: %f\n", cabbageGetValue:k("harmonic7"), cabbageGetValue:k("harmonic7"))
    printf("Harmonic8 value: %f\n", cabbageGetValue:k("harmonic8"), cabbageGetValue:k("harmonic8"))
endin       

</CsInstruments>
<CsScore>
;causes Csound to run for about 7000 years...
f0 z
;starts instrument 1 and runs it for a week
i1 0 z
</CsScore>
</CsoundSynthesizer>

)";

const std::string cabbageSet = R"(
<Cabbage>[
{"type": "form", "caption": "Slider Example", "size": {"width": 360.0, "height": 460.0}, "guiMode": "queue", "pluginId": "def1"}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
; Initialize the global variables. 
ksmps = 1
nchnls = 2
0dbfs = 1

; Rory Walsh 2021 
;
; License: CC0 1.0 Universal
; You can copy, modify, and distribute this file, 
; even for commercial purposes, all without asking permission. 

instr 1   
    cabbageSet "dummy", "colour.fill", "222222"
    cabbageSet "dummy", "text", "Hello from Csound!"
    cabbageSetValue "dummy", oscili:k(1, 10)
endin           

</CsInstruments>
<CsScore>
;causes Csound to run for about 7000 years...
;starts instrument 1 and runs it for a week
i1 0 .1
</CsScore>
</CsoundSynthesizer>

)";
const std::string cabbageJson = R"(
<Cabbage>[
{"type": "form", "caption": "JSON Opcode Test", "size": {"width": 360.0, "height": 460.0}, "guiMode": "queue", "pluginId": "def1"}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    Sdoc = "{\"name\":\"test\",\"freq\":440,\"strnum\":\"42\",\"amp\":0.5,\"ok\":true,\"nothing\":null,\"tags\":[\"a\",\"b\",\"c\"],\"gains\":[1,2.5,3],\"nodes\":[{\"id\":\"n1\",\"params\":{\"rate\":2.5}}]}"

    Swave cabbageJsonGet Sdoc, "name"
    cabbageSet "ps_wave", "label.text", Swave
    Smiss cabbageJsonGet Sdoc, "nodes.5.nope"
    cabbageSet "ps_miss", "label.text", Smiss
    Samp cabbageJsonGet Sdoc, "amp"
    cabbageSet "ps_amp", "label.text", Samp
    Stags[] cabbageJsonGet Sdoc, "tags"
    cabbageSet "ps_tag0", "label.text", Stags[0]
    cabbageSet "ps_tag2", "label.text", Stags[2]
    Stype_rate cabbageJsonType Sdoc, "nodes.0.params.rate"
    cabbageSet "ps_type_rate", "label.text", Stype_rate
    Stype_tags cabbageJsonType Sdoc, "tags"
    cabbageSet "ps_type_tags", "label.text", Stype_tags
    Stype_nothing cabbageJsonType Sdoc, "nothing"
    cabbageSet "ps_type_nothing", "label.text", Stype_nothing
    Stype_miss cabbageJsonType Sdoc, "nope"
    cabbageSet "ps_type_miss", "label.text", Stype_miss

    Sset cabbageJsonSet Sdoc, "nodes.0.params.rate", 99
    Snewrate cabbageJsonGet Sset, "nodes.0.params.rate"
    cabbageSet "ps_newrate", "label.text", Snewrate
    Sset2 cabbageJsonSet Sdoc, "brand.new.path", "hi"
    Snewpath cabbageJsonGet Sset2, "brand.new.path"
    cabbageSet "ps_newpath", "label.text", Snewpath
    Ssetf cabbageJsonSet Sdoc, "freq", 880
    Snewfreq cabbageJsonGet Ssetf, "freq"
    cabbageSet "ps_newfreq", "label.text", Snewfreq

    Sbad cabbageJsonGet "{oops", "a"
    cabbageSet "ps_bad", "label.text", Sbad

    irate cabbageJsonGet Sdoc, "nodes.0.params.rate"
    cabbageSetValue "pr_rate", irate
    istrnum cabbageJsonGet Sdoc, "strnum"
    cabbageSetValue "pr_strnum", istrnum
    ibool cabbageJsonGet Sdoc, "ok"
    cabbageSetValue "pr_bool", ibool
    imiss cabbageJsonGet Sdoc, "nope"
    cabbageSetValue "pr_miss", imiss
    ihas1 cabbageJsonHas Sdoc, "nodes.0.id"
    cabbageSetValue "pr_has1", ihas1
    ihasnull cabbageJsonHas Sdoc, "nothing"
    cabbageSetValue "pr_hasnull", ihasnull
    ihas0 cabbageJsonHas Sdoc, "nope"
    cabbageSetValue "pr_has0", ihas0
    ilen cabbageJsonLen Sdoc, "nodes"
    cabbageSetValue "pr_len", ilen
    ilenobj cabbageJsonLen Sdoc, "nodes.0.params"
    cabbageSetValue "pr_lenobj", ilenobj
    ilen0 cabbageJsonLen Sdoc, "nope"
    cabbageSetValue "pr_len0", ilen0
    iempty lenarray Stags
    cabbageSetValue "pr_taglen", iempty
    StagsE[] cabbageJsonGet Sdoc, "name"
    iemptyE lenarray StagsE
    cabbageSetValue "pr_emptyarr", iemptyE

    kfreq cabbageJsonGet Sdoc, "freq"
    cabbageSetValue "pr_freq", kfreq
    kgains[] cabbageJsonGet Sdoc, "gains"
    cabbageSetValue "pr_gain1", kgains[1]
    kcount init 0
    kcount += 1
    SdocA = "{\"v\":0}"
    SdocB = "{\"v\":1}"
    Sdoc2 = kcount % 2 == 0 ? SdocA : SdocB
    Strig, kT cabbageJsonGet Sdoc2, "v"
    kfires init 0
    if kT == 1 then
        kfires += 1
    endif
    cabbageSetValue "pr_trigfires", kfires
endin

</CsInstruments>
<CsScore>
i1 0 1
</CsScore>
</CsoundSynthesizer>

)";
const std::string cabbageJsonFunc = R"(
<Cabbage>[
{"type": "form", "caption": "JSON Functional Syntax Probe", "size": {"width": 360.0, "height": 460.0}, "guiMode": "queue", "pluginId": "def1"}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    doc:S = "{\"name\":\"test\",\"freq\":440,\"tags\":[\"a\",\"b\"]}"
    wave:S = cabbageJsonGet(doc, "name")
    cabbageSet "ps_fwave", "label.text", wave
    len:i = cabbageJsonLen(doc, "tags")
    cabbageSetValue "pr_flen", len
    type:S = cabbageJsonType(doc, "freq")
    cabbageSet "ps_ftype", "label.text", type
    has:i = cabbageJsonHas(doc, "name")
    cabbageSetValue "pr_fhas", has
    freq:k = cabbageJsonGet(doc, "freq")
    cabbageSetValue "pr_ffreq", freq
    doc2:S = cabbageJsonSet(doc, "freq", 880)
    newfreq:i = cabbageJsonGet(doc2, "freq")
    cabbageSetValue "pr_fnewfreq", newfreq
    id:S, trig:k = cabbageJsonGet(doc, "name")
    cabbageSet trig, "ps_fid", "label.text", id
    fires:k init 0
    if trig == 1 then
        fires = 1
    endif
    cabbageSetValue "pr_ftrigseen", fires
endin

</CsInstruments>
<CsScore>
i1 0 1
</CsScore>
</CsoundSynthesizer>

)";

// Struct-only coverage for the cabbageGetValue trigger forms
// (res:CabbageNumTrig / res:CabbageStrTrig). Trigger history lives in the
// process-wide memo shared with the legacy forms, so a side-by-side pairing
// would let only the first reader of each key observe the edge; the struct
// forms are therefore the SOLE readers here and are checked against
// independently computed expectations (unseen key fires iff non-zero /
// non-empty, then on change only). Mismatches publish via cabbageSetValue.
const std::string trigStructs = R"(
<Cabbage>[
{"type": "form", "caption": "Trig Structs", "size": {"width": 360.0, "height": 200.0}, "guiMode": "queue", "pluginId": "def1"},
{"type": "label", "channels": [{"event": "valueChanged", "id": "tslbl"}], "bounds": {"left": 10.0, "top": 10.0, "width": 300.0, "height": 30.0}, "text": "struct trigger comparison"}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    kCnt init 0
    kCnt = kCnt + 1

    ; numeric channel steps 0 -> 1 -> 2 every 4 k-cycles
    kMod = kCnt % 12
    kPhas = 0
    if kMod >= 4 && kMod < 8 then
        kPhas = 1
    elseif kMod >= 8 then
        kPhas = 2
    endif
    chnset kPhas, "tsIn"

    ; string channel alternates every 4 k-cycles (S assignment inside a k-branch
    ; is lowered to init-time only; a k-conditional S expression re-evaluates)
    Stmp = kCnt % 8 < 4 ? "hello" : "world"
    chnset Stmp, "tsStr"

    ; --- struct forms are the SOLE readers: a second (legacy) reader on
    ; the same channel would consume the shared-memo edge first
    numRes:CabbageNumTrig cabbageGetValue "tsIn"
    strRes:CabbageStrTrig cabbageGetValue "tsStr"

    ; --- independent expectation under shared-memo semantics.
    ; k-rate S variables do not track across cycles (a plain S copy does
    ; not re-execute), so the string expectation is derived purely from
    ; the k-cycle counter: Stmp reads "hello" exactly when kCnt % 8 < 4,
    ; hence an edge lands on kCnt % 8 == 0 or 4. kFirst marks the first
    ; k-cycle, where the unseen memo key fires because "hello" is
    ; non-empty — mirroring the numeric expectation below.
    kFirst init 1
    kPrevPhas init -1
    kExpNumTrig = 0
    if kFirst == 1 && kPhas != 0 then
        kExpNumTrig = 1
    elseif kFirst == 0 && kPhas != kPrevPhas then
        kExpNumTrig = 1
    endif
    kMod8 = kCnt % 8
    kExpStrTrig = 0
    if kFirst == 1 && strcmpk(Stmp, "") != 0 then
        kExpStrTrig = 1
    elseif kFirst == 0 && (kMod8 == 0 || kMod8 == 4) then
        kExpStrTrig = 1
    endif

    kNumErr init 0
    if numRes.val != kPhas || numRes.trig != kExpNumTrig then
        kNumErr = kNumErr + 1
    endif
    kStrErr init 0
    if strcmpk(strRes.val, Stmp) != 0 || strRes.trig != kExpStrTrig then
        kStrErr = kStrErr + 1
    endif
    kFirst = 0
    kPrevPhas = kPhas

    ; the struct forms must actually fire (drives the > 0 assertions)
    kNumTrigStruct init 0
    kNumTrigStruct = kNumTrigStruct + numRes.trig
    kStrTrigStruct init 0
    kStrTrigStruct = kStrTrigStruct + strRes.trig

    kCycles init 0
    kCycles = kCycles + 1

    cabbageSetValue "tsNumErr", kNumErr
    cabbageSetValue "tsStrErr", kStrErr
    cabbageSetValue "tsNumTrigStruct", kNumTrigStruct
    cabbageSetValue "tsStrTrigStruct", kStrTrigStruct
    cabbageSetValue "tsCycles", kCycles
endin

</CsInstruments>
<CsScore>
i1 0 10
</CsScore>
</CsoundSynthesizer>

)";

// Struct-only coverage for the widget-property and JSON trigger forms
// (cabbageGet / cabbageJsonGet). These two share the process-wide
// TriggerMemo with their legacy siblings, so a side-by-side pairing in one
// run would let only the first reader of each key observe the edge; this CSD
// therefore exercises the struct forms alone against known expected values.
const std::string trigStructsSolo = R"(
<Cabbage>[
{"type": "form", "caption": "Trig Struct Solo", "size": {"width": 360.0, "height": 220.0}, "guiMode": "queue", "pluginId": "def2"},
{"type": "textEditor", "channels": [{"event": "valueChanged", "id": "twg1"}], "bounds": {"left": 10.0, "top": 10.0, "width": 200.0, "height": 40.0}, "text": "alpha", "readOnly": 1.0, "wrap": 1.0, "scrollbars": 1.0}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    ; widget property form: fires on first sight and when instr 2 changes the text
    propRes:CabbageStrTrig cabbageGet "twg1", "text"
    kPropFires init 0
    if propRes.trig == 1 then
        kPropFires = kPropFires + 1
    endif
    kPropIsBeta init 0
    if strcmpk(propRes.val, "beta") == 0 then
        kPropIsBeta = 1
    endif

    ; JSON form: document alternates every 4 k-cycles, value must track it
    kJCnt init 0
    kJCnt = kJCnt + 1
    Sja = "{\"v\":\"zero\"}"
    Sjb = "{\"v\":\"one\"}"
    Sjd = kJCnt % 8 < 4 ? Sja : Sjb
    jsonRes:CabbageStrTrig cabbageJsonGet Sjd, "v"
    kJsonFires init 0
    if jsonRes.trig == 1 then
        kJsonFires = kJsonFires + 1
    endif
    kJsonErr init 0
    if kJCnt % 8 < 4 then
        if strcmpk(jsonRes.val, "zero") != 0 then
            kJsonErr = kJsonErr + 1
        endif
    else
        if strcmpk(jsonRes.val, "one") != 0 then
            kJsonErr = kJsonErr + 1
        endif
    endif

    kCycles init 0
    kCycles = kCycles + 1

    cabbageSetValue "twgPropFires", kPropFires
    cabbageSetValue "twgPropIsBeta", kPropIsBeta
    cabbageSetValue "twgJsonFires", kJsonFires
    cabbageSetValue "twgJsonErr", kJsonErr
    cabbageSetValue "twgCycles", kCycles
endin

instr 2
    cabbageSet "twg1", "text", "beta"
endin

</CsInstruments>
<CsScore>
i1 0 10
i2 1 1
</CsScore>
</CsoundSynthesizer>

)";
const std::string widgetIdsAndWidget = R"(
<Cabbage>[
{"type": "form", "caption": "Widget Ids Example", "size": {"width": 360.0, "height": 460.0}, "guiMode": "queue", "pluginId": "def1"},
{"type": "rotarySlider", "bounds": {"left": 20.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "widA", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "rotarySlider", "bounds": {"left": 100.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "widB", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "button", "bounds": {"left": 180.0, "top": 20.0, "width": 117.0, "height": 30.0}, "channels": [{"id": "widC", "event": "valueChanged"}], "style": {"off": {"backgroundColor": "#993d00", "textColor": "#ffffff"}}},
{"type": "groupBox", "id": "grp", "bounds": {"left": 20.0, "top": 120.0, "width": 320.0, "height": 120.0}, "children": [
{"type": "rotarySlider", "bounds": {"left": 20.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "childKnob", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]}
]}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    ids:S[] = cabbageGetWidgetIds()
    rot:S[] = cabbageGetWidgetIds("type", "rotarySlider")
    glob:S[] = cabbageGetWidgetIds("type", "*Slider")
    wid:S[] = cabbageGetWidgetIds("channels.0.id", "wid*")
    col:S[] = cabbageGetWidgetIds("style.off.backgroundColor", "#99*")
    json:S = cabbageGetWidget("widA")
    miss:S = cabbageGetWidget("noSuchWidget")

    count:i = lenarray(ids)
    cabbageSetValue("res_allCount", count)
    joined:S = ""
    idx:i = 0
    while idx < count do
        joined = strcat(joined, ids[idx])
        joined = strcat(joined, ",")
        idx += 1
    od
    cabbageSet("res_allIds", "label.text", joined)

    rotCount:i = lenarray(rot)
    cabbageSetValue("res_rotCount", rotCount)
    globCount:i = lenarray(glob)
    cabbageSetValue("res_globCount", globCount)
    widCount:i = lenarray(wid)
    cabbageSetValue("res_widCount", widCount)
    colCount:i = lenarray(col)
    cabbageSetValue("res_colCount", colCount)

    cabbageSet("res_json", "label.text", json)
    cabbageSet("res_miss", "label.text", miss)
endin

</CsInstruments>
<CsScore>
i1 0 1
</CsScore>
</CsoundSynthesizer>

)";
// Value round-trip: cabbageSetValue writes each channel's control-channel
// value at init time; a later instrument reads them back with cabbageGetValue
// at both i-time and k-time and publishes mismatch counts. Values are chosen
// to be exactly representable in float (0.25, 0.5, 0.75, 1, 2, 3) so the
// comparisons need no epsilon.
const std::string valueRoundTrip = R"(
<Cabbage>[
{"type": "form", "caption": "Value Round Trip", "size": {"width": 400.0, "height": 360.0}, "guiMode": "queue", "pluginId": "def1"},
{"type": "rotarySlider", "bounds": {"left": 20.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "rt1", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "horizontalSlider", "bounds": {"left": 120.0, "top": 20.0, "width": 200.0, "height": 40.0}, "channels": [{"event": "valueChanged", "id": "hs1", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "verticalSlider", "bounds": {"left": 340.0, "top": 20.0, "width": 40.0, "height": 120.0}, "channels": [{"event": "valueChanged", "id": "vs1", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "numberSlider", "bounds": {"left": 20.0, "top": 120.0, "width": 200.0, "height": 40.0}, "channels": [{"event": "valueChanged", "id": "ns1", "range": {"min": 0.0, "max": 10.0, "defaultValue": 0.0, "skew": 1.0, "increment": 0.001}}]},
{"type": "button", "bounds": {"left": 240.0, "top": 120.0, "width": 80.0, "height": 30.0}, "channels": [{"id": "bt1", "event": "valueChanged", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0}}]},
{"type": "checkBox", "bounds": {"left": 20.0, "top": 180.0, "width": 120.0, "height": 30.0}, "channels": [{"id": "cb1", "event": "valueChanged", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0}}]},
{"type": "optionButton", "bounds": {"left": 160.0, "top": 180.0, "width": 100.0, "height": 30.0}, "channels": [{"id": "ob1", "event": "valueChanged", "range": {"min": 0.0, "max": 2.0, "defaultValue": 0.0}}], "items": ["a", "b", "c"]},
{"type": "comboBox", "bounds": {"left": 280.0, "top": 180.0, "width": 120.0, "height": 30.0}, "channels": [{"id": "cm1", "event": "valueChanged", "range": {"min": 0.0, "max": 2.0, "defaultValue": 0.0}}], "items": ["a", "b", "c"]},
{"type": "listBox", "bounds": {"left": 20.0, "top": 230.0, "width": 120.0, "height": 90.0}, "channels": [{"id": "lb1", "event": "valueChanged", "range": {"min": 0.0, "max": 2.0, "defaultValue": 0.0}}], "items": ["a", "b", "c"]}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    ; set each channel to a distinct, in-range value at init time
    cabbageSetValue "rt1", 0.25
    cabbageSetValue "hs1", 0.5
    cabbageSetValue "vs1", 0.75
    cabbageSetValue "ns1", 3
    cabbageSetValue "bt1", 1
    cabbageSetValue "cb1", 1
    cabbageSetValue "ob1", 2
    cabbageSetValue "cm1", 1
    cabbageSetValue "lb1", 2
endin

instr 2
    ; --- i-time reads ---
    iErr init 0
    iRt cabbageGetValue "rt1"
    iErr += (iRt != 0.25 ? 1 : 0)
    iHs cabbageGetValue "hs1"
    iErr += (iHs != 0.5 ? 1 : 0)
    iVs cabbageGetValue "vs1"
    iErr += (iVs != 0.75 ? 1 : 0)
    iNs cabbageGetValue "ns1"
    iErr += (iNs != 3 ? 1 : 0)
    iBt cabbageGetValue "bt1"
    iErr += (iBt != 1 ? 1 : 0)
    iCb cabbageGetValue "cb1"
    iErr += (iCb != 1 ? 1 : 0)
    iOb cabbageGetValue "ob1"
    iErr += (iOb != 2 ? 1 : 0)
    iCm cabbageGetValue "cm1"
    iErr += (iCm != 1 ? 1 : 0)
    iLb cabbageGetValue "lb1"
    iErr += (iLb != 2 ? 1 : 0)
    cabbageSetValue "res_iErr", iErr

    ; --- k-time reads (same checks every k-cycle) ---
    kErr init 0
    kRt cabbageGetValue "rt1"
    kErr += (kRt != 0.25 ? 1 : 0)
    kHs cabbageGetValue "hs1"
    kErr += (kHs != 0.5 ? 1 : 0)
    kVs cabbageGetValue "vs1"
    kErr += (kVs != 0.75 ? 1 : 0)
    kNs cabbageGetValue "ns1"
    kErr += (kNs != 3 ? 1 : 0)
    kBt cabbageGetValue "bt1"
    kErr += (kBt != 1 ? 1 : 0)
    kCb cabbageGetValue "cb1"
    kErr += (kCb != 1 ? 1 : 0)
    kOb cabbageGetValue "ob1"
    kErr += (kOb != 2 ? 1 : 0)
    kCm cabbageGetValue "cm1"
    kErr += (kCm != 1 ? 1 : 0)
    kLb cabbageGetValue "lb1"
    kErr += (kLb != 2 ? 1 : 0)

    kCycles init 0
    kCycles += 1
    cabbageSetValue "res_kErr", kErr
    cabbageSetValue "res_cycles", kCycles
endin

</CsInstruments>
<CsScore>
i1 0 0.1
i2 0.5 10
</CsScore>
</CsoundSynthesizer>

)";

// Property round-trip: cabbageSet writes widget-JSON properties at init time;
// a later instrument reads them back with cabbageGet at i-time (numeric and
// string) and k-time (numeric). String property reads use the i-time S form;
// k-time string reads go through the trigger (Sk) form and are covered by
// trigStructsSolo, so they are not repeated here.
const std::string propertyRoundTrip = R"(
<Cabbage>[
{"type": "form", "caption": "Property Round Trip", "size": {"width": 400.0, "height": 360.0}, "guiMode": "queue", "pluginId": "def2"},
{"type": "rotarySlider", "bounds": {"left": 20.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"event": "valueChanged", "id": "prt", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0}}], "label": {"text": "A"}},
{"type": "horizontalSlider", "bounds": {"left": 120.0, "top": 20.0, "width": 200.0, "height": 40.0}, "channels": [{"event": "valueChanged", "id": "phs", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0}}], "label": {"text": "B"}},
{"type": "verticalSlider", "bounds": {"left": 340.0, "top": 20.0, "width": 40.0, "height": 120.0}, "channels": [{"event": "valueChanged", "id": "pvs", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0}}], "label": {"text": "C"}},
{"type": "checkBox", "bounds": {"left": 20.0, "top": 120.0, "width": 120.0, "height": 30.0}, "channels": [{"id": "pcb", "event": "valueChanged", "range": {"min": 0.0, "max": 1.0, "defaultValue": 0.0}}], "label": {"text": "D"}},
{"type": "label", "bounds": {"left": 20.0, "top": 170.0, "width": 200.0, "height": 30.0}, "channels": [{"id": "plbl"}], "label": {"text": "E"}}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    ; set numeric (bounds.left) and string (label.text) properties at init time
    cabbageSet "prt", "bounds.left", 111
    cabbageSet "prt", "label.text", "newA"
    cabbageSet "phs", "bounds.left", 222
    cabbageSet "phs", "label.text", "newB"
    cabbageSet "pvs", "bounds.left", 333
    cabbageSet "pvs", "label.text", "newC"
    cabbageSet "pcb", "bounds.left", 444
    cabbageSet "pcb", "label.text", "newD"
    cabbageSet "plbl", "bounds.left", 555
    cabbageSet "plbl", "label.text", "newE"
endin

instr 2
    ; --- i-time reads ---
    iErr init 0
    iRl cabbageGet "prt", "bounds.left"
    iErr += (iRl != 111 ? 1 : 0)
    iHl cabbageGet "phs", "bounds.left"
    iErr += (iHl != 222 ? 1 : 0)
    iVl cabbageGet "pvs", "bounds.left"
    iErr += (iVl != 333 ? 1 : 0)
    iCl cabbageGet "pcb", "bounds.left"
    iErr += (iCl != 444 ? 1 : 0)
    iLl cabbageGet "plbl", "bounds.left"
    iErr += (iLl != 555 ? 1 : 0)
    SRt cabbageGet "prt", "label.text"
    iErr += (strcmp(SRt, "newA") != 0 ? 1 : 0)
    SHs cabbageGet "phs", "label.text"
    iErr += (strcmp(SHs, "newB") != 0 ? 1 : 0)
    SVs cabbageGet "pvs", "label.text"
    iErr += (strcmp(SVs, "newC") != 0 ? 1 : 0)
    SCb cabbageGet "pcb", "label.text"
    iErr += (strcmp(SCb, "newD") != 0 ? 1 : 0)
    SLb cabbageGet "plbl", "label.text"
    iErr += (strcmp(SLb, "newE") != 0 ? 1 : 0)
    cabbageSetValue "res_iErr", iErr

    ; --- k-time reads (numeric only) ---
    kErr init 0
    kRl cabbageGet "prt", "bounds.left"
    kErr += (kRl != 111 ? 1 : 0)
    kHl cabbageGet "phs", "bounds.left"
    kErr += (kHl != 222 ? 1 : 0)
    kVl cabbageGet "pvs", "bounds.left"
    kErr += (kVl != 333 ? 1 : 0)
    kCl cabbageGet "pcb", "bounds.left"
    kErr += (kCl != 444 ? 1 : 0)
    kLl cabbageGet "plbl", "bounds.left"
    kErr += (kLl != 555 ? 1 : 0)

    kCycles init 0
    kCycles += 1
    cabbageSetValue "res_kErr", kErr
    cabbageSetValue "res_cycles", kCycles
endin

</CsInstruments>
<CsScore>
i1 0 0.1
i2 0.5 10
</CsScore>
</CsoundSynthesizer>

)";

const std::string stringSessionState = R"(
<Cabbage>[
{"type": "form", "caption": "String Session State", "size": {"width": 360.0, "height": 220.0}, "guiMode": "queue", "pluginId": "sstr"},
{"type": "comboBox", "bounds": {"left": 10.0, "top": 10.0, "width": 160.0, "height": 30.0}, "channels": [{"id": "presetCombo", "type": "string"}], "populate": {"fileType": ".json", "directories": ["fresh-presets"], "defaultLabel": "Load Preset"}, "automatable": false, "persistence": {"preset": false, "session": true}},
{"type": "textEditor", "bounds": {"left": 10.0, "top": 50.0, "width": 300.0, "height": 120.0}, "channels": [{"id": "notesEditor", "type": "string"}], "label": {"text": "Initial notes"}}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    cabbageSetValue "notesEditor", "Updated from Csound"
    cabbageSet "presetCombo", "label.text", "Synced combo text"
endin

</CsInstruments>
<CsScore>
i1 0 0.1
</CsScore>
</CsoundSynthesizer>

)";

const std::string stateData = R"(
<Cabbage>[
{"type": "form", "caption": "State Data", "size": {"width": 320.0, "height": 180.0}, "guiMode": "queue", "pluginId": "sdat"}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    S0 cabbageReadStateData
    cabbageSetValue "sd_empty", (strcmp(S0, "{}") == 0 ? 1 : 0)

    cabbageWriteStateData "{\"foo\":42,\"name\":\"cabbage\",\"items\":[1,2,3]}"
    S1 cabbageReadStateData
    SName cabbageJsonGet S1, "name"
    iFoo cabbageJsonGet S1, "foo"
    iHas cabbageJsonHas S1, "items"
    iLen cabbageJsonLen S1, "items"

    S2 cabbageJsonSet S1, "foo", 99
    S3 cabbageJsonSet S2, "nested.value", "ok"
    cabbageWriteStateData S3
    S4 cabbageReadStateData
    iFoo2 cabbageJsonGet S4, "foo"
    SType cabbageJsonType S4, "nested"

    ; Invalid JSON must not replace the existing state.
    cabbageWriteStateData "{bad json"
    S5 cabbageReadStateData
    iFoo3 cabbageJsonGet S5, "foo"

    cabbageSetValue "sd_name", (strcmp(SName, "cabbage") == 0 ? 1 : 0)
    cabbageSetValue "sd_foo", iFoo
    cabbageSetValue "sd_has", iHas
    cabbageSetValue "sd_len", iLen
    cabbageSetValue "sd_foo2", iFoo2
    cabbageSetValue "sd_nested", (strcmp(SType, "object") == 0 ? 1 : 0)
    cabbageSetValue "sd_foo3", iFoo3
endin

</CsInstruments>
<CsScore>
i1 0 1
</CsScore>
</CsoundSynthesizer>

)";

const std::string changedOpcode = R"(
<Cabbage>[
{"type": "form", "caption": "Changed Opcode Test", "size": {"width": 460.0, "height": 260.0}, "guiMode": "queue", "pluginId": "chng"},
{"type": "rotarySlider", "bounds": {"left": 10.0, "top": 10.0, "width": 70.0, "height": 70.0}, "channels": [{"id": "chA", "range": {"min": 0.0, "max": 10.0, "defaultValue": 1.0}}]},
{"type": "rotarySlider", "bounds": {"left": 90.0, "top": 10.0, "width": 70.0, "height": 70.0}, "channels": [{"id": "chB", "range": {"min": 0.0, "max": 10.0, "defaultValue": 2.0}}]},
{"type": "rotarySlider", "bounds": {"left": 170.0, "top": 10.0, "width": 70.0, "height": 70.0}, "channels": [{"id": "chC", "range": {"min": 0.0, "max": 10.0, "defaultValue": 0.0}}]},
{"type": "textEditor", "bounds": {"left": 10.0, "top": 90.0, "width": 100.0, "height": 30.0}, "channels": [{"id": "sA", "type": "string"}]},
{"type": "textEditor", "bounds": {"left": 120.0, "top": 90.0, "width": 100.0, "height": 30.0}, "channels": [{"id": "sB", "type": "string"}]},
{"type": "textEditor", "bounds": {"left": 10.0, "top": 130.0, "width": 100.0, "height": 30.0}, "channels": [{"id": "resName", "type": "string"}]},
{"type": "textEditor", "bounds": {"left": 120.0, "top": 130.0, "width": 100.0, "height": 30.0}, "channels": [{"id": "resNameLive", "type": "string"}]},
{"type": "textEditor", "bounds": {"left": 230.0, "top": 130.0, "width": 100.0, "height": 30.0}, "channels": [{"id": "resStrName", "type": "string"}]},
{"type": "textEditor", "bounds": {"left": 340.0, "top": 130.0, "width": 100.0, "height": 30.0}, "channels": [{"id": "resStrLive", "type": "string"}]}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    SChans:S[] init 3
    SChans[0] = "chA"
    SChans[1] = "chB"
    SChans[2] = "chC"
    SStr:S[] init 2
    SStr[0] = "sA"
    SStr[1] = "sB"
    SEmpty:S[] init 0

    SChanged, kTrig cabbageChanged SChans
    kIdx, kTrigIdx cabbageChanged SChans
    SStrChanged, kStrTrig cabbageChanged SStr
    kStrIdx, kStrTrigIdx cabbageChanged SStr
    SEmptyName, kEmptyNameTrig cabbageChanged SEmpty
    kEmptyIdx, kEmptyTrig cabbageChanged SEmpty
    SMissing:S[] init 1
    SMissing[0] = "neverCreated"
    SMissingName, kMissingNameTrig cabbageChanged SMissing
    kMissingIdx, kMissingTrig cabbageChanged SMissing

    kUpIdx, kUpTrig cabbageChanged SChans, 0.5, 0
    kDownIdx, kDownTrig cabbageChanged SChans, 0.5, 1
    kBothIdx, kBothTrig cabbageChanged SChans, 0.5, 2
    kDefIdx, kDefTrig cabbageChanged SChans, 0.5

    kAlways init 1
    kFirst init 1
    kFirstErr init 0
    if kFirst == 1 then
        if kTrig != 0 || kTrigIdx != 0 || kStrTrig != 0 || kStrTrigIdx != 0 || kUpTrig != 0 || kDownTrig != 0 || kBothTrig != 0 || kDefTrig != 0 then
            kFirstErr = 1
        endif
        kFirst = 0
    endif

    kEmptyErr init 0
    if kEmptyNameTrig != 0 || kEmptyTrig != 0 || kEmptyIdx != 0 then
        kEmptyErr = 1
    endif

    kNumNameCnt init 0
    kNumIdxCnt init 0
    kStrNameCnt init 0
    kStrIdxCnt init 0
    kUpCnt init 0
    kDownCnt init 0
    kBothCnt init 0
    kDefCnt init 0
    kLastIdx init 0
    kLastStrIdx init 0

    if kTrig == 1 then
        kNumNameCnt += 1
    endif
    if kTrigIdx == 1 then
        kNumIdxCnt += 1
        kLastIdx = kIdx
    endif
    if kStrTrig == 1 then
        kStrNameCnt += 1
    endif
    if kStrTrigIdx == 1 then
        kStrIdxCnt += 1
        kLastStrIdx = kStrIdx
    endif
    if kUpTrig == 1 then
        kUpCnt += 1
    endif
    if kDownTrig == 1 then
        kDownCnt += 1
    endif
    if kBothTrig == 1 then
        kBothCnt += 1
    endif
    if kDefTrig == 1 then
        kDefCnt += 1
    endif

    cabbageSetValue kTrig, "resName", SChanged
    cabbageSetValue kAlways, "resNameLive", SChanged
    cabbageSetValue kStrTrig, "resStrName", SStrChanged
    cabbageSetValue kAlways, "resStrLive", SStrChanged

    cabbageSetValue "resFirstErr", kFirstErr
    cabbageSetValue "resEmptyErr", kEmptyErr
    cabbageSetValue "resNumNameCnt", kNumNameCnt
    cabbageSetValue "resNumIdxCnt", kNumIdxCnt
    cabbageSetValue "resLastIdx", kLastIdx
    cabbageSetValue "resStrNameCnt", kStrNameCnt
    cabbageSetValue "resStrIdxCnt", kStrIdxCnt
    cabbageSetValue "resLastStrIdx", kLastStrIdx
    cabbageSetValue "resUpCnt", kUpCnt
    cabbageSetValue "resDownCnt", kDownCnt
    cabbageSetValue "resBothCnt", kBothCnt
    cabbageSetValue "resDefCnt", kDefCnt
endin

</CsInstruments>
<CsScore>
i1 0 10
</CsScore>
</CsoundSynthesizer>

)";

const std::string instanceTriggerMemo = R"(
<Cabbage>[
{"type": "form", "caption": "Instance Trigger Memo", "size": {"width": 360.0, "height": 220.0}, "guiMode": "queue", "pluginId": "itrm"},
{"type": "textEditor", "bounds": {"left": 10.0, "top": 10.0, "width": 200.0, "height": 30.0}, "channels": [{"id": "sharedText", "type": "string"}], "label": {"text": "Display"}},
{"type": "rotarySlider", "bounds": {"left": 220.0, "top": 10.0, "width": 70.0, "height": 70.0}, "channels": [{"id": "sharedNum", "range": {"min": 0.0, "max": 10.0, "defaultValue": 0.0}}]},
{"type": "label", "bounds": {"left": 10.0, "top": 90.0, "width": 200.0, "height": 30.0}, "channels": [{"id": "sharedLabel"}], "label": {"text": "initial"}}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    SVal, kStrTrig cabbageGetValue "sharedText"
    kVal, kNumTrig cabbageGetValue "sharedNum"
    SLabel, kPropTrig cabbageGet "sharedLabel", "label.text"
    kHas cabbageHasKey "sharedLabel", "label.text"

    kStrCnt init 0
    kNumCnt init 0
    kPropCnt init 0
    if kStrTrig == 1 then
        kStrCnt += 1
    endif
    if kNumTrig == 1 then
        kNumCnt += 1
    endif
    if kPropTrig == 1 then
        kPropCnt += 1
    endif

    cabbageSetValue "resStrTrigCount", kStrCnt
    cabbageSetValue "resNumTrigCount", kNumCnt
    cabbageSetValue "resPropTrigCount", kPropCnt
    cabbageSetValue "resHasLabelKey", kHas
endin

</CsInstruments>
<CsScore>
i1 0 10
</CsScore>
</CsoundSynthesizer>

)";

const std::string sampleRateStringChannel = R"(
<Cabbage>[
{"type": "form", "caption": "Sample Rate String Channel", "size": {"width": 360.0, "height": 180.0}, "guiMode": "queue", "pluginId": "srsc"},
{"type": "comboBox", "bounds": {"left": 10.0, "top": 10.0, "width": 180.0, "height": 30.0}, "channels": [{"id": "choice", "type": "string"}], "items": ["Preset A", "Preset B"]}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    SVal, kTrig cabbageGetValue "choice"
    kCount init 0
    if kTrig == 1 then
        kCount += 1
    endif
    cabbageSetValue "choiceTrigCount", kCount
endin

</CsInstruments>
<CsScore>
i1 0 10
</CsScore>
</CsoundSynthesizer>

)";

const std::string presetSessionPersistence = R"(
<Cabbage>[
{"type": "form", "caption": "Preset Session Persistence", "size": {"width": 360.0, "height": 220.0}, "guiMode": "queue", "pluginId": "pper"},
{"type": "rotarySlider", "bounds": {"left": 20.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"id": "presetOnly", "range": {"min": 0.0, "max": 10.0, "defaultValue": 0.0}}], "persistence": {"preset": false, "session": true}},
{"type": "rotarySlider", "bounds": {"left": 120.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"id": "sessionOnly", "range": {"min": 0.0, "max": 10.0, "defaultValue": 0.0}}], "persistence": {"preset": true, "session": false}},
{"type": "rotarySlider", "bounds": {"left": 220.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"id": "bothScopes", "range": {"min": 0.0, "max": 10.0, "defaultValue": 0.0}}], "persistence": {"preset": true, "session": true}}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1
</CsInstruments>
<CsScore>
</CsScore>
</CsoundSynthesizer>

)";

const std::string presetSessionOpcodes = R"(
<Cabbage>[
{"type": "form", "caption": "Preset Session Opcodes", "size": {"width": 360.0, "height": 220.0}, "guiMode": "queue", "pluginId": "popc"},
{"type": "rotarySlider", "bounds": {"left": 20.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"id": "opPresetOnly", "range": {"min": 0.0, "max": 10.0, "defaultValue": 0.0}}], "persistence": {"preset": false, "session": true}},
{"type": "rotarySlider", "bounds": {"left": 120.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"id": "opSessionOnly", "range": {"min": 0.0, "max": 10.0, "defaultValue": 0.0}}], "persistence": {"preset": true, "session": false}},
{"type": "rotarySlider", "bounds": {"left": 220.0, "top": 20.0, "width": 80.0, "height": 80.0}, "channels": [{"id": "opBothScopes", "range": {"min": 0.0, "max": 10.0, "defaultValue": 0.0}}], "persistence": {"preset": true, "session": true}}
]</Cabbage>
<CsoundSynthesizer>
<CsOptions>
-n -d
</CsOptions>
<CsInstruments>
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
    cabbageSaveState "@PRESET_PATH@"
endin

instr 2
    cabbageLoadState "@PRESET_PATH@"
endin
</CsInstruments>
<CsScore>
i1 0 0.01
i2 2.0 0.01
</CsScore>
</CsoundSynthesizer>

)";

} // namespace TestCsdFiles