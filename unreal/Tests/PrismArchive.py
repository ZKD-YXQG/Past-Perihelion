"""Inspect portable Windows builds and Android APKs against the source tree.
On Android also run apksigner verify and aapt dump badging on the outer APK.
"""
from pathlib import Path, PurePosixPath
from zipfile import ZipFile
from argparse import ArgumentParser
import hashlib,json,posixpath,re,struct,sys
from urllib.parse import unquote,urlsplit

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
        original=root/('Saved/KeplerReels' if '_4K.' in name else 'Content/Movies')/leaf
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

def same_text(a,b):
    # Compare text in the Windows package and LF-only source archive.
    return a.replace(b"\r\n", b"\n")==b.replace(b"\r\n", b"\n")

def portable_notes(z,names):
    # The source repository also has a README. A portable player should
    # land in the playtest guide and be able to read all local attributions.
    docs=('README.md','ART.md','Orbit.md','RELEASE-012.md','STORY.md',
          'Audio/README.md','LICENSES/README.md')
    version=json.loads((root.parent/'docs/project/releases.json').read_text('utf8'))['current']
    release='RELEASE-'+version.replace('.','')+'.md'
    cover=z.read('README.md').decode('utf-8-sig')
    require(cover.splitlines()[0]==(root/release).read_text('utf-8-sig').splitlines()[0],
            'Portable guide title differs from the current release')
    require(version in cover.splitlines()[0] and f']({release})' in cover and
            set(re.findall(r'RELEASE-[0-9]+\.md',cover))=={release},
            'Portable guide points at a different edition')
    checked=0
    for page in docs:
        require(page in names,page)
        for href in re.findall(r'\]\(([^)\r\n]+)\)',z.read(page).decode('utf-8-sig')):
            url=urlsplit(href)
            if url.scheme in ('https','http','mailto') or href.startswith('#'):continue
            name=posixpath.normpath(posixpath.join(posixpath.dirname(page),unquote(url.path)))
            require(not url.scheme and not url.netloc and name in names,f'{page} links to {href}')
            checked+=1
    for name,source in [('LICENSE',root.parent/'LICENSE'),('LICENSES/MIT.txt',root.parent/'LICENSES/MIT.txt'),
                        ('LICENSES/OFL.txt',root/'Content/Typography/OFL.txt')]:
        require(same_text(z.read(name),source.read_bytes()),name)
    print('PLAYTEST_GUIDE_OK',len(docs),'guides,',checked,'local links')

def windows(z,names,uhd):
    portable_notes(z,names)
    for key in ('PastPerihelion.exe','试玩说明.txt','Controls.en.txt','NOTICE.txt','ART.md','Orbit.md',
                'RELEASE-012.md','STORY.md','Art/Meridian/Samples/sources.json','LICENSES/MIT.txt','LICENSES/OFL.txt'):
        require(key in names and z.getinfo(key).file_size>200,key)
    if 'Start-HD.cmd' in names:
        for file in ('Start-HD.cmd','Import-010.cmd','Import-010.ps1','Import-011.cmd','Import-011.ps1','SHIPYARD.txt'):
            require(same_text(z.read(file),(root/'Art/Prologue'/file).read_bytes()), 'Mismatch in '+file)
    require(same_text(z.read('NOTICE.txt'),(root/'NOTICE.txt').read_bytes()), 'Stale attribution')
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
