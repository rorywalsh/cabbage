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
