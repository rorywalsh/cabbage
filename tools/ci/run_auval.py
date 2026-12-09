#!/usr/bin/env python3
"""Validate the built AUv2 component with Apple's auval.

pluginval 1.0.4 does not reliably find a locally built, non-installed AU from
its path. Copy the component into the user Components directory and let auval
exercise the installed unit instead.
"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

from run_clap_validator import stage_test_csd


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--plugin", required=True, type=Path)
    parser.add_argument("--type", default="aufx")
    parser.add_argument("--subtype", default="Cp47")
    parser.add_argument("--manufacturer", default="Cabb")
    args = parser.parse_args()

    plugin = args.plugin.resolve()
    if not plugin.exists():
        raise SystemExit(f"component not found: {plugin}")

    stage_test_csd(plugin)

    components_dir = Path.home() / "Library" / "Audio" / "Plug-Ins" / "Components"
    components_dir.mkdir(parents=True, exist_ok=True)
    installed = components_dir / plugin.name
    if installed.exists():
        shutil.rmtree(installed)
    shutil.copytree(plugin, installed)
    print(f"Installed: {installed}")

    # Make sure the Component Manager notices the newly copied bundle.
    subprocess.run(["killall", "-9", "AudioComponentRegistrar"], check=False)

    cmd = [
        "auval",
        "-v",
        args.type,
        args.subtype,
        args.manufacturer,
    ]
    print("Running:", " ".join(cmd))
    return subprocess.run(cmd, check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
