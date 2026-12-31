#!/usr/bin/env python3
"""Smoke-test AUv2 MIDI output by rendering a built component in a tiny host.

The fixture CSD emits a note with ``noteondur`` and ``-Q0``. The harness sets
``kAudioUnitProperty_MIDIOutputCallback`` and renders a few blocks; the test
passes only when the host callback receives the note-on and note-off. This
covers the clap-wrapper AUv2 output-port routing bug where events using CLAP
``port_index`` 0 were matched against the note port's ``id`` 1 and dropped.
"""

from __future__ import annotations

import argparse
import plistlib
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from run_clap_validator import stage_test_csd

FIXTURE = Path(__file__).resolve().parents[2] / "tests" / "plugin" / "CabbagePluginAUv2MidiOutput.csd"
HARNESS = Path(__file__).resolve().parents[2] / "tests" / "plugin" / "AUMidiOutputTest.c"


def component_description(plugin: Path) -> tuple[str, str, str]:
    info_plist = plugin / "Contents" / "Info.plist"
    with info_plist.open("rb") as handle:
        plist = plistlib.load(handle)
    component = plist["AudioComponents"][0]
    return component["manufacturer"], component["type"], component["subtype"]


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--plugin", required=True, type=Path)
    parser.add_argument(
        "--csd",
        type=Path,
        help="test CSD to stage (defaults to tests/plugin/CabbagePluginAUv2MidiOutput.csd)",
    )
    parser.add_argument("--blocks", default="120")
    args = parser.parse_args()

    plugin = args.plugin.resolve()
    if not plugin.exists():
        raise SystemExit(f"component not found: {plugin}")

    manufacturer, component_type, subtype = component_description(plugin)
    stage_test_csd(plugin, args.csd.resolve() if args.csd else FIXTURE)

    components_dir = Path.home() / "Library" / "Audio" / "Plug-Ins" / "Components"
    components_dir.mkdir(parents=True, exist_ok=True)
    installed = components_dir / plugin.name
    if installed.exists():
        shutil.rmtree(installed)
    shutil.copytree(plugin, installed)
    print(f"Installed: {installed}")

    subprocess.run(["killall", "-9", "AudioComponentRegistrar"], check=False)

    clang = shutil.which("clang")
    if not clang:
        raise SystemExit("clang not found")

    with tempfile.TemporaryDirectory(prefix="cabbage-au-midi-") as temp_dir:
        harness = Path(temp_dir) / "au_midi_output_test"
        subprocess.run(
            [
                clang,
                str(HARNESS),
                "-o",
                str(harness),
                "-framework",
                "AudioToolbox",
                "-framework",
                "AudioUnit",
                "-framework",
                "CoreAudio",
                "-framework",
                "CoreMIDI",
                "-framework",
                "CoreFoundation",
            ],
            check=True,
        )

        try:
            cmd = [
                str(harness),
                manufacturer,
                component_type,
                subtype,
                args.blocks,
            ]
            print("Running:", " ".join(cmd))
            return subprocess.run(cmd, check=False).returncode
        finally:
            shutil.rmtree(installed, ignore_errors=True)
            subprocess.run(["killall", "-9", "AudioComponentRegistrar"], check=False)


if __name__ == "__main__":
    sys.exit(main())
