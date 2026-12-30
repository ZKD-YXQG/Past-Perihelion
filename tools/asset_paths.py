#!/usr/bin/env python3
"""Audit raw asset metadata and decompressed Blender files for home paths.

Read only. Python 3.14+ provides compression.zstd. Reports filenames and counts,
never the matched data. Does not interpret or run embedded Blender scripts.
"""
# SPDX-License-Identifier: MIT
import gzip
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SUFFIXES = {".m11", ".blend", ".uasset", ".meshbin", ".rig", ".pmesh", ".mid", ".flac",
            ".ogg", ".topo", ".mp4", ".ttf", ".jpg", ".jpeg", ".png"}
HOME = re.compile(rb"(?i)(?:[a-z]:/+users/|/(?:home|users)/)[^/\x00\r\n]{1,100}/")
CHUNK = 1024 * 1024


def fragments(path):
    with path.open("rb") as src:
        header = src.read(8)
        src.seek(0)
        if path.suffix.lower() == ".blend":
            if header.startswith(b"\x28\xb5\x2f\xfd"):
                from compression import zstd
                stream = zstd.open(src, "rb")
            elif header.startswith(b"\x1f\x8b"):
                stream = gzip.open(src, "rb")
            elif header.startswith(b"BLENDER"):
                stream = src
            else:
                raise ValueError("Unknown blend encoding")
        else:
            stream = src
        with stream:
            tail = b""
            while chunk := stream.read(CHUNK):
                yield tail + chunk
                tail = chunk[-512:]


def home_reference(path):
    for data in fragments(path):
        data = data.replace(b"\\", b"/")
        if HOME.search(data) or HOME.search(data.replace(b"\x00", b"")):
            return True
    return False


def main():
    count = flagged = 0
    for folder in ("docs/prism", "docs/kepler", "docs/echo", "docs/relay", "docs/meridian", "unreal/Art", "unreal/Audio", "unreal/Content"):
        for path in sorted((ROOT / folder).rglob("*")):
            if path.suffix.lower() not in SUFFIXES or not path.is_file():
                continue
            count += 1
            if path.is_symlink() or home_reference(path):
                flagged += 1
                print("Review", path.relative_to(ROOT).as_posix())
    if not count:
        raise ValueError("No project assets found")
    print("Checked", count, "assets including decoded Blender metadata. Flagged", flagged)
    return int(bool(flagged))


if __name__ == "__main__":
    try:
        sys.exit(main())
    except ImportError:
        sys.exit("Use Python 3.14+ with compression.zstd for this release audit.")
