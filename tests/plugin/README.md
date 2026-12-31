# Plugin validator fixtures

`CabbagePluginEffect.csd` is a minimal four-channel effect used only by the
plugin-level CI checks. It is staged at runtime under the name of the built
plugin binary (for example `CabbagePluginEffect.csd`) so the generic
`CabbagePluginEffect` target can compile a real 4-in / 4-out CSD.

`CabbagePluginEffect-2plus2.csd` is the same DSP with two stereo input and
output buses (`ins: "2+2"`, `outs: "2+2"`). It exercises the multi-bus
aggregation path separately from the single four-channel bus.

`CabbagePluginEffect-multiconfig.csd` declares two named layouts, Quad (4|4)
and Stereo (2|2). clap-validator's `layout-audio-ports-config` test selects
each layout in turn, covering the multiple-`channelConfig` path.

The CLAP validator is run by `tools/ci/run_clap_validator.py`. It downloads the
official prebuilt `clap-validator` release and runs it against the built
`.clap`; no validator source is built in CI. The validator is run on macOS,
Linux and Windows x64 only; the Windows ARM job is intentionally left alone to
avoid adding build/runner time.

## Baseline exclusions

`run_clap_validator.py` excludes two known failures while the related code is
still being fixed:

- `param-conversions` — currently panics inside clap-validator itself for this
  plugin.
- `state-reproducibility-buffered` — still fails when the validator feeds the
  saved state 17 bytes at a time.

Any new validator failure is not excluded and will fail CI.

The VST3 artifact is checked with the prebuilt `pluginval` release via
`tools/ci/run_pluginval.py`. The AUv2 component is installed into the user's
Components directory and checked with Apple's `auval` via
`tools/ci/run_auval.py`.

`CabbagePluginAUv2MidiOutput.csd` emits a note with `noteondur` and `-Q0`.
`tools/ci/run_au_midi_output.py` stages it under the Synth and MidiFx AUv2
binary names, installs each component, compiles the tiny AudioToolbox host in
`AUMidiOutputTest.c`, and asserts that the host's MIDI output callback receives
the note-on and note-off. This is a regression test for AUv2 MIDI output port
routing (CLAP `port_index` vs `clap_note_port_info.id`).
