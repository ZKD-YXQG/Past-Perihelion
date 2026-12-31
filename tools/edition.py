#!/usr/bin/env python3
"""Check a candidate, build the optional Windows film pack, seal a public file list.
No credentials or network access. Python 3.11+. Run from any directory.
"""
# SPDX-License-Identifier: MIT
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / "unreal"
REGISTRY = ROOT / "docs/project/releases.json"
DATA = json.loads(REGISTRY.read_text(encoding="utf-8-sig"))
VERSION = DATA["current"]
FILES = DATA["assets"]
MOVIES = "PastPerihelion/Content/Movies/"
MASTERS = "Saved/KeplerReels"
LIMIT = 2 * 1024**3


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def checked_member(name):
    p = PurePosixPath(name)
    require(name and all(part not in ("", ".", "..") and not part.endswith((".", " "))
                         for part in name.split("/")) and not p.is_absolute() and ":" not in name
            and "\\" not in name, "Unsafe archive path")
    require(not re.search(r"(?i)(?:^|/)(?:\.git|Saved|SaveGames|Crashes|Intermediate|Logs|FabPrivate|PrivateAssets)/"
                          r"|\.(?:p12|pfx|p7b|p8|pem|csr|cer|keystore|sav|pdb|jks|m?dmp|env|key|log)$", name),
            f"Private or temporary file in archive: {name}")


def check():
    editions = DATA["editions"]
    versions = [row["version"] for row in editions]
    require(len(versions) == len(set(versions)) and versions[-1] == VERSION, "Edition history")
    require(all(r["tag"] == (None if r["stage"] == "local" else "v"+r["version"])
                and r["stage"] in ("local", "published", "prerelease") for r in editions), "Tag history")
    require(DATA["schema"] == 1 and editions[-1]["stage"] in ("published", "local", "prerelease"), "Registry version")
    require(any(r["stage"] == "published" for r in editions), "Missing published baseline")
    require(editions[-1]["stage"] != "local" or editions[-1]["tag"] is None, "Local builds have no public tag")
    common={"windows","hd","zh","en","source"}
    # Echo to Zenith shipped as standalone Windows HD editions.
    # Their full release includes the gameplay reel and the source kit.
    pc_hd = VERSION in {"0.0.9","0.1.0","0.1.1","0.1.2"}
    if editions[-1]["stage"]=="local" or pc_hd:
        previews={"shipyard","viewer","demo"}
        if "Zenith" in FILES.get("shipyard",""):previews.add("trial")
        require(set(FILES)==common|previews, "Unexpected Windows HD set")
    else:
        required=common|{"android","harmony","suite","portable"}
        extras=set(FILES)-required
        require(required.issubset(FILES) and extras in ({"shipyard","viewer"},{"upgrade","master"}), "Unexpected delivery set")
    public = [*FILES.values(), DATA["checksum"]]
    require(len({n.casefold() for n in public}) == len(public), "Duplicate asset name")
    if "harmony" in FILES:require(FILES["harmony"].endswith("-unsigned.hap"), "Only unsigned HAPs are public")
    for name in public:
        require(re.fullmatch(r'[A-Za-z0-9_.-]+', name) and not name.startswith('.'), "Asset name")
        if not name.startswith("Prism-Suite."):
            require(VERSION in name, f"Stale attachment: {name}")
    code = DATA["store_version"]
    for filename, expected in {
        "DefaultGame.ini": {"ProjectVersion": VERSION},
        "DefaultEngine.ini": {"VersionDisplayName": VERSION, "StoreVersion": str(code),
                              "PackageName": DATA["bundle"]},
    }.items():
        text = (GAME / "Config" / filename).read_text("utf-8-sig")
        for key, value in expected.items():
            actual = re.findall(rf"(?im)^[ \t]*{key}[ \t]*=[ \t]*(.*)$", text)
            require([x.strip() for x in actual] == [value], f"Check {key} in {filename}")
        require(not re.search(r"(?im)^[ \t]*(SecurityToken|KeyStorePassword|KeyPassword|KeyAlias|"
                              r"KeyStore|StorePassword|PrivateKey|ApiKey|ClientSecret|RefreshToken)"
                              r"[ \t]*=[ \t]*[^\s;\"]", text), f"Local setting in {filename}")
    for path, checks in {
        ROOT / "harmony/ConfigureExport.cjs": [f"versionName: '{VERSION}'", f"versionCode: {code},",
                                               f"bundleName = '{DATA['bundle']}'"],
        GAME / "Playtest.md": [VERSION, "](RELEASE-"+VERSION.replace(".", "")+".md)"],
        GAME / ("RELEASE-"+VERSION.replace(".", "")+".md"): [FILES["windows"], FILES.get("shipyard",FILES.get("upgrade"))],
        GAME / "NOTICE.txt": [VERSION],
        GAME / "Source/PastPerihelion/PrismMenu.cpp": [VERSION],
        GAME / "Bundle.ps1": [FILES["windows"]],
        GAME / "Package.ps1": [MASTERS],
        GAME / "Art/Prologue/PrismPrint.py": [MASTERS],
        GAME / "Art/Prologue/PrismCompact.py": [MASTERS],
        GAME / "README.md": ["ReleaseBuild/"+VERSION],
        ROOT / "README.md": list(FILES.values())
    }.items():
        text = path.read_text("utf-8-sig")
        for needle in checks:
            require(needle in text, f"Version or name mismatch in {path.name} for {needle}")
    require(len(DATA["reels_seconds"]) == 6, "Expected six reels")
    for name in [*(s+"_HD.mp4" for s in DATA["reels_seconds"]), "Vigil.mp4"]:
        p = GAME / "Content/Movies" / name
        require(p.is_file() and 0 < p.stat().st_size < 100*1024**2, f"Check repository movie {name}")
    print("Edition", VERSION, "OK.", sum(DATA["reels_seconds"].values()), "seconds.")


def film_pack(output):
    check()
    output.mkdir(parents=True, exist_ok=True)
    require("upgrade" in FILES, "This release is HD only. Earlier film packs have different timings.")
    dest = output / FILES["upgrade"]
    films = {MOVIES+s+"_4K.mp4": GAME / MASTERS / (s+"_4K.mp4")
             for s in DATA["reels_seconds"]}
    require(all(p.is_file() and p.stat().st_size > 100000 for p in films.values()), "Missing 4K print")
    require(sum(p.stat().st_size for p in films.values())+8192 < LIMIT, "Split into smaller release assets")
    if not dest.exists():
        tmp = dest.with_suffix(".partial")
        with zipfile.ZipFile(tmp, "x", compression=zipfile.ZIP_STORED) as z:
            for path, src in films.items():
                spec = zipfile.ZipInfo(path, (2026, 1, 1, 0, 0, 0))
                spec.external_attr = 0o100644 << 16
                with src.open("rb") as f, z.open(spec, "w") as out:
                    shutil.copyfileobj(f, out, 2**20)
        current = tmp
    else:
        current = dest
    with zipfile.ZipFile(current) as z:
        require(sorted(z.namelist()) == sorted(films), "Expected precisely six movies")
        for member, src in films.items():
            with z.open(member) as f:
                require(hashlib.file_digest(f,"sha256").hexdigest() == digest(src), f"Rebuild {member}")
    if current != dest:
        current.rename(dest)
    print("4K movie pack verified", dest.name, dest.stat().st_size)


def inventory(path):
    require(path.is_file() and not path.is_symlink(), f"Check archive {path.name}")
    with zipfile.ZipFile(path) as z:
        names = z.namelist()
        require(len(set(n.casefold() for n in names)) == len(names), f"Duplicate paths in {path.name}")
        result = {}
        for entry in z.infolist():
            require(not stat.S_ISLNK(entry.external_attr >> 16) and not (entry.flag_bits & 1),
                    "Link or encrypted ZIP member")
            checked_member(entry.filename.removesuffix("/") if entry.is_dir() else entry.filename)
            if entry.is_dir():
                continue
            with z.open(entry) as f:
                result[entry.filename] = hashlib.file_digest(f,"sha256").hexdigest()
        return result


def same_source(folder, name, member, expected):
    """Git snapshots use LF. Windows can check the identical text out as CRLF.
    Retain exact checks on binaries and on the release SHA-256 manifest.
    """
    if member is None:
        return False
    if member == digest(expected):
        return True
    if expected.suffix not in (".txt",".json"):
        return False
    with zipfile.ZipFile(folder) as z:
        return z.read(name).replace(b"\r\n", b"\n") == expected.read_bytes().replace(b"\r\n", b"\n")


def verify_pair(output):
    base = inventory(output / FILES["windows"])
    require("PastPerihelion.exe" in base and "NOTICE.txt" in base, "Missing Windows launcher or notices")
    if "upgrade" not in FILES:
        leaves=["Vigil.mp4"]+[stem+"_HD.mp4" for stem in DATA["reels_seconds"]]
        require({n for n in base if n.endswith(".mp4")}=={MOVIES+n for n in leaves},"Unexpected video set")
        for leaf in leaves:
            require(base.get(MOVIES+leaf)==digest(GAME/"Content"/"Movies"/leaf), f"Wrong game film {leaf}")
        require(not any(n.endswith("_4K.mp4") for n in base), "Earlier film pack in this release")
        require("Start-HD.cmd" in base and "SHIPYARD.txt" in base, "Missing isolated profile launcher")
        kit=inventory(output/FILES["shipyard"])
        require({"Asteria-Assembly.blend","Decks.json","Services.json","Propulsion.json","NOTICE.txt","Shipyard.md"}<=set(kit),"Incomplete yard archive")
        viewer=(output/FILES["viewer"]).read_text("utf8")
        require(FILES["hd"] in viewer and FILES["demo"] in viewer,"Viewer must refer to both films")
        if "Zenith" in FILES["shipyard"]:
            require(FILES["trial"] in viewer,"No flight track")
            require({"Zenith/Stages/IrisC.blend","Zenith/Stages/Holdover.blend","Zenith/Stages/Departure.blend",
                     "Zenith/README.md","Zenith/Splice.py","Zenith/Expose.py"}<=set(kit),
                    "Missing camera or editorial asset")
            require({"Import-011.cmd","Import-011.ps1"}<=set(base),"Missing optional Meridian importer")
            for shot in ("Splice.py","Transfer.py","Chronometry.py","Conform.py","README.md"):
                entry="Zenith/"+shot
                require(same_source(output/FILES["shipyard"],entry,kit.get(entry),GAME/"Art"/entry),f"Stale shooting script {shot}")
        if any(k in FILES["shipyard"] for k in ("Meridian","Zenith")):
            for filename in ("Flotilla.blend", "Flotilla.json", "Samples/sources.json"):
                src=GAME/("Content/Geometry" if filename.endswith("Flotilla.json") else "Art/Meridian")/filename
                key="Meridian/"+filename
                require(same_source(output/FILES["shipyard"], key, kit.get(key), src), f"Wrong fleet {filename}")
            for package, table in (("windows",base),("shipyard",kit)):
                require(same_source(output/FILES[package],"NOTICE.txt",table.get("NOTICE.txt"),GAME/"NOTICE.txt"),
                        "Mismatched notices")
        print("HD game, film, review index and yard assets verified")
        return
    patch = inventory(output / FILES["upgrade"])
    expected = {MOVIES+n+"_4K.mp4" for n in DATA["reels_seconds"]}
    require(set(patch) == expected and not base.keys() & patch.keys(), "Upgrade must only add 4K movies")
    require(all(MOVIES+n+"_HD.mp4" in base for n in DATA["reels_seconds"]), "Missing HD backup")
    full = inventory(output / f"PastPerihelion-{VERSION}-Win64.zip")
    require(full == base | patch, "Split Windows package differs from complete edition")
    print("Windows base + 4K pack verified against", len(full), "files")


def sums(output, seal):
    check()
    if seal:
        verify_pair(output)
    lines = []
    for name in sorted(FILES.values()):
        p = output / name
        require(p.is_file() and 0 < p.stat().st_size < LIMIT and not p.is_symlink(), f"Check {name}")
        lines.append(digest(p)+"  "+name)
    file = output / DATA["checksum"]
    expected = "\n".join(lines)+"\n"
    require(not file.is_symlink(), "Reject symbolic checksum link")
    if seal and not file.exists():
        with file.open("x", encoding="ascii", newline="\n") as f:
            f.write(expected)
    require(file.read_text("ascii") == expected, "Manifest mismatch. Investigate before regenerating.")
    print("SHA-256 OK", len(lines), "files")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["check","film-pack","compare","seal","verify"])
    parser.add_argument("directory", type=Path, nargs="?")
    args = parser.parse_args()
    if args.action != "check" and args.directory is None:
        parser.error("Supply the directory containing release files")
    try:
        if args.action == "check":
            check()
        elif args.action == "film-pack":
            film_pack(args.directory)
        elif args.action == "compare":
            verify_pair(args.directory)
        else:
            sums(args.directory, args.action == "seal")
    except (ValueError, OSError, zipfile.BadZipFile) as exc:
        print(str(exc), file=sys.stderr)
        sys.exit(1)
