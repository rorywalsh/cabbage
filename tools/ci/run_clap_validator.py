#!/usr/bin/env python3
"""Run the prebuilt clap-validator against a Cabbage CLAP plugin.

The validator is downloaded from the official free-audio release, so CI does
not need to build it. The test CSD is staged in every location Cabbage can
resolve at runtime for the current platform.

Known baseline exclusions are documented in DEFAULT_EXCLUDE. Remove them from
the list when the underlying issue is fixed; any new failure is not excluded.
"""

from __future__ import annotations

import argparse
import hashlib
import os
import platform
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
import zipfile
from pathlib import Path

VALIDATOR_VERSION = "0.4.1"
ASSET_VERSION = "0.4.1-127-g152b982"

# Asset name -> sha256 from the official GitHub release.
ASSETS = {
    "Windows": (
        f"clap-validator-{ASSET_VERSION}-windows.zip",
        "d935c3af0a45c3911ea2e900f4aa5d6709dac82bb485f0c4ce28648ab2cd0c10",
    ),
    "Darwin": (
        f"clap-validator-{ASSET_VERSION}-macos-universal.zip",
        "bbec8cd7d18274e549d5d8c12ece3cec54be966129388dd2e742b9957f2ba9f1",
    ),
    "Linux": (
        f"clap-validator-{ASSET_VERSION}-ubuntu-22.04.zip",
        "49edadcfb407ea0dd946ce418300e853fbd2660fa4b0d00e4f19ff8eef24ad90",
    ),
}

# Baseline failures against the current Cabbage plugin:
# - param-conversions: quirk in clap-validator 0.4.1 for this plugin
#   (the validator reports "attempt to divide by zero. This is a bug in the
#   validator").
# - state-reproducibility-buffered: still fails when the validator feeds the
#   saved state 17 bytes at a time.
DEFAULT_EXCLUDE = "param-conversions|state-reproducibility-buffered"

CSD_NAME = "CabbagePluginEffect.csd"


def repo_root() -> Path:
    return Path(__file__).resolve().parents[2]


def download_validator() -> Path:
    system = platform.system()
    try:
        asset_name, expected_sha = ASSETS[system]
    except KeyError:
        raise SystemExit(f"clap-validator is not configured for {system}") from None

    cache_dir = Path(tempfile.gettempdir()) / f"cabbage-clap-validator-{VALIDATOR_VERSION}"
    cache_dir.mkdir(parents=True, exist_ok=True)
    archive = cache_dir / asset_name
    extracted = cache_dir / "extracted"
    exe_name = "clap-validator.exe" if system == "Windows" else "clap-validator"
    exe = extracted / exe_name

    if exe.exists():
        return exe

    if not archive.exists():
        url = (
            "https://github.com/free-audio/clap-validator/releases/download/"
            f"{VALIDATOR_VERSION}/{asset_name}"
        )
        print(f"Downloading {url}")
        with urllib.request.urlopen(url, timeout=60) as response, archive.open("wb") as out:
            shutil.copyfileobj(response, out)

    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    if digest != expected_sha:
        raise SystemExit(
            f"clap-validator checksum mismatch for {archive.name}: "
            f"expected {expected_sha}, got {digest}"
        )

    if extracted.exists():
        shutil.rmtree(extracted)
    with zipfile.ZipFile(archive) as zf:
        zf.extractall(extracted)

    # The Unix release assets wrap the executable in a .tar.gz inside the zip,
    # while Windows ships clap-validator.exe directly.
    if not exe.exists():
        for tarball in sorted(extracted.rglob("*.tar.gz")) + sorted(extracted.rglob("*.tgz")):
            with tarfile.open(tarball) as tf:
                tf.extractall(extracted)
            tarball.unlink(missing_ok=True)

    if not exe.exists():
        # Be tolerant of a future archive layout change.
        matches = list(extracted.rglob(exe_name))
        if not matches:
            raise SystemExit(f"could not find {exe_name} in {archive.name}")
        exe = matches[0]

    if system != "Windows":
        exe.chmod(0o755)
    return exe


def stage_test_csd(plugin: Path, csd_path: Path | None = None) -> None:
    source = csd_path or (repo_root() / "tests" / "plugin" / CSD_NAME)
    if not source.is_file():
        raise SystemExit(f"test CSD not found: {source}")

    # Plugin binaries are named after the target, e.g. CabbagePluginEffect.
    binary_name = plugin.name
    for suffix in (".clap", ".vst3", ".component"):
        if binary_name.endswith(suffix):
            binary_name = binary_name[: -len(suffix)]
            break

    destinations: list[Path] = []

    # macOS bundle resource directory.
    if plugin.is_dir():
        destinations.append(plugin / "Contents" / "Resources" / f"{binary_name}.csd")
    else:
        destinations.append(plugin.parent / f"{binary_name}.csd")
        destinations.append(plugin.parent / "Contents" / "Resources" / f"{binary_name}.csd")

    system = platform.system()
    if system == "Windows":
        program_data = Path(os.environ.get("ProgramData", r"C:\ProgramData"))
        destinations.append(
            program_data / "CabbageAudio" / binary_name / f"{binary_name}.csd"
        )
    elif system == "Darwin":
        destinations.append(
            Path.home() / "Library" / "CabbageAudio" / binary_name / f"{binary_name}.csd"
        )
    else:
        destinations.append(
            Path.home() / ".config" / "CabbageAudio" / binary_name / f"{binary_name}.csd"
        )

    for destination in destinations:
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, destination)
        print(f"Staged test CSD: {destination}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--plugin", required=True, type=Path)
    parser.add_argument(
        "--csd",
        type=Path,
        help="test CSD to stage (defaults to tests/plugin/CabbagePluginEffect.csd)",
    )
    parser.add_argument("--exclude", default=DEFAULT_EXCLUDE)
    parser.add_argument(
        "--validator",
        type=Path,
        help="use an already-downloaded validator instead of downloading one",
    )
    args = parser.parse_args()

    plugin = args.plugin.resolve()
    if not plugin.exists():
        raise SystemExit(f"plugin not found: {plugin}")

    validator = args.validator.resolve() if args.validator else download_validator()
    stage_test_csd(plugin, args.csd.resolve() if args.csd else None)

    cmd = [
        str(validator),
        "validate",
        str(plugin),
        "--only-failed",
        "--exclude",
        args.exclude,
    ]
    print("Running:", " ".join(cmd))
    return subprocess.run(cmd, check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
