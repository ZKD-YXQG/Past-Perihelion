"""Prepare the local OpenHarmony payload for a UE Development build.

Use a clean DevEco export (--stage), the same UE cook (--cooked), its unpacked
UnrealPak tree (--pak-files), the source copy of the Geometry directory and a
destination rawfile/uefiles folder. Keep all engine assets local. Signed HAPs
are assembled separately in DevEco.
"""
import argparse, hashlib, json, os, re, struct, shutil
from pathlib import Path, PurePosixPath

GAME="PastPerihelion"
MOVIE=GAME+"/Content/Movies/Vigil.mp4"
REELS=tuple(GAME+"/Content/Movies/"+s+"_HD.mp4" for s in ("Yard","Berth","Approach","Front","Strike","Land"))
# The bridge and runtime must agree on the exact geometry, including the
# separate moving pieces in the power room and the three expedition kits.
def prism_files():
    root=GAME+'/Content/'
    for name in ('PrismDeck.ttf','PrismDeckStrong.ttf','PrismDisplay.ttf','OFL.txt'):
        yield root+'Typography/'+name
    for part in ('Dais','Diadem','Emissary','Gateheart','Keeper','Path','Portal','Pylon','Throne'):
        yield root+'Geometry/Prism'+part+'.pmesh'
    yield root+'Geometry/SiteHorizon.topo'
    yield root+'Geometry/SiteWorks.pmesh'
    for part in ('ArkFlight','ArkGround','SiteRCS'):
        yield root+'Geometry/'+part+'.meshbin'
    for part in ('PumpFace','PumpBreach','GroundBreach','Icefall',
                 'Cabin','Cradle','Cleaner','Recline','Bay065','Bay069','Bay073',
                 'Switchboard','Needle','Isolator','RailGate','Contactor','TerminalWall','Sledge',
                 'Dock','Arm','Lock','Bot00','Bot01','Bot02','WindRotor','Trim','Expansion','Surveyor','Impeller'):
        yield root+'Geometry/Site'+part+'.meshbin'
    for part in ('Cabin','Cradle','Cleaner','Recline','Bay065','Bay069','Bay073','TerminalWall','Switchboard','RailGate'):
        yield root+'Geometry/Site'+part+'Light.topo'
    for i in range(1,17):
        yield root+'Geometry/SiteQuarter%02d.meshbin'%i
        yield root+'Geometry/SiteQuarter%02dRoof.topo'%i
    for i in range(1,4):
        yield root+'Geometry/Kit%d.rig'%i
    for part in 'Aurora BlueMarble Facet Vacuum SurveyIce SurveyFar Stillwater LandingIce ReturnGlass Expedition District'.split():
        yield root+'Prism/M_'+part+'.uasset'
    for part in 'clouds daymap nightmap Home Engineer Flight Geology Stars Shear Rifts'.split():
        yield root+'Prism/T_P7_'+part+'.uasset'
    for part in ('Alert Awake Click Cut Deny Drive Link Load Lock Mind MusicCold MusicFail MusicGlass MusicHome '
                 'MusicNavigation MusicOrbit MusicSnow Outside Pulse Scan Storm Thrust Tick Turn Way').split():
        yield root+'Acoustics/P7_'+part+'.uasset'

HEADER=b'PPCAB01\n'
NO=re.compile(rb'(?im)^[ \t]*(?:SecurityToken|KeyStorePassword|KeyPassword|StorePassword|KeyAlias|KeyStore)\s*=.*(?:\r?\n|$)')
SAFE_EXT={'.res','.brk','.icu','.nrm','.dict','.cfu','.cnv','.spp','.dat','.ini','.uproject','.uplugin','.upluginmanifest','.json',
          '.uasset','.uexp','.umap','.ufont','.ubulk','.uptnl','.locmeta','.locres','.ushaderbytecode','.bin','.map',
          '.png','.tga','.ttf','.otf','.png','.svg','.jpg','.jpeg','.ico','.bmp','.cur','.wav','.meshbin','.topo','.rig','.pmesh','.txt','.udic'}
def digest(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def check_path(rel):
    return (rel.startswith(('Engine/',GAME+'/')) and not any(i in rel for i in ('..','\\',':','\0','/Saved/','/Binaries/','/Intermediate/'))
        and len(rel.encode())<=1024 and PurePosixPath(rel).suffix.lower() in SAFE_EXT)
def collect(opt):
    stage=opt.stage.resolve()
    files={}
    for name in (stage/'MANIFEST.txt').read_text("utf-8-sig").splitlines():
        if not name or name==MOVIE:continue
        if not check_path(name):continue
        # Skip loose editor assets. Only the target cook or pak below may supply these pairs.
        if PurePosixPath(name).suffix.lower() in ('.uasset','.umap','.uexp','.ubulk','.uptnl','.ufont'):continue
        if name.startswith("Engine/Content/Internationalization/") and not name.startswith("Engine/Content/Internationalization/icudt78l/"):continue
        if "/Metadata/" in name or name.endswith(("Crypto.json","CookedIniVersion.txt","CookedSettings.txt","ReferencedSet.txt")):continue
        src=stage/name
        if not src.resolve().is_relative_to(stage) or not src.is_file():raise ValueError(name)
        files[name]=src
    # Raw staging of EngineFonts may contain authoring headers. Only use the
    # platform-cooked headers, exports and bulk data as one inseparable set.
    for base in [opt.pak_files.resolve(),opt.cooked.resolve()]:
        for p in base.rglob('*'):
            if not p.is_file() or not p.resolve().is_relative_to(base):continue
            rel=p.relative_to(base).as_posix()
            if not check_path(rel) or "/Metadata/" in rel or "/Internationalization/" in rel:continue
            if p.suffix.lower() in ('.uasset','.uexp','.ubulk','.umap','.uptnl','.ufont','.locres','.locmeta','.ushaderbytecode','.upluginmanifest') or rel==GAME+'/AssetRegistry.bin':
                files[rel]=p
    # The launch shell can outlive the cook. Pull the version and title from
    # the current project while retaining the OpenHarmony cook format.
    settings=opt.geometry.resolve().parents[1]/'Config'/'DefaultGame.ini'
    if not settings.is_file() or b'ProjectVersion=0.0.8' not in settings.read_bytes():raise ValueError('Prepare a 0.0.8 project copy')
    files[GAME+'/Config/DefaultGame.ini']=settings
    current=settings.parents[1]
    # Never ship the name/version or obsolete module list of a previous staged build.
    for rel in ('PastPerihelion.uproject','Config/DefaultEngine.ini','Config/DefaultInput.ini','Config/OHOS/OHOSEngine.ini'):
        src=current/rel
        if not src.is_file() or not src.resolve().is_relative_to(current):raise ValueError('Missing project input '+rel)
        files[GAME+'/'+rel]=src
    files={k:v for k,v in files.items() if not k.startswith(GAME+'/Content/Geometry/')}
    for p in opt.geometry.resolve().iterdir():
        if p.is_file() and p.suffix.lower() in ('.meshbin','.topo','.rig','.pmesh'):files[GAME+'/Content/Geometry/'+p.name]=p
    for name in ('PrismDeck.ttf','PrismDeckStrong.ttf','PrismDisplay.ttf','OFL.txt'):
        path=current/'Content/Typography'/name
        if not path.is_file() or not path.resolve().is_relative_to(current):raise ValueError(name)
        files[GAME+'/Content/Typography/'+name]=path
    font="Engine/Content/EngineFonts/RobotoDistanceField.uasset"
    for key in ('RollingTub','WheelL','WheelR','SiteColdHead','SiteDropSection','SiteDownlink','SiteFallenMast','SiteProbeCase','SiteColdStack','SiteShearedValve'):
        if GAME+'/Content/Geometry/'+key+'.meshbin' not in files:raise ValueError(key)
    for name in (font,'Engine/Content/Slate/Fonts/Roboto-Regular.ttf',GAME+"/PastPerihelion.uproject",GAME+"/Config/DefaultEngine.ini",GAME+"/AssetRegistry.bin",GAME+"/Content/Geometry/RelayBench.meshbin",
                 GAME+"/Content/Geometry/RelayHall.meshbin",GAME+"/Content/Geometry/RelayGrip.meshbin",GAME+"/Content/Geometry/SiteSevered.meshbin",GAME+"/Content/Geometry/Watch.rig",GAME+"/Content/FirstLight/M_Watch.uasset",
                 "Engine/Content/Slate/Fonts/DroidSansFallback.ttf","Engine/Config/Unix/UnixEngine.ini","Engine/Config/VulkanPC/DataDrivenPlatformInfo.ini",
                 "Engine/Content/Internationalization/icudt78l/root.res"):
        if name not in files:raise ValueError('Missing '+name)
    for required in prism_files():
        if required not in files or not files[required].stat().st_size:raise ValueError(required)
    if 'Engine/Content/Slate/Fonts/DroidSansMono.ttf' not in files:
        fixed=opt.pak_files/'Engine/Content/Slate/Fonts/DroidSansMono.ttf'
        if not fixed.exists():raise ValueError('Missing monospace font')
        files['Engine/Content/Slate/Fonts/DroidSansMono.ttf']=fixed
    for key in ("Global",GAME):
        if GAME+"/Content/ShaderArchive-"+key+"-SF_VULKAN_SM5-VULKAN_SM5.ushaderbytecode" not in files:raise ValueError('Missing '+key)
    for name in files:
        if not check_path(name):raise ValueError(name)
        if name.endswith(('.uasset','.umap')) and files[name].is_relative_to(stage):
            raise ValueError(f'No target cook for {name}')
    if not (opt.cooked/font).exists() or digest(files[font])!=digest(opt.cooked/font):raise ValueError('Mismatched cooked font')
    return files

def write(opt):
    files=collect(opt)
    out=opt.out.resolve()
    if out==opt.stage.resolve() or out.is_relative_to(opt.stage.resolve()):raise ValueError('Use a separate output path')
    out.mkdir(parents=True,exist_ok=True)
    manifest={}
    path=out/'Cabin.ppr'
    ini=(Path(__file__).parent/"Native/TabletScalability.ini").read_text("utf-8-sig").strip()
    with path.with_suffix('.part').open('wb') as output:
        output.write(HEADER+struct.pack('<I',len(files))+bytes(32))
        for name,file in sorted(files.items()):
            data=file.read_bytes()
            if name.endswith('.ini'):
                data=NO.sub(b'',data)
                if name==GAME+"/Config/DefaultGame.ini":
                    data=data.replace(b'bUseIoStore=True',b'bUseIoStore=False')
                if name==GAME+"/Config/DefaultEngine.ini":
                    data=re.sub(rb'(?m)^VersionDisplayName=.+$',b'VersionDisplayName=0.0.8',data)
                    data=re.sub(rb'(?m)^StoreVersion=.+$',b'StoreVersion=8',data)
                if name=="Engine/Config/Unix/UnixEngine.ini":
                    data=data.replace(b'AudioMixerModuleName=AudioMixerSDL',b'AudioMixerModuleName=PPAudioOHOS')
                    if b'AudioMixerModuleName=PPAudioOHOS' not in data:raise ValueError('Audio profile')
                    data+=b'\n[SystemSettings]\n'+ini.encode()+b'\n'
                if NO.search(data):raise ValueError("Unclean config")
            if len(data)>512*1024*1024:raise ValueError(name)
            manifest[name]=[len(data),hashlib.sha256(data).hexdigest()]
            key=name.encode('utf-8')
            output.write(struct.pack('<HI',len(key),len(data))+key)
            output.write(data)
        encoded=json.dumps(manifest,sort_keys=True,separators=(',',':')).encode()
        output.seek(12);output.write(hashlib.sha256(encoded).digest())
    os.replace(path.with_suffix('.part'),path)
    tmp=out/MOVIE
    tmp.parent.mkdir(parents=True,exist_ok=True)
    movie=opt.film or opt.stage/MOVIE
    if movie.resolve()!=tmp:shutil.copyfile(movie,tmp)
    if digest(tmp)!=digest(movie):raise ValueError('Film mismatch')
    for name in REELS:
        src=opt.geometry.parent/'Movies'/Path(name).name
        if not src.is_file() or not src.resolve().is_relative_to(opt.geometry.resolve().parent):raise ValueError(name)
        shutil.copyfile(src,out/name)
        if digest(src)!=digest(out/name):raise ValueError('Prism cut mismatch: '+name)
    print('CABIN_OK' ,len(files),path.stat().st_size,'bytes, movie',tmp.stat().st_size,'bytes')
    print("ICU",sum('/Internationalization/' in n for n in files),'Sound',sum('/Acoustics/' in n and n.endswith('.uasset') for n in files))
    return manifest

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    for key in ('stage','pak-files','geometry','cooked','out','film'):
        parser.add_argument('--'+key,type=Path,required=key!='film')
    write(parser.parse_args())
