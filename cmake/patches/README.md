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

## How patching works

`cmake/ClapWrapperPatches.cmake` and `cmake/ChocPatches.cmake` apply the patches
after FetchContent has populated the dependency sources. Each patch is
dry-run first, so repeated configure runs are safe.
