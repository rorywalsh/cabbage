# Dependency Patches

These patches are applied to fetched third-party dependencies at configure time.

## clap-wrapper

### `clap-wrapper-auv2-initialize-format.patch`

**Upstream:** https://github.com/free-audio/clap-wrapper

Fixes AUv2 `AudioUnitInitialize()` returning success after a failed
`kAudioUnitProperty_StreamFormat` request. The wrapper records the last
requested main-bus channel counts and rejects initialization when they do not
match the effective stream format.

The previous VST3/AU MIDI output patches are no longer needed: clap-wrapper
v0.18.0 includes upstream MIDI output support, including SysEx.

### `clap-wrapper-auv2-midi-output-port-index.patch`

**Upstream:** https://github.com/free-audio/clap-wrapper

Fixes AUv2 MIDI output being dropped. CLAP event `port_index` is the index of
the port in the note-ports list, not `clap_note_port_info.id`. The wrapper
compared the event port index against the port id, so Cabbage's output port
(id 1, index 0) never matched events using port index 0. Route output events
by their output port index instead.

### `clap-wrapper-auv2-idle-lock.patch`

**Upstream:** https://github.com/free-audio/clap-wrapper

Fixes an AUv2 deadlock during concurrent parameter automation (for example
pluginval's “Parameter thread safety” test). The idle callback holds the AU
main-thread mutex and previously waited unconditionally for the process spin
lock before flushing parameters. While rendering, the process path can call
host parameter listeners that re-enter the AU via `AudioUnitGetParameter`,
which needs the main-thread mutex, causing each side to wait forever. The idle
callback now uses `try_lock()` for parameter flushes and restarts, leaving the
work pending for the next idle tick when a render is in progress.

## choc

### `choc_ObjectiveCHelpers.patch`

**Upstream:** https://github.com/Tracktion/choc

Enhances AUv2 delegate-class uniqueness when multiple plugin instances are
loaded.

### `choc_webview_terminate_reload.patch`

Implements
`webViewWebContentProcessDidTerminate:` so a WKWebView reloads its content
after the WebContent process has been reclaimed.

## RtAudio

### `rtaudio_utf8_device_names.patch`

**Upstream:** https://github.com/thestk/rtaudio (v6.0.1)

Always decodes CoreAudio device names as UTF-8 instead of
`CFStringGetSystemEncoding()`. On non-English macOS systems the system encoding
produces legacy bytes (e.g. MacRoman for `ø`) that are invalid UTF-8, which
causes JSON serialization to throw mid-write and truncates `settings.json`.

## How patching works

`cmake/Dependencies.cmake` applies the RtAudio patch after FetchContent has
populated its source tree; `cmake/ClapWrapperPatches.cmake` and
`cmake/ChocPatches.cmake` do the same for their dependencies. Each patch is
dry-run first, so repeated configure runs are safe.
