"""Offline release-tool regression tests. Run python tools/test_edition.py."""
# SPDX-License-Identifier: MIT
from contextlib import redirect_stdout
import io
from pathlib import Path
import stat
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
import zipfile

import edition as e


def zipped(path, items):
    with zipfile.ZipFile(path, "w") as z:
        for name, data in items:
            z.writestr(name, data)


class EditionTests(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.files = {k: self.root / v for k, v in e.FILES.items()}
        self.full = self.root / f"PastPerihelion-{e.VERSION}-Win64.zip"
        self.base = {"PastPerihelion.exe": b"app", "NOTICE.txt": b"credits"}
        self.upgrade = {}
        for reel in e.DATA["reels_seconds"]:
            self.base[e.MOVIES + reel + "_HD.mp4"] = reel.encode()
            self.upgrade[e.MOVIES + reel + "_4K.mp4"] = b"4K" + reel.encode()
        zipped(self.files["windows"], self.base.items())
        zipped(self.files["upgrade"], self.upgrade.items())
        zipped(self.full, (self.base | self.upgrade).items())
        for f in self.files.values():
            if not f.exists():
                f.write_bytes(b"example")

    def test_same_tree_and_seal(self):
        with redirect_stdout(io.StringIO()):
            e.sums(self.root, True)
            e.sums(self.root, False)
            sums = self.root / e.DATA["checksum"]
            initial = sums.read_bytes()
            self.assertNotIn(self.full.name.encode(), initial)
            self.assertEqual(len(initial.splitlines()), len(self.files))
            self.files["en"].write_bytes(b"edited")
            for seal in (True, False):
                with self.assertRaises(ValueError):
                    e.sums(self.root, seal)
                self.assertEqual(sums.read_bytes(), initial)

    def test_wrong_reel_bytes(self):
        self.upgrade[next(iter(self.upgrade))] = b"wrong print"
        zipped(self.files["upgrade"], self.upgrade.items())
        with self.assertRaises(ValueError):
            e.verify_pair(self.root)

    def test_patch_cannot_overwrite_launcher(self):
        self.upgrade["PastPerihelion.exe"] = b"unexpected replacement"
        zipped(self.files["upgrade"], self.upgrade.items())
        with self.assertRaises(ValueError):
            e.verify_pair(self.root)

    def test_unsafe_members(self):
        for path in ("../escape", "/root", "c:/drive", "dir\\slash", "game/../out",
                     "dir//file", "dir./file", "Game/Saved/profile.ini", "tag.p12",
                     "cert.pem", "project/SaveGames/test", "FabPrivate/asset.uasset"):
            with self.subTest(path=path), self.assertRaises(ValueError):
                e.checked_member(path)
        link = zipfile.ZipInfo("link")
        link.create_system = 3
        link.external_attr = (stat.S_IFLNK | 0o777) << 16
        for entries in [[(link, b"target")], [("Menu", b"1"), ("menu", b"2")]]:
            zipped(self.full, entries)
            with self.assertRaises(ValueError):
                e.inventory(self.full)

    def test_registry_catches_stale_or_private_packages(self):
        for field, bad in [("harmony", "Private-" + e.VERSION + ".hap"),
                           ("android", e.FILES["hd"].swapcase())]:
            with patch.dict(e.FILES, {field: bad}), self.assertRaises(ValueError):
                e.check()
        with patch.dict(e.DATA, {"store_version": 70}), self.assertRaises(ValueError):
            e.check()


if __name__ == "__main__":
    unittest.main()
