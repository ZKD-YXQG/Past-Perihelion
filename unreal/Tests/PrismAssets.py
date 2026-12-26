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
import sys

root = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(root / 'Art/Prologue'), str(root.parent / 'harmony')]
from PackCabin import GAME, MOVIE, REELS, prism_files
from PrismReel import flatten, times, segments, length, new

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
    check(len(takes)==13 and sum(x['seconds'] for x in takes.values())==1002, 'Recording durations')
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

def geometry():
    folder = root / 'Content/Geometry'
    for item in prism_files():
        file = gamepath(item)
        check(file.is_file() and file.stat().st_size>16,item)
    body = (folder / 'Watch.rig').read_bytes()
    check(body[:4]==b'WTC4', 'Watch.rig header')
    kits = []
    for i in range(4):
        path = folder / ('Watch.rig' if i==0 else 'Kit%d.rig'%i)
        blob = path.read_bytes()
        check(blob[:184]==body[:184] and (len(blob)-184)%47==0, 'Rig mismatch '+path.name)
        joints = set(blob[184::47])
        check(joints and max(joints)<15,path)
        check(i or joints==set(range(15)), 'Missing base joints')
        kits.append((len(blob)-184)//47)
    print('SUITS', [kits[0]+n for n in kits[1:]],'triangles each, shared 15-joint bind pose')
    count = 0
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
    check(len(captions)==len(lines)==40, 'Line count')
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
    check(len(set(shots))==len(shots)==23 and sum(times)==227,'Edit')
    check(sum(length[s] for s in shots if s in new)==131,'New shots')
    start={};t=0
    for key in shots:
        start[key]=t
        t+=length[key]
    check(all(start[k]==v for k,v in {'post':16,'vault':43,'stasis':57,'interrupt':105,
                'sentience':120,'disconnect':148,'graze':154,'corehit':166,'bowshock':186,'strikeice':198}.items()), 'Pickup continuity')
    check(tuple(Path(file).stem for file in REELS)==tuple(label+'_HD' for label,_ in segments),'HAP film index')
    for index,reel in enumerate(REELS):
        check(f"if (clip === {index+1}) {{ return $rawfile('uefiles/{reel}'); }}" in bridge,reel)
    print('CAPTIONS',len(lines),'bilingual cues,',len(shots),'shots,',sum(times)*60,'frame slots')

def movies():
    for file in (MOVIE,*REELS):
        path=gamepath(file)
        check(path.is_file() and 100000<path.stat().st_size<99000000,path)
        with path.open('rb') as inp:
            check(inp.read(8)[4:]==b'ftyp',path)
        if file!=MOVIE:
            master = root/'Saved/PrismReels'/path.name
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
    audio()
    geometry()
    if not args.without_reels:
        movies()
    print('PRISM_ASSETS_OK')

if __name__=='__main__':
    main()
