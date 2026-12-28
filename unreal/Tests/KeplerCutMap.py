"""Check the bilingual HD shot index and per-roll note addresses without running the UI."""
# SPDX-License-Identifier: MIT
import base64
import json
import sys
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Art/Prologue'))
from CutRoom import assembly_cuts
from PrismReel import segments,length,flatten,times

def verify(page):
    source=page.read_text('utf-8')
    data=json.JSONDecoder().raw_decode(source.split('const data=',1)[1])[0]
    assert data['sources']==['Asteria-HD60.mp4'] and not data['raw']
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
