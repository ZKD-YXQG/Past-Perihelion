"""Decode both screening copies and compare every subtitle to the game script."""
from pathlib import Path
import argparse
import hashlib
import subprocess
import re
import sys

import av

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'Art/Prologue'))
from PrismReel import segments,times,flatten

def check(ok,why):
    if not ok:
        raise ValueError(str(why))

def subtitles(file):
    with av.open(str(file)) as mk:
        check(len(mk.streams.video)==1 and len(mk.streams.audio)==1,file)
        streams = list(mk.streams.subtitles)
        check(len(streams)==2,'Expected two tracks')
        check(not any(s.disposition.value&65 for s in streams),'Subtitles must be optional')
        offsets = [sum(times[:i]) for i in range(6)]
        chapters = mk.chapters() if callable(mk.chapters) else mk.chapters
        check(len(chapters)==len(offsets),'Chapter count')
        for i,c in enumerate(chapters):
            start=float(c['start']*c['time_base'])
            end=float(c['end']*c['time_base'])
            check(abs(start-offsets[i])<.01 and abs(end-start-times[i])<.01 and c['metadata']['title'],c)
        actual = {s.index:[] for s in streams}
        for pkt in mk.demux(streams):
            if pkt.pts is None or pkt.size<2:
                continue
            raw=bytes(pkt)
            n=int.from_bytes(raw[:2],'big')
            if n:
                line=raw[2:2+n].decode('utf-8')
                start=float(pkt.pts*pkt.time_base)
                end=float((pkt.pts+pkt.duration)*pkt.time_base)
                actual[pkt.stream.index].append((start,end,line))
        for column,(stream,lang) in enumerate(zip(streams,('zho','eng'))):
            check(stream.metadata.get('language')==lang,(file,stream.metadata))
            expected = [(offsets[id]+a,offsets[id]+b,(zh,en)[column]) for id,a,b,tag,zh,en in flatten()]
            events=actual[stream.index]
            check(len(events)==len(expected),(file,lang,len(events)))
            for (a,b,text),(x,y,label) in zip(events,expected):
                check(text==label and abs(x-a)<.005 and abs(y-b)<.005,(lang,a,b,x,y,label,text))
            print('CAPTION_OK',file.name,lang,len(events),flush=True)

def pictures(path, size, count):
    """Index compressed frames by presentation time, independent of B-frame order."""
    result = [None] * count
    with av.open(str(path)) as container:
        check(len(container.streams.video) == 1, path)
        stream = container.streams.video[0]
        check((stream.width, stream.height) == size, (path, size))
        for packet in container.demux(stream):
            if packet.size == 0:
                continue
            check(packet.pts is not None, (path, 'missing timestamp'))
            at = packet.pts * stream.time_base * 60
            check(at.denominator == 1 and 0 <= at < count, (path, at))
            index = int(at)
            check(result[index] is None, (path, 'duplicate timestamp', index))
            result[index] = hashlib.sha256(packet).digest()
    check(None not in result, (path, 'missing frame'))
    return result


def match_reels(film, folder, key):
    """The linear cut must carry the same video samples as every in-game reel.
    Audio and subtitle packets are mastered separately and intentionally differ.
    """
    size = (3840, 1608) if key == '4K' else (1920, 804)
    master = pictures(film, size, 60 * sum(times))
    begin = 0
    for (name, _), seconds in zip(segments, times):
        source = folder / (name + '_' + key + '.mp4')
        reel = pictures(source, size, 60 * seconds)
        for frame, digest in enumerate(reel):
            check(master[begin + frame] == digest, (film.name, name, 'frame', frame + 1))
        begin += len(reel)
    check(begin == len(master), (film.name, begin))
    print('REELS_MATCH', film.name, begin, 'video packets', flush=True)


def decode(file,ffmpeg):
    cmd = [ffmpeg,'-nostdin','-hide_banner','-loglevel','error','-progress','pipe:1','-nostats',
           '-xerror','-threads','4','-i',str(file),'-map','0:v','-map','0:a','-fps_mode','passthrough','-f','null','-']
    log=subprocess.run(cmd,stdout=subprocess.PIPE,text=True,check=True).stdout
    n=int(re.findall(r'(?m)^frame=\s*(\d+)',log)[-1])
    check('progress=end' in log and n==60*sum(times),(file,n))
    print('FULL_DECODE_OK',file.name,n,flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('deliverables',type=Path)
    p.add_argument('--ffmpeg',default='ffmpeg')
    p.add_argument('--captions-only',action='store_true')
    p.add_argument('--reels',type=Path,help='Compare video packets against both sets of game reels')
    p.add_argument('--study',action='store_true')
    a=p.parse_args()
    kinds=('HD',) if a.study else ('4K','HD')
    items=[a.deliverables/'Asteria-HD60.mp4'] if a.study else [a.deliverables/f'Relay-0.1.0-{key}60.mp4' for key in kinds]
    if (a.deliverables/'Meridian-0.1.1-HD60.mp4').is_file():
        items=[a.deliverables/f'Meridian-0.1.1-{key}60.mp4' for key in kinds]
    for film in items:
        subtitles(film)
    if a.reels is not None:
        for path,key in zip(items,kinds):
            match_reels(path,a.reels,key)
    if not a.captions_only:
        for film in items:
            decode(film,a.ffmpeg)
