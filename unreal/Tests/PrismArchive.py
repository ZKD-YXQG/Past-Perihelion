"""Inspect portable Windows builds and Android APKs against the source tree.
On Android also run apksigner verify and aapt dump badging on the outer APK.
"""
from pathlib import Path, PurePosixPath
from zipfile import ZipFile
from argparse import ArgumentParser
import hashlib,struct,sys

root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root.parent/'harmony'))
from PackCabin import REELS,MOVIE

def require(test,reason):
    if not test:
        raise ValueError(reason)

def clean(zipfile):
    files=zipfile.namelist()
    require(len(files)==len(set(n.lower() for n in files)), 'Ambiguous path')
    for name in files:
        p=PurePosixPath(name)
        require(not p.is_absolute() and not any(v in name for v in ('\\',':','\0')) and '..' not in p.parts,name)
        require(p.suffix.lower() not in {'.p12','.keystore','.key','.csr','.pem','.cer','.jks','.dmp',
            '.p7b','.pfx','.sav','.log','.pdb','.h','.cpp','.blend','.cfg.local','.env'},name)
        require(not zipfile.getinfo(name).flag_bits&1, name)
    return set(files)

def verify(zipfile,names,uhd):
    extra=tuple(n.replace('_HD.','_4K.') for n in REELS) if uhd else ()
    movies=(MOVIE,*REELS,*extra)
    actual={n for n in names if n.lower().endswith('.mp4')}
    require(actual==set(movies),sorted(actual^set(movies)))
    for name in movies:
        leaf=Path(name).name
        original=root/('Saved/PrismReels' if '_4K.' in name else 'Content/Movies')/leaf
        require(original.stat().st_size==zipfile.getinfo(name).file_size, name)
        with original.open('rb') as src,zipfile.open(name) as test:
            require(hashlib.file_digest(src,'sha256').digest()==hashlib.file_digest(test,'sha256').digest(),name)
    for ext in ('.ucas','.utoc','.pak'):
        require(any(n.startswith('PastPerihelion/Content/Paks/PastPerihelion-') and n.endswith(ext)
            and zipfile.getinfo(n).file_size>512 for n in names),ext)
    # Streaming every remaining entry also verifies each CRC on extraction.
    for name in names-actual:
        if name.endswith('/'):continue
        with zipfile.open(name) as src:
            while src.read(1024*1024):pass
    print('GAME_ARCHIVE_OK',len(names),'items,',len(movies),'movie hashes match')

def windows(z,names,uhd):
    for key in ('PastPerihelion.exe','试玩说明.txt','Controls.en.txt','NOTICE.txt','ART.md','Orbit.md',
                'RELEASE-007.md','STORY.md','LICENSES/MIT.txt','LICENSES/OFL.txt'):
        require(key in names and z.getinfo(key).file_size>200,key)
    require(z.read('NOTICE.txt')==(root/'NOTICE.txt').read_bytes(), 'Stale attribution')
    require(len([k for k in names if k.startswith('LICENSES/kenney-')])==3,'Archive sound licenses')
    exe='PastPerihelion/Binaries/Win64/PastPerihelion-Win64-Shipping.exe'
    with z.open(exe) as src:
        head=src.read(1024)
        pe=struct.unpack_from('<I',head,60)[0]
        require(head[:2]==b'MZ' and head[pe:pe+6]==b'PE\x00\x00\x64\x86','x64 application')
    verify(z,names,uhd)

def android(z,names):
    path='lib/arm64-v8a/libUnreal.so'
    require(not any(k.startswith('lib/') and not k.startswith('lib/arm64-v8a/') for k in names),'Unexpected ABI')
    with z.open(path) as src:
        head=src.read(20)
        require(head[:5]==b'\x7fELF\x02' and int.from_bytes(head[18:20],'little')==183,'ARM64 application')
    with z.open('assets/main.obb.png') as data,ZipFile(data) as obb:
        verify(obb,clean(obb),False)
    require(z.testzip() is None,'APK checksum')

if __name__=='__main__':
    p=ArgumentParser()
    p.add_argument('file',type=Path)
    p.add_argument('--master',action='store_true',help='Expect 4K and HD reels in the Windows build')
    a=p.parse_args()
    with ZipFile(a.file) as z:
        names=clean(z)
        if a.file.suffix.lower()=='.apk':
            require(not a.master,'Android only uses HD')
            android(z,names)
        else:
            windows(z,names,a.master)
    print('PRISM_ARCHIVE_OK',a.file.name,a.file.stat().st_size)
