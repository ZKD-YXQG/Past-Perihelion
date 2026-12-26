"""Validate the debug or unsigned release HAP's runtime volume, ABI and media assets.
Authenticity is checked by the device on install. Never export signing data.
"""
from pathlib import Path
from zipfile import ZipFile
import argparse, hashlib, struct, json
from PackCabin import check_path, NO, GAME, MOVIE, HEADER, REELS, prism_files

def check(path, master=None, public=False, bundle='com.pastperihelion.firstlight'):
    with ZipFile(path) as z:
        names=set(z.namelist())
        if len(names)!=len(z.infolist()):raise ValueError('duplicate path')
        deny=('.cer','.p12','.pfx','.p7b','.csr','.pem','.keystore','.jks','.pdb','.hpp','.cpp','.cc','.log','.dmp')
        if any(n.lower().endswith(deny) for n in names):raise ValueError('non-runtime artifacts')
        metadata=json.loads(z.read('module.json'))
        app=metadata['app']
        if public:
            if not master:raise ValueError('Pass the approved movie to --film')
            if not path.name.endswith('-unsigned.hap'):raise ValueError('Select the unsigned build output')
            if app.get('debug',True) or app.get('buildMode')!='release':raise ValueError('Release shell required')
            if metadata['module'].get('requestPermissions'):raise ValueError('Unexpected permissions')
            if any(s.endswith(('.p7b','.profile','.csr','.pfx','.key','.crt','.p8','.jks','.cer','.pem')) for s in names):raise ValueError('Local signing artifacts')
            doc=z.read('resources/rawfile/NOTICE.txt')
            if any(author not in doc for author in (b'panedioic',b'Julien Kaspar',b'Solar System Scope',b'Kenney',b'OpenAI GPT',b'OpenAI Sound')):
                raise ValueError('Missing credits')
            if b'MIT License' not in z.read('resources/rawfile/MIT.txt'):raise ValueError('MIT notice')
            if any('build-profile.json5' in s or 'local.properties' in s for s in names):raise ValueError('Local settings')
            if any(s.startswith('libs/') and not s.startswith('libs/arm64-v8a/') for s in names):raise ValueError('Unexpected architecture')
        libs=[s.split('/')[-1] for s in names if s.startswith('libs/arm64-v8a/libPastPerihelion') and s.endswith('.so')]
        if len(libs)!=1:raise ValueError('Expected a single game runtime')
        runtime=libs[0]
        if app['bundleName']!=bundle:raise ValueError('Bundle mismatch')
        if app.get('versionName')!='0.0.7' or app.get('versionCode')!=7:raise ValueError('Wrong application version')
        for n in ('libentry.so','libc++_shared.so',runtime):
            with z.open('libs/arm64-v8a/'+n) as lib:
                head=lib.read(8*1024*1024)
                if head[:5]!=b'\x7fELF\x02' or int.from_bytes(head[18:20],'little')!=183:raise ValueError(n)
                if n=='libentry.so' and runtime.encode() not in head:raise ValueError('Bridge dependency mismatch')
                if n==runtime and b'libohaudio.so' not in head:raise ValueError('Audio integration')
                if n!='libc++_shared.so' and any(item not in head for item in (b'PPFilmRequest',b'PPFilmNotify')):raise ValueError('Video bridge '+n)
        base='resources/rawfile/uefiles/'
        with z.open(base+MOVIE) as f:
            first=f.read(8)
            if first[4:]!=b'ftyp':raise ValueError('Expected MP4')
            h=hashlib.sha256()
            h.update(first)
            while chunk:=f.read(1<<20):h.update(chunk)
        if master:
            with master.open('rb') as original:
                if h.digest()!=hashlib.file_digest(original,'sha256').digest():raise ValueError('Incorrect cut of the opening')
        for reel in REELS:
            with z.open(base+reel) as inp:
                prefix=inp.read(8)
                if prefix[4:]!=b'ftyp':raise ValueError(reel)
                sha=hashlib.sha256(prefix)
                while buf:=inp.read(1<<20):sha.update(buf)
            if master:
                ref=master.parent/Path(reel).name
                if not ref.is_file():raise ValueError('Missing reference '+str(ref))
                with ref.open('rb') as data:
                    if sha.digest()!=hashlib.file_digest(data,'sha256').digest():raise ValueError('Stale reel: '+reel)
        seen={}
        with z.open(base+'Cabin.ppr') as f:
            if f.read(8)!=HEADER:raise ValueError('header')
            count=struct.unpack('<I',f.read(4))[0]
            expected=f.read(32)
            for _ in range(count):
                length,size=struct.unpack('<HI',f.read(6))
                name=f.read(length).decode()
                if not check_path(name) or name in seen or size>512*1024*1024:raise ValueError('Invalid asset')
                data=f.read(size)
                if len(data)!=size:raise ValueError(name)
                if name.endswith('.ini') and NO.search(data):raise ValueError('Local config')
                if name=='Engine/Config/Unix/UnixEngine.ini' and b'AudioMixerModuleName=PPAudioOHOS' not in data:raise ValueError('Mixer')
                if name==GAME+'/Config/DefaultGame.ini' and b'ProjectVersion=0.0.7' not in data:raise ValueError('Game version mismatch')
                seen[name]=[size,hashlib.sha256(data).hexdigest()]
            if f.read(1):raise ValueError('trailing bytes')
            actual=hashlib.sha256(json.dumps(seen,sort_keys=True,separators=(',',':')).encode()).digest()
            if actual!=expected:raise ValueError('inconsistent volume')
        need=('Engine/Content/EngineFonts/RobotoDistanceField.uasset','Engine/Content/EngineFonts/RobotoDistanceField.uexp',
              'Engine/Config/Unix/UnixEngine.ini','Engine/Config/VulkanPC/DataDrivenPlatformInfo.ini','Engine/Content/Slate/Fonts/DroidSansFallback.ttf',
              GAME+'/Config/DefaultGame.ini',GAME+'/Content/Geometry/RelayGrip.meshbin',GAME+'/Content/Geometry/RelayHall.meshbin',
              GAME+'/Content/Geometry/RelayDrum.meshbin',GAME+'/Content/Geometry/RelayCrush.meshbin',GAME+'/Content/Geometry/RelayJack.meshbin',GAME+'/Content/Geometry/Watch.rig',GAME+'/Content/Geometry/SiteSevered.meshbin',
              GAME+'/Content/ShaderArchive-Global-SF_VULKAN_SM5-VULKAN_SM5.ushaderbytecode',GAME+'/Content/ShaderArchive-PastPerihelion-SF_VULKAN_SM5-VULKAN_SM5.ushaderbytecode')
        need+=tuple(prism_files())
        for n in need:
            if not seen.get(n,[0])[0]:raise ValueError(n)
        waves=sum(k.endswith('.uasset') and '/Acoustics/' in k for k in seen)
        if waves<89:raise ValueError('Missing audio files')
        if z.testzip():raise ValueError('bad zip')
        print('TABLET_HAP_OK',count,'items,',waves,'waves, arm64, media bridge,',path.stat().st_size,'bytes')
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('package',type=Path)
    p.add_argument('--film',type=Path,help='Verify the entire mobile movie byte for byte')
    p.add_argument('--public',action='store_true',help='Require a release-mode shell, unsigned filename and clean manifest')
    p.add_argument('--bundle',default='com.pastperihelion.firstlight')
    args=p.parse_args()
    check(args.package,args.film,args.public,args.bundle)
