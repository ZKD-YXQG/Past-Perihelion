"""Compare adjacent *native* negative frames across render-process boundaries.
This tests continuity within a take. Pass one-based indices of the last
frame before each restart. Deliberate editorial cuts are outside this test.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import argparse
import av
import numpy as np

def sample(file):
    with av.open(str(file)) as source:
        frame=next(source.decode(video=0))
        assert frame.format.name.startswith('yuvj') or frame.format.name.startswith('yuv4')
        y=frame.planes[0]
        assert y.width==1920 and y.height==804
        return np.frombuffer(y,dtype=np.uint8).reshape(y.height,y.line_size)[:,:y.width].astype(np.int16)

def inspect(folder,k):
    # The local comparison uses three neighbouring intervals on either side.
    a=sample(folder/f'{k-3:04d}.jpg')
    delta=[]
    for n in range(k-2,k+5):
        b=sample(folder/f'{n:04d}.jpg')
        diff=np.abs(a-b)
        local=diff.reshape(12,67,24,80).mean(axis=(1,3))
        delta.append((diff.mean(),np.percentile(local,98),b.mean()-a.mean()))
        a=b
    middle=delta.pop(3)
    base=np.median(delta,axis=0)
    print(folder.name,k,'MAE %.2f / neighbourhood %.2f / bright shift %+.2f'%(middle[0],base[0],middle[2]))
    # One stop may occur during a real flash. Report such an outlier rather
    # than silently masking it by interpolating between rendered images.
    assert middle[0]>.005 and middle[0]<1.75*base[0]+.8,(folder.name,k,middle,base)
    assert middle[1]<1.92*base[1]+2.5 and abs(middle[2]-base[2])<3.0,(folder.name,k,middle,base)
    return middle[0]

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('root',type=Path)
    p.add_argument('joins',nargs='+',help='One or more take:frame,frame parameters')
    a=p.parse_args()
    count=0
    for case in a.joins:
        key,stops=case.split(':')
        for n in map(int,stops.split(',')):
            inspect(a.root/'Frames'/'1920_60'/key,n)
            count+=1
    print('SEAMS_OK',count)
