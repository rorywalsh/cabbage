#!/usr/bin/env python3
"""Run the prebuilt pluginval against a Cabbage VST3 or AUv2 plugin."""

from __future__ import annotations

import argparse
import platform
import shutil
import subprocess
import sys
import tempfile
import urllib.request
import zipfile
from pathlib import Path

from run_clap_validator import stage_test_csd

PLUGINVAL_VERSION = "v1.0.4"

ASSETS = {
    "Windows": "pluginval_Windows.zip",
    "Darwin": "pluginval_macOS.zip",
    "Linux": "pluginval_Linux.zip",
}


def download_pluginval() -> Path:
    system = platform.system()
    try:
        asset_name = ASSETS[system]
    except KeyError:
        raise SystemExit(f"pluginval is not configured for {system}") from None

    cache_dir = Path(tempfile.gettempdir()) / f"cabbage-pluginval-{PLUGINVAL_VERSION}"
    cache_dir.mkdir(parents=True, exist_ok=True)
    archive = cache_dir / asset_name
    extracted = cache_dir / "extracted"

    if not archive.exists():
        url = (
            "https://github.com/Tracktion/pluginval/releases/download/"
            f"{PLUGINVAL_VERSION}/{asset_name}"
        )
        print(f"Downloading {url}")
        with urllib.request.urlopen(url, timeout=60) as response, archive.open("wb") as out:
            shutil.copyfileobj(response, out)

    if extracted.exists():
        shutil.rmtree(extracted)
    with zipfile.ZipFile(archive) as zf:
        zf.extractall(extracted)

    if system == "Windows":
        candidates = list(extracted.rglob("pluginval.exe"))
    elif system == "Darwin":
        candidates = list(extracted.rglob("pluginval"))
        app = next(extracted.rglob("pluginval.app"), None)
        if app:
            candidates.insert(0, app / "Contents" / "MacOS" / "pluginval")
    else:
        candidates = [p for p in extracted.rglob("pluginval") if p.is_file()]

    for candidate in candidates:
        if candidate.is_file():
            if system != "Windows":
                candidate.chmod(0o755)
            return candidate

    raise SystemExit(f"could not find pluginval executable in {archive.name}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--plugin", required=True, type=Path)
    parser.add_argument(
        "--csd",
        type=Path,
        help="test CSD to stage (defaults to tests/plugin/CabbagePluginEffect.csd)",
    )
    parser.add_argument(
        "--validator",
        type=Path,
        help="use an already-downloaded pluginval instead of downloading one",
    )
    parser.add_argument("--strictness", default="5")
    args = parser.parse_args()

    plugin = args.plugin.resolve()
    if not plugin.exists():
        raise SystemExit(f"plugin not found: {plugin}")

    validator = args.validator.resolve() if args.validator else download_pluginval()
    stage_test_csd(plugin, args.csd.resolve() if args.csd else None)

    cmd = [
        str(validator),
        "--skip-gui-tests",
        "--strictness-level",
        args.strictness,
        "--timeout-ms",
        "30000",
        "--validate",
        str(plugin),
    ]
    print("Running:", " ".join(cmd))
    return subprocess.run(cmd, check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
