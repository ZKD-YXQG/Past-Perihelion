"""Keep both timed text streams selectable but initially disabled in the MP4."""
# SPDX-License-Identifier: MIT
import av
import os

def boxes(src, start, end):
    while start < end:
        assert start+8<=end
        src.seek(start)
        length=int.from_bytes(src.read(4),'big')
        kind=src.read(4)
        if length==1:length=int.from_bytes(src.read(8),'big')
        if length==0:length=end-start
        stop=start+length
        assert src.tell()<=stop<=end
        yield kind,src.tell(),stop
        start=stop

def initial_off(path):
    # Some MOV writers enable the first subtitle in tkhd even if both input
    # dispositions are zero. Work on the pending file only. Keep the alternate
    # group, timebase, chapters, media payload and track offsets intact.
    with av.open(str(path)) as movie:
        ids={s.id for s in movie.streams.subtitles}
    assert len(ids)==2
    pending={}
    with open(path,'r+b') as src:
        for name,a,b in boxes(src,0,os.fstat(src.fileno()).st_size):
            if name!=b'moov':continue
            for kind,l,r in boxes(src,a,b):
                if kind!=b'trak':continue
                for child,lo,hi in boxes(src,l,r):
                    if child!=b'tkhd':continue
                    src.seek(lo)
                    version=src.read(1)[0]
                    assert version in (0,1)
                    flags=int.from_bytes(src.read(3),'big')
                    src.seek(lo+(20 if version else 12))
                    track=int.from_bytes(src.read(4),'big')
                    assert src.tell()<=hi
                    if track in ids:pending[track]=(lo+1,flags&~1)
        assert set(pending)==ids
        for pos,bits in pending.values():
            src.seek(pos)
            src.write(bits.to_bytes(3,'big'))
    with av.open(str(path)) as movie:
        assert not any(t.disposition.value&65 for t in movie.streams.subtitles)
    print('CC_DEFAULT_OFF',len(ids),flush=True)
