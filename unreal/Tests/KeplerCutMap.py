"""Check the bilingual HD shot index and per-roll note addresses without running the UI."""
# SPDX-License-Identifier: MIT
import base64
import json
import sys
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Art/Prologue'))
from CutRoom import assembly_cuts, LABELS
from PrismReel import segments,length,flatten,times

def verify(page):
    assert list(LABELS)==[key for _,takes in segments for key in takes]
    source=page.read_text('utf-8')
    data=json.JSONDecoder().raw_decode(source.split('const library=',1)[1])[0]
    if 'demo' in data:
        assert data['sources']==['Relay-0.1.0-HD60.mp4'] and not data['raw']
        play=data['demo']
        assert play['sources']==['Relay-0.1.0-Gameplay60.mp4'] and (page.parent/play['sources'][0]).is_file()
        assert len(play['shots'])==33 and len(play['tracks'])==5 and len(play['subs'])==12
        assert 'function openReel' in source and '/*CUT_DATA*/null' not in source
        cursor=last=0
        for i,(key,group,num,start,n,zh,en,jpg,offset,total) in enumerate(play['shots'],1):
            assert (key,num,start,offset,total)==('ue',i,cursor,cursor,7920)
            assert group in (last,last+1) and 1<=group<=5 and n>0 and zh and en and zh!=en
            assert base64.b64decode(jpg.split(',',1)[1],validate=True).endswith(bytes.fromhex('ffd9'))
            cursor+=n
            last=group
        assert cursor==play['frames']==7920
        time=0.
        for a,b,zh,en in play['subs']:
            assert time<=a<b<=132. and zh and en
            time=b
        assert 'id="highlights"' in source
        links=data['highlights']
        assert [(slug,game,start) for slug,game,start,*_ in links]==[
            ('coupling',False,1116),('radiators',False,1872),('injection',False,2760),
            ('preflight',True,538),('wake',False,9300),('reserve',True,3470),('entry',False,13860)]
        for slug,game,start,end,zh,en in links:
            shots=(play if game else data)['shots']
            assert zh and en and end>start
            assert start in {s[3] for s in shots} and end in {s[3]+s[4] for s in shots}
        assert any(r[5]=='最后五秒' and r[3]==3470+25*60 for r in play['shots'])
        assert [r[3] for r in play['shots'] if r[1]==1][3:5]==[538,1038]
        print('WITNESS_INDEX_OK' ,i,'chapters',cursor,'frames')
    else:assert data['sources']==['Asteria-HD60.mp4'] and not data['raw']
    assert (page.parent/data['sources'][0]).is_file()
    assert data['frames']==sum(times)*60 and data['fps']==60
    cues=[]
    for group,a,b,_,zh,en in flatten():
        sec=sum(times[:group])
        cues.append([sec+a,sec+b,zh,en])
    assert data['subs']==cues and len(cues)==42
    assembly=list(assembly_cuts())
    cuts=data['shots']
    idx=pos=0
    for group,(_,takes) in enumerate(segments,1):
        for take in takes:
            frames=length[take]*60
            parts=[(s,n) for s,n,*_ in assembly] if take=='assembly' else [(0,frames)]
            for first,samples in parts:
                key,reel,num,start,n,zh,en,jpg,offset,roll=cuts[idx]
                idx+=1
                assert [key,reel,num,start,n,offset,roll]==[take,group,idx,pos+first,samples,first,frames]
                assert zh and en and zh!=en
                assert jpg.startswith('data:image/jpeg;base64,')
                picture=base64.b64decode(jpg.split(',',1)[1],validate=True)
                assert picture.startswith(b'\xff\xd8') and picture.endswith(b'\xff\xd9')
            pos+=frames
    assert pos==data['frames'] and idx==len(cuts)
    print('SHOT_INDEX_OK',idx,'chapters',pos,'frames',len(assembly),'construction shots')
if __name__=='__main__':verify(Path(sys.argv[1]))
