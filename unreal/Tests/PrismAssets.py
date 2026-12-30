"""Offline source sanity checks. No Unreal, graphics driver or credentials required.

Use --plates to verify the original art inputs when rebuilding the film.
Use --without-reels while the negative is still rendering.
"""
from pathlib import Path
import argparse
import hashlib
import json
import math
import re
import struct
import zlib
import sys

root = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(root / 'Art/Prologue'), str(root.parent / 'harmony')]
from PackCabin import GAME, MOVIE, REELS, prism_files
from PrismReel import flatten, times, segments, length, new, held

def check(condition, what):
    if not condition:
        raise ValueError(str(what))

def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()

def load(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))

def gamepath(path):
    return root / Path(path).relative_to(GAME)

def audio():
    lib = root / 'Audio/PrismSources'
    hashes = load(lib / 'sources.json')
    known = set()
    for stem,(pack,sha) in hashes.items():
        check(pack in ('sci-fi-sounds','impact-sounds','interface-sounds'), pack)
        check('CC0' in (lib / pack / 'License.txt').read_text('utf-8-sig'), pack)
        wave = lib / pack / (stem+'.ogg')
        check(wave.is_file() and digest(wave)==sha, wave)
        known.add(wave)
    check(known==set(lib.rglob('*.ogg')), 'Unexpected source sound')
    added = {p.name for p in (root / 'Content/Acoustics').glob('P7_*.uasset')}
    check(added=={Path(s).name for s in prism_files() if 'Acoustics/' in s}, 'Mix set')
    print('ARCHIVE',len(known),'CC0 reference effects')
    stage = root/'Audio/PrismStage'
    takes = load(stage/'recordings.json')
    check({p.stem for p in stage.glob('*.flac')}==set(takes), 'Lossless input set')
    check(len(takes)==17 and sum(x['seconds'] for x in takes.values())==1119, 'Recording durations')
    for name,spec in takes.items():
        f = stage/(name+'.flac')
        check(digest(f)==spec['sha256_file'] and len(spec['sha256_pcm16le'])==64, f)
        with f.open('rb') as src:
            header=src.read(26)
            # FLAC STREAMINFO packed sample rate, channels, depth and sample count
            fields=int.from_bytes(header[18:26],'big')
            check(header[:4]==b'fLaC' and header[4]&127==0, f)
            check(fields>>44==48000 and (fields>>41)&7==1 and (fields>>36)&31==15, f)
            check(fields&((1<<36)-1)==48000*spec['seconds'], f)
    allwaves={p.stem for p in (root/'Content/Acoustics').glob('*.uasset')}
    check(len(allwaves)==89 and len(added)==25, 'All crew and Prism voices')
    check(not list(stage.glob('*.dat')), 'Unexpected private state')
    # Keep both bundled notices available before the first cook or mobile export.
    for source in (root/'NOTICE.txt', root.parent/'LICENSES/MIT.txt'):
        copy = root/'Content/Typography'/source.name
        check(copy.is_file() and copy.read_bytes() == source.read_bytes(), 'Update '+str(copy))
    print('SOUND',len(takes),'lossless sessions,',len(allwaves),'game cues')

def works(blob):
    from ServicePlan import Yard
    from CircuitBook import render
    from Propulsion import header
    source=root/'Source/PastPerihelion'
    check((source/'PrismCircuits.inc').read_text('utf8')=='\n'.join(render())+'\n','Refresh inspection nodes')
    check((source/'PrismPorts.h').read_text('utf8').strip()=='\n'.join(header()).strip(),'Refresh pressure outlets')
    board=Yard().build()
    counts=board.check()
    signature,size,tracks=struct.unpack_from('<8sII',blob)
    check(signature==b'PPSYS010' and size==23 and tracks==len(board.lines),'As-built ship missing')
    cursor=16
    faces=0
    for i in range(size):
        ordinal,raw,block=struct.unpack_from('<3I',blob,cursor)
        cursor+=12
        check(ordinal==i and 0<raw<=16000000 and raw%40==0 and cursor+block<=len(blob),'Invalid stream')
        data=zlib.decompress(blob[cursor:cursor+block]);cursor+=block
        check(len(data)==raw and len(data)>=40*100,i)
        for record in struct.iter_unpack('<I9f',data):
            check(record[0]<12 and all(-30000<v<30000 for v in record[1:]),i)
            faces+=1
    check(cursor==len(blob),'Unused tray bytes')
    check(len(counts)==11 and len(board.doors)==289 and len(board.nodes)==1107,'Incorrect service graph')
    print('SYSTEMS',size,'trays',faces,'facets',tracks,'branches',len(board.doors),'access points')

def geometry():
    folder = root / 'Content/Geometry'
    for item in prism_files():
        file = gamepath(item)
        check(file.is_file() and file.stat().st_size>16,item)
    body = (folder / 'Watch.rig').read_bytes()
    check(body[:4]==b'WTC4', 'Watch.rig header')
    kits = []
    batches=[]
    for i in range(4):
        path = folder / ('Watch.rig' if i==0 else 'Kit%d.rig'%i)
        blob = path.read_bytes()
        check(blob[:184]==body[:184] and (len(blob)-184)%47==0, 'Rig mismatch '+path.name)
        joints = set(blob[184::47])
        check(joints and max(joints)<15,path)
        check(i or joints==set(range(15)), 'Missing base joints')
        check(max(blob[185::47])<13,'Unmapped visor or cloth material')
        if i:
            raw=body[184:]+blob[184:]
            batches.append(len(set(zip(raw[::47],raw[1::47]))))
        kits.append((len(blob)-184)//47)
    check(batches==[109,109,110], 'Inspect new kit sections')
    check((root/'Content/Prism/M_Expedition.uasset').stat().st_size>4000,'Rebuild MobileSurface.py')
    print('EXPEDITION',sum(batches),'joint and material groups packed into 45 joint sections')
    print('SUITS', [kits[0]+n for n in kits[1:]],'triangles each, shared 15-joint bind pose')
    count = 0
    works((folder/'SiteWorks.pmesh').read_bytes())
    for scene in folder.glob('Prism*.pmesh'):
        blob = scene.read_bytes()
        key, n = struct.unpack_from('<4sI',blob)
        check(key==b'PPX7' and n>0 and len(blob)==8+n*46,scene)
        count += n
    for key,expected in [('Emissary',36510),('Keeper',36510),('Throne',10612),('Diadem',8100)]:
        file=folder/('Prism'+key+'.pmesh')
        n=struct.unpack_from('<I',file.read_bytes(),4)[0]
        check(n==expected, 'Re-export the spherical kernel: '+key)
    print('PRISM',count,'triangles in mesh library')
    count = 0
    propeller = (folder/'SiteImpeller.meshbin').read_bytes()
    points = [x[1+i:4+i] for x in struct.iter_unpack('<I9f',propeller) for i in (0,3,6)]
    check(16.0 < max(math.hypot(x,y) for x,y,z in points) < 16.6, 'Impeller must clear its duct')
    check(all(abs(z)<4.5 for x,y,z in points), 'Impeller pivot')
    check((folder/'SiteSurveyor.meshbin').stat().st_size>40*15000,'Survey airframe')
    for scene in sorted(folder.glob('*.meshbin')):
        blob = scene.read_bytes()
        check(blob and len(blob)%40==0,scene)
        for record in struct.iter_unpack('<I9f',blob):
            check(all(map(math.isfinite,record[1:])),scene)
            count += 1
    print('RUNTIME GEOMETRY',count,'triangles in mesh library')
    hull=(folder/'ArkGround.meshbin').read_bytes()
    upper=(folder/'SiteHorizon.topo').read_bytes()
    check(upper[:8]==b'PPAIR008' and len(upper)==12+len(hull)//40, 'Horizon mesh table')
    stamp=2166136261
    for c in hull:stamp=((stamp^c)*16777619)&0xffffffff
    check(stamp==int.from_bytes(upper[8:12],'little'),'Aerial visibility list must match ArkGround')
    check(set(upper[12:])=={0,1} and sum(upper[12:])>.45*(len(upper)-12),'Horizon coverage')
    print('AERIAL HULL',sum(upper[12:]),'of',len(upper)-12)
    near=sky=0
    for i in range(1,17):
        stem='SiteQuarter%02d'%i
        block=(folder/(stem+'.meshbin')).read_bytes()
        roof=(folder/(stem+'Roof.topo')).read_bytes()
        check(roof[:8]==b'PPROOF08' and len(roof)==12+len(block)//40,stem+' dimensions')
        stamp=2166136261
        for c in block:stamp=((stamp^c)*16777619)&0xffffffff
        check(stamp==int.from_bytes(roof[8:12],'little'),stem+' rebuild after geometry change')
        check(set(roof[12:])=={0,1} and sum(roof[12:])>.45*(len(roof)-12),stem+' aerial coverage')
        check(all(visible for visible,slot in zip(roof[12:],block[::40]) if slot in (4,5,7,10)),stem+' lamps')
        sky+=sum(roof[12:]);near+=len(block)//40
    print('AERIAL WORKSITES',sky,'of',near)
    samples=0
    for part in ('Cabin','Cradle','Cleaner','Recline','Bay065','Bay069','Bay073','TerminalWall','Switchboard','RailGate'):
        base=folder/('Site'+part)
        geometry=base.with_suffix('.meshbin').read_bytes()
        light=(folder/(base.name+'Light.topo')).read_bytes()
        check(len(light)==12+len(geometry)//40*9 and light[:8]==b'PPLIGHT1',part+' light layout')
        stamp=2166136261
        for c in geometry:stamp=((stamp^c)*16777619)&0xffffffff
        check(stamp==int.from_bytes(light[8:12],'little'),part+' light data is for an older mesh')
        check(min(light[12::3])<64 and max(light[12::3])>225,part+' light range')
        samples+=(len(light)-12)//3
    print('ROOM LIGHT',samples,'corners, ten mesh signatures')

def startup_art():
    """Keep the packaged smoke test in sync with the pawn's named art slots."""
    src = root / 'Source/PastPerihelion'
    pawn = (src / 'PrismPawn.cpp').read_text('utf-8-sig')
    probe = (src / 'PrismVerify.cpp').read_text('utf-8-sig')
    folder = root / 'Content/Prism'
    groups = re.findall(
        r'for\s*\(\s*const TCHAR\s*\*\s*name\s*:\s*\{([^}]+)\}\s*\)\s*\{\s*'
        r'const FString path\s*=\s*FString::Printf\(TEXT\("/Game/Prism/(T_P7_|M_)%s\.',
        pawn)
    for label, prefix in [('textures', 'T_P7_'), ('materials', 'M_')]:
        found = re.search(r'const TCHAR\s*\*\s*'+label+r'\[\]\s*=\s*\{([^}]+)\}', probe)
        check(found, 'Missing startup verifier list for '+label)
        pattern = r'TEXT\("(\w+)"\)'
        names = re.findall(pattern, found[1])
        loaded = [name for group, kind in groups if kind == prefix for name in re.findall(pattern, group)]
        check(names and len(names) == len(set(names)) and sorted(names) == sorted(loaded),
              (label, 'Check the startup loader and install test', sorted(set(names) ^ set(loaded))))
        for name in names:
            asset = folder / (prefix + name + '.uasset')
            check(asset.is_file() and asset.stat().st_size > 0, asset.name)
        print('STARTUP_ART', label, len(names))
    new_sounds=set(re.findall(r'TEXT\("(P9_\w+)"\)',(src/'PrismEcho.cpp').read_text('utf8')))
    verify_sounds=re.search(r'const TCHAR\s*\*\s*signals\[\]\s*=\s*\{([^}]+)\}',probe)
    check(verify_sounds,'Missing signal verifier')
    signal_set={'P9_'+k for k in re.findall(pattern,verify_sounds[1])}
    cooked={f.stem for f in (folder/'Signals').glob('P9_*.uasset') if f.stat().st_size>0}
    check(len(new_sounds)==19 and cooked==signal_set==new_sounds,'Missing live signal')
    print('STARTUP_AUDIO', len(cooked))


def scripts():
    release = load(root.parent / 'docs/project/releases.json')
    check(list(release['reels_seconds'].items()) ==
          [(name, duration) for (name, _), duration in zip(segments, times)], 'Registry reel order or timing')
    ue = root / 'Source/PastPerihelion'
    captions = (ue / 'PrismCaptions.inc').read_text('utf-8-sig').splitlines()[1:]
    bridge = (root.parent / 'harmony/Native/PrismFilm.ets').read_text('utf-8-sig')
    lines = list(flatten())
    def quoted(text):
        return json.dumps(text,ensure_ascii=False)
    def wide(text):
        return 'TEXT('+quoted(text)+')'
    check(len(captions)==len(lines)==42, 'Line count')
    for actual,(i,a,b,tag,zh,en) in zip(captions,lines):
        check(zh and en and zh!=en and a<b<=times[i],tag)
        check(actual=='{%d,%.3ff,%.3ff,%s,%s,%s},'%(i,a,b,wide(tag),wide(zh),wide(en)),tag)
        ark = f'if (clip === {i+1} && time >= {a:.3f} && time < {b:.3f}) {{ return english ? {quoted(en)} : {quoted(zh)}; }}'
        check(ark in bridge,'ArkUI cue '+tag)
        check('林娜' not in zh and 'Lina' not in en,'Auxiliary intelligence appeared before consent')
    journey = (ue / 'PrismJourney.h').read_text('utf-8-sig')
    durations = re.search(r'ClipDuration\[6\]=\{([^}]+)\}', journey)
    check(durations and list(map(int,durations.group(1).split(',')))==times,'Handoff timings')
    shots = [s for _,cut in segments for s in cut]
    check(len(set(shots))==len(shots)==26 and sum(times)==286,'Edit')
    check(set(shots)==new and len(held)==13 and 'sentience' not in held and 'disconnect' in held,'Reel sources')
    check(sum(length[s] for s in new-held)==170,'Relay exposures')
    start={};t=0
    for key in shots:
        start[key]=t
        t+=length[key]
    check(all(start[k]==v for k,v in {'bootstrap':40,'genesis':46,'post':53,'crossing':67,'vault':83,'stasis':100,'interrupt':155,
                'sentience':163,'answer':171,'disconnect':200,'graze':206,'corehit':221,'bowshock':245,'strikeice':257}.items()), 'Pickup continuity')
    check(tuple(Path(file).stem for file in REELS)==tuple(label+'_HD' for label,_ in segments),'HAP film index')
    for index,reel in enumerate(REELS):
        check(f"if (clip === {index+1}) {{ return $rawfile('uefiles/{reel}'); }}" in bridge,reel)
    sys.path.insert(0,str(root/'Art/Zenith'))
    import Splice
    from collections import Counter
    check(list(Splice.REELS)==[q[0] for q in segments],'Edit order')
    clock=[]
    for name,seconds in zip(Splice.REELS,times):
        roll=list(Splice.segments(name))
        check(roll[-1][-1].out==seconds*60,name+' duration')
        for first,samples,take in roll:
            check(take.src+samples-1 <= (Splice.NEW[take.roll] if take.roll in Splice.NEW else length[take.roll]*60),take)
            if take.roll=='Holdover':clock.append(name)
    check(clock==['Approach','Front','Land'],'Reference clock continuity')
    effects=Counter(take.method for reel in Splice.REELS.values() for take in reel if take.handle)
    print('CAPTIONS',len(lines),'bilingual cues,',sum(map(len,Splice.REELS.values())),'shots,',sum(effects.values()),'overlaps,',sum(times)*60,'frame slots')

def movies():
    for file in (MOVIE,*REELS):
        path=gamepath(file)
        check(path.is_file() and 100000<path.stat().st_size<99000000,path)
        with path.open('rb') as inp:
            check(inp.read(8)[4:]==b'ftyp',path)
        if file!=MOVIE:
            master = root/'Saved/KeplerReels'/path.name
            if master.is_file():
                check(digest(master)==digest(path),'Stale movie '+path.name)
    print('MOVIES 6 HD + 1 archive')

def main():
    p = argparse.ArgumentParser()
    p.add_argument('--plates',type=Path)
    p.add_argument('--without-reels',action='store_true')
    args=p.parse_args()
    if args.plates:
        for name,sha in load(root/'Art/Prism/Plates.json').items():
            check(digest(args.plates/name)==sha,name)
        print('PLATES OK')
    scripts()
    startup_art()
    audio()
    geometry()
    if not args.without_reels:
        movies()
    print('PRISM_ASSETS_OK')

if __name__=='__main__':
    main()
