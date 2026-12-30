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
        # Retain coverage for the older split UHD delivery too.
        self.split = dict(e.FILES, upgrade="Upgrade-"+e.VERSION+".zip")
        self.extra = self.root/self.split["upgrade"]
        self.full = self.root / f"PastPerihelion-{e.VERSION}-Win64.zip"
        self.base = {"PastPerihelion.exe": b"app", "NOTICE.txt": b"credits",
                     "Start-HD.cmd": b"launcher","SHIPYARD.txt": b"guide",
                     e.MOVIES+"Vigil.mp4": b"Vigil.mp4"}
        if "trial" in self.files:
            self.base.update({"Import-011.cmd":b"prompt","Import-011.ps1":b"import"})
        self.upgrade = {}
        for reel in e.DATA["reels_seconds"]:
            self.base[e.MOVIES + reel + "_HD.mp4"] = (reel+"_HD.mp4").encode()
            self.upgrade[e.MOVIES + reel + "_4K.mp4"] = b"4K" + reel.encode()
        zipped(self.files["windows"], self.base.items())
        zipped(self.extra, self.upgrade.items())
        zipped(self.full, (self.base | self.upgrade).items())
        if "shipyard" in self.files:
            kit={k:b"file" for k in ("Asteria-Assembly.blend","Decks.json","Services.json","Propulsion.json","NOTICE.txt","Shipyard.md")}
            kit["NOTICE.txt"]=self.base["NOTICE.txt"]
            for filename in ("Flotilla.blend","Flotilla.json","Samples/sources.json"):
                kit["Meridian/"+filename]=filename.encode()
            if "trial" in self.files:
                for name in ("Splice.py","Transfer.py","Chronometry.py","Conform.py","README.md","Expose.py"):
                    kit["Zenith/"+name]=(e.GAME/"Art"/"Zenith"/name).read_bytes()
                for name in ("IrisC","Departure","Holdover"):
                    kit["Zenith/Stages/"+name+".blend"]=name.encode()
            zipped(self.files["shipyard"],kit.items())
            self.files["viewer"].write_text(e.FILES["hd"]+" "+e.FILES["demo"]+" "+e.FILES.get("trial",""),"utf8")
        for f in self.files.values():
            if not f.exists():
                f.write_bytes(b"example")
        # Use tiny film fixtures, preserving real digest checks for the package and manifest.
        real=e.digest
        def read_digest(path):
            if path==e.GAME/"NOTICE.txt":
                return __import__("hashlib").sha256(self.base["NOTICE.txt"]).hexdigest()
            if path==e.GAME/"Art/Meridian/Samples/sources.json":
                return __import__("hashlib").sha256(b"Samples/sources.json").hexdigest()
            if path.parent==e.GAME/"Content"/"Movies" or path.name in ("Flotilla.blend","Flotilla.json"):
                return __import__("hashlib").sha256(path.name.encode()).hexdigest()
            return real(path)
        self.enterContext(patch.object(e,"digest",read_digest))

    def test_current_hd_assets(self):
        if "upgrade" in e.FILES:self.skipTest("A split master is active")
        for item in (e.MOVIES+"Yard_HD.mp4",e.MOVIES+"Yard_4K.mp4",e.MOVIES+"Vigil.mp4"):
            zipped(self.files["windows"],{**self.base,item:b"old"}.items())
            with self.assertRaises(ValueError):e.verify_pair(self.root)

    def test_zenith_shooting_list(self):
        if "trial" not in self.files:self.skipTest("No trial")
        team=self.files["shipyard"]
        with zipfile.ZipFile(team) as f:
            contents={n:f.read(n) for n in f.namelist()}
        e.verify_pair(self.root)
        for name in ("Zenith/Stages/Holdover.blend","Zenith/Stages/IrisC.blend","Zenith/Stages/Departure.blend"):
            zipped(team,((k,data) for k,data in contents.items() if k!=name))
            with self.assertRaisesRegex(ValueError,"Missing camera"):e.verify_pair(self.root)
        zipped(team,{**contents,"Zenith/Splice.py":b"old cut"}.items())
        with self.assertRaisesRegex(ValueError,"Stale shooting script"):e.verify_pair(self.root)
        zipped(team,contents.items())
        self.files["viewer"].write_text(e.FILES["hd"]+" "+e.FILES["demo"],"utf8")
        with self.assertRaisesRegex(ValueError,"No flight track"):e.verify_pair(self.root)

    def test_text_newlines_only(self):
        archive=self.root/"notes.zip"
        note=self.root/"note.json"
        note.write_bytes(b"regional surveys\n")
        zipped(archive,[("note.json",b"regional surveys\r\n")])
        member=e.inventory(archive)["note.json"]
        self.assertTrue(e.same_source(archive,"note.json",member,note))
        note.write_bytes(b"other surveys\n")
        self.assertFalse(e.same_source(archive,"note.json",member,note))

    def test_no_obsolete_viewer(self):
        if "shipyard" not in self.files:self.skipTest("No viewer in this edition")
        self.files["viewer"].write_text(e.FILES["hd"],"utf8")
        with self.assertRaisesRegex(ValueError,"both films"):
            e.verify_pair(self.root)

    def test_no_stale_fleet(self):
        if "Meridian" not in e.FILES.get("shipyard",""):self.skipTest("No fleet")
        kit=self.files["shipyard"]
        with zipfile.ZipFile(kit) as z:
            data={n:z.read(n) for n in z.namelist()}
        data["Meridian/Flotilla.blend"]=b"old"
        zipped(kit,data.items())
        with self.assertRaisesRegex(ValueError,"Wrong fleet"):
            e.verify_pair(self.root)

    def test_same_tree_and_seal(self):
        with redirect_stdout(io.StringIO()):
            e.sums(self.root, True)
            e.sums(self.root, False)
            sums = self.root / e.DATA["checksum"]
            initial = sums.read_bytes()
            self.assertNotIn(self.full.name.encode(), initial)
            self.assertEqual(len(initial.splitlines()), len(e.FILES))
            self.files["en"].write_bytes(b"edited")
            for seal in (True, False):
                with self.assertRaises(ValueError):
                    e.sums(self.root, seal)
                self.assertEqual(sums.read_bytes(), initial)

    def test_wrong_reel_bytes(self):
        self.upgrade[next(iter(self.upgrade))] = b"wrong print"
        zipped(self.extra, self.upgrade.items())
        with patch.object(e,"FILES",self.split), self.assertRaises(ValueError):
            e.verify_pair(self.root)

    def test_patch_cannot_overwrite_launcher(self):
        self.upgrade["PastPerihelion.exe"] = b"unexpected replacement"
        zipped(self.extra, self.upgrade.items())
        with patch.object(e,"FILES",self.split), self.assertRaises(ValueError):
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
