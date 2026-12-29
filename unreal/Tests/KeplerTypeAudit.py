"""Capture-time glyph audit for the real canvas. Feed a PrismPlay.ps1 -Ink log.
Coordinates are the actual placed glyph origin and measured width. Overlaps
are conservative review candidates, e.g. the map may sit behind a modal.
"""
from pathlib import Path
import argparse, itertools, json, re
p=argparse.ArgumentParser()
p.add_argument('logs',nargs='+',type=Path)
p.add_argument('--json',type=Path)
p.add_argument('--strict',action='store_true')
mode=p.add_mutually_exclusive_group()
mode.add_argument('--language',choices=['zh','en'],help='Check all onscreen captions from PrismMedia -Ink')
mode.add_argument('--transcript',choices=['zh','en'],help='Check every tag, timecode and line rendered by PrismBook -Ink')
mode.add_argument('--captions-off',action='store_true',help='Check the two caption-free snapshots from PrismTransport -Ink')
args=p.parse_args()

def flight_cues():
    # Read the same generated rows as UE, including independent editorial cuts.
    path=Path(__file__).resolve().parents[1]/'Source/PastPerihelion/PrismCaptions.inc'
    for raw in path.read_text('utf-8-sig').splitlines():
        line=raw.strip()
        if not line or line.startswith('//'):continue
        fields=re.match(r'^\{(\d+),([\d.]+)f,([\d.]+)f,',line)
        strings=re.findall(r'TEXT\(("(?:\\.|[^"\\])*")\)',line)
        if not fields or len(strings)!=3:raise ValueError('Unexpected flight caption row')
        yield int(fields[1]),float(fields[2]),float(fields[3]),*map(json.loads,strings)

def check(path):
    groups={}
    still={}
    pins,links={},{}
    log=path.read_text('utf-8-sig',errors='replace')
    if 'PRISM_PASS' not in log:raise ValueError('No final status '+path.name)
    where=re.search(r'\bResX=(\d+).*?\bResY=(\d+)',log,re.I)
    if not where:raise ValueError('Missing dimensions')
    w,h=map(int,where.groups())
    shot='-'
    for line in log.splitlines():
        if 'PRISM_STILL ' in line:
            shot=line.split('PRISM_STILL ',1)[1].split(' ',1)[0]
        if 'PIN8 ' in line:
            values=line.split('PIN8 ',1)[1].split()
            tick,idx,visible=map(int,values[:3])
            pins.setdefault(tick,{})[idx]=(visible,*map(float,values[3:]))
        if 'LINK8 ' in line:
            values=line.split('LINK8 ',1)[1].split()
            tick,idx=map(int,values[:2])
            links.setdefault(tick,[]).append((idx,*map(float,values[2:])))
        if 'INK8 ' not in line:continue
        data=line.split('INK8 ',1)[1].split(maxsplit=10)
        if len(data)!=11:continue
        tick,phase,modal,face,design,size=map(int,data[:6])
        x,y,span,budget=map(float,data[6:10])
        if not data[-1].strip():continue
        groups.setdefault(tick,[]).append((modal,face,size,x,y,span,budget,design,data[-1]))
        still[tick]=shot
    assert groups,path.name
    stats={'screens':len(groups),'runs':0,'resolution':[w,h],'fit':0,'small':[],'edge':[],'overlap':[],'budget':[]}
    # Map projections use virtual HUD units. Check the captured layout
    # independently, including leader strokes crossing translucent cards.
    stats.update(pins=0,strokes=0,map_conflicts=[])
    def through(rect,x,y,u,v):
        l,t,r,b=rect
        if max(x,u)<l-1 or min(x,u)>r+1 or max(y,v)<t-1 or min(y,v)>b+1:
            return False
        cross=[(i-x)*(v-y)-(j-y)*(u-x) for i in (l-1,r+1) for j in (t-1,b+1)]
        return min(cross)<=0<=max(cross)
    for stamp,markers in pins.items():
        cards={i:row[3:] for i,row in markers.items() if row[0]}
        page=still.get(stamp,stamp)
        stats['pins']+=len(markers)
        for idx,(visible,x,y,*_) in markers.items():
            if not visible:stats['map_conflicts'].append([page,'missing',idx])
            for key,(l,t,r,b) in cards.items():
                if l-8<x<r+8 and t-8<y<b+8:
                    stats['map_conflicts'].append([page,'pin',idx,key])
        for idx,box in cards.items():
            l,t,r,b=box
            for key,(a,c,d,f) in cards.items():
                if key>idx and l<d+3 and r+3>a and t<f+3 and b+3>c:
                    stats['map_conflicts'].append([page,'card',idx,key])
        for idx,x,y,u,v in links.get(stamp,[]):
            stats['strokes']+=1
            for key,box in cards.items():
                if key!=idx and through(box,x,y,u,v):
                    stats['map_conflicts'].append([page,'leader',idx,key])
    k=min(w/1600,h/900)
    for tick,items in groups.items():
        page=still[tick]
        for modal,face,px,x,y,width,budget,design,label in items:
            stats['runs']+=1
            if design>px:stats['fit']+=1
            if not 0<=x+1 or x+width>w+1 or y< -1 or y+px*1.12>h+2:
                stats['edge'].append([page,label[:45],x,y,width])
            if budget>0 and width>budget+.5:
                stats['budget'].append([page,label[:43],width,budget])
            if px<min(12.,max(9.,k*13.8)) or px<.731*design:
                stats['small'].append([page,label[:50],px,design])
        for a,b in itertools.combinations(items,2):
            if a[0]!=b[0]:continue
            overlap=min(a[3]+a[5],b[3]+b[5])-max(a[3],b[3])
            if overlap<max(2.51,4.51*k):continue
            def top(i):return i[4]+i[2]*(.23 if i[1]==3 else .284)
            def bottom(i):return top(i)+i[2]*(.78 if i[1]==3 else .921)
            dy=min(bottom(a),bottom(b))-max(top(a),top(b))
            if dy>max(1.,min(a[2],b[2])*.165):
                stats['overlap'].append([page,a[-1][:27],b[-1][:27],round(overlap,1),round(dy,1)])
    if args.language or args.transcript or args.captions_off:
        cues=list(flight_cues())
        if {row[0] for row in cues}!=set(range(6)):raise ValueError('Expected six populated reels')
        # The actual Slate run can contain two separate lines. Reassemble
        # only spans from this cue, allowing whitespace at the line break.
        compact=lambda word:re.sub(r"\s+", "", word)
    if args.captions_off:
        if 'PRISM_CAPTIONS_OK off, paused, resumed, off' not in log:
            raise ValueError('Missing caption toggle and resume check')
        for name in ['01-Running','03-Thrust']:
            sample=[rows for frame,rows in groups.items() if still[frame]==name]
            if len(sample)!=1:raise ValueError('Missing caption-free sample '+name)
            labels=[row[-1] for row in sample[0]]
            if any(tag in labels or compact(zh) in compact(''.join(labels)) or compact(en) in compact(''.join(labels))
                   for _,_,_,tag,zh,en in cues):
                raise ValueError('Caption or track exposed on '+name)
        stats['clean_reels']=2
    if args.transcript:
        # One snapshot per reader page, separate from the restart bookmark.
        # A page consists of three ordered groups, each with time, tag and
        # one or more body lines. Ignore the navigation and header controls.
        by_title={still[t]:rows for t,rows in groups.items() if still[t].startswith('Log_')}
        for reel in range(6):
            track=[r for r in cues if r[0]==reel]
            for start in range(0,len(track),3):
                page=f'Log_{reel}_{start}'
                if page not in by_title:raise ValueError(f'Missing page {page}')
                rows=by_title.pop(page)
                # The language switch, ESC, and navigation labels can share
                # the book face. Bind each body to its own time/tag pair so
                # a word moved into a neighbouring entry cannot pass.
                mono=[j for j,r in enumerate(rows) if r[1]==3]
                lines=track[start:start+3]
                if len(mono)!=2+2*len(lines):
                    raise ValueError(f'Unexpected number of text groups on {page}')
                for j,(_,a,b,tag,zh,en) in enumerate(lines):
                    tick,caption,stop=mono[1+2*j:4+2*j]
                    if rows[tick][-1]!=f'{int(a)//60:02d} : {int(a)%60:02d}' or rows[caption][-1]!=tag:
                        raise ValueError(f'Broken time or tag on {page} line {j+1}')
                    words=[r[-1] for r in rows[caption+1:stop] if r[1]==0]
                    expected=zh if args.transcript=='zh' else en
                    if not words or compact(''.join(words))!=compact(expected):
                        raise ValueError(f'Broken transcript on {page} line {j+1}')
                    stats['transcript_cues']=stats.get('transcript_cues',0)+1
        if by_title or stats.get('transcript_cues')!=len(cues):raise ValueError('Unexpected transcript length')
    if args.language:
        cue_count=0
        for n,(_,a,b,tag,zh,en) in enumerate(cues,1):
            snapshots=[rows for frame,rows in groups.items() if still[frame]==f'Cue{n:02d}']
            if len(snapshots)!=1:raise ValueError(f'Need one sample of cue {n}')
            shown=snapshots[0]
            line=zh if args.language=='zh' else en
            spans=[r for r in shown if r[1]==0 and r[4]>.48*h]
            if compact(''.join(r[-1] for r in spans))!=compact(line) or tag not in [r[-1] for r in shown]:
                raise ValueError(f'Caption {n} did not reach screen intact')
            if not 1<=len(spans)<=2:raise ValueError(f'Unexpected line count in cue {n}')
            cue_count+=1
        stats['live_captions']=cue_count
    pixels=sorted(row[2] for records in groups.values() for row in records)
    stats['min_px']=pixels[0]
    stats['median_px']=pixels[len(pixels)//2]
    stats['max_px']=pixels[-1]
    return stats
all_results={p.stem:check(p) for p in args.logs}
if args.json:args.json.write_text(json.dumps(all_results,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
for k,v in all_results.items():
    print(k,dict((tag,n if type(n)!=list or tag=='resolution' else len(n)) for tag,n in v.items()))
    for tag in ('edge','budget','small','overlap','map_conflicts'):
        for case in v[tag][:5]:print(tag,*case)
    if args.strict and any(v[k] for k in ('edge','budget','overlap','small','map_conflicts')):raise SystemExit('Text needs review')
