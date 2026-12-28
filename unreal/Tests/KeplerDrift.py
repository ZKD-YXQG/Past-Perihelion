"""Find short flashes in moving footage. Output is for review, not an edit.
Evaluate decoded Y at 960x402. Estimate motion ONLY between the outer frames
of each triplet, then inspect the middle frame for discrepancies in patches
whose endpoints agree. Edges and newly uncovered surfaces are excluded.
"""
# SPDX-License-Identifier: MIT
from argparse import ArgumentParser
from pathlib import Path
import cv2
import numpy as np
import av
import json

class Drift:
    def __init__(self,shape):
        self.xy=np.indices(shape,dtype=np.float32)[::-1].transpose(1,2,0).copy()
        self.estimator=cv2.DISOpticalFlow_create(cv2.DISOPTICAL_FLOW_PRESET_ULTRAFAST)
        self.estimator.setUseMeanNormalization(True)
    def __call__(self,prev,frame,nxt):
        # Follow a surface from the previous frame to the next. Reject
        # divergent flow, occlusion, high gradients and image boundaries.
        delta=self.estimator.calc(prev,nxt,None)
        def sample(im,k):
            return cv2.remap(im,self.xy+k*delta,None,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
        A=prev.astype('float32')
        B=sample(frame,.5).astype('float32')
        C=sample(nxt,1.).astype('float32')
        kernel=np.ones((3,3),np.uint8)
        def quiet(im):
            return cv2.dilate(im,kernel)-cv2.erode(im,kernel)<22.
        stable=(np.abs(C-A)<4.)&quiet(A)&quiet(C)
        stable[:8]=stable[-8:]=False
        stable[:,:8]=stable[:,-8:]=False
        error=np.abs(B-(A+C)*.5)
        # Require a patch of support, not a lone point near an edge.
        flash=(stable&(error>=9.)).astype('float32')
        patch=cv2.boxFilter(flash,-1,(9,9),normalize=True)
        return [float(stable.mean()),float(np.sum(error*stable)/max(1,np.sum(stable))),
                float(flash.mean()),float(patch.max()),float((patch>.3).mean())]

def test():
    from KeplerFlicker import follow_column
    # The endpoints alone must explain the middle frame. Test both
    # directions, both boundaries and an interior jamb. A real flash
    # superimposed on the moving surface must remain a positive detection.
    h,w=132,1920
    x=np.arange(w,dtype=np.int32)
    def rib(t):
        levels=48+(((x-t+13)//13)**2%23)*6
        return np.repeat(levels[None,:],h,axis=0).astype(np.uint8)
    for col in (0,10,23):
        for v in (-13,16):
            images=[rib(-v),rib(0),rib(v)]
            step,outer,middle=follow_column(images,col)
            assert step==v and outer.max()==0 and middle.max()==0
            images[1][:,80*col:80*col+80]+=26
            step,outer,middle=follow_column(images,col)
            assert step==v and outer.max()==0 and middle.min()>=25
            assert follow_column([rib(0),images[1],rib(0)],col) is None
    h,w=192,384
    wall=np.full((h,w),88,np.uint8)
    test_patch=wall.copy()
    test_patch[64:128,120:210]+=35
    m=Drift((h,w))
    assert m(wall,wall,wall)[3]==0.
    assert m(wall,test_patch,wall)[3]>.98
    assert m(wall,wall+5,wall+10)[3]==0.
    x=np.arange(w,dtype=np.float32)
    t=(99+5*np.sin(x*.7)+4*np.cos(x*.32)).astype('uint8')
    strip=np.repeat(t[None,:],h,axis=0)
    assert m(strip,np.roll(strip,1,axis=1),np.roll(strip,2,axis=1))[3]<.1

def measure(file,skip,count):
    with av.open(str(file)) as container:
        stream=container.streams.video[0]
        stream.thread_count=2
        fps=float(stream.average_rate)
        assert abs(fps-60)<1.e-3 and stream.width*402==stream.height*960
        if skip:
            container.seek(int((skip-.1)/fps/stream.time_base),stream=stream,backward=True)
        results=[]
        model=Drift((402,960))
        seq=0
        prev=middle=None
        for frame in container.decode(video=0):
            k=round(frame.pts*frame.time_base*fps)
            if k<skip:continue
            if k>=skip+count:break
            assert k==skip+seq,(k,seq,skip)
            assert frame.format.name=='yuv420p'
            plane=frame.planes[0]
            full=np.frombuffer(plane,dtype=np.uint8).reshape(plane.height,plane.line_size)[:,:plane.width]
            nxt=cv2.resize(full,(960,402),interpolation=cv2.INTER_AREA)
            if seq>=2:
                results.append(model(prev,middle,nxt))
            prev,middle=middle,nxt
            seq+=1
    assert seq==count and len(results)>3
    data=np.array(results)
    fields=['trusted','mean_error','flash','peak_patch','patch_area']
    metrics={k:dict(zip(['median','p99','max'],np.percentile(v,[50,99,100]).tolist())) for k,v in zip(fields,data.T)}
    worst=sorted(range(len(data)),key=lambda i:(-data[i,4],-data[i,2]))[:5]
    return dict(movie=file.name,start=skip,frames=seq,metrics=metrics,review_zero_based=[int(skip+1+i) for i in worst])

if __name__=='__main__':
    cv2.setNumThreads(2)
    cv2.ocl.setUseOpenCL(False)
    p=ArgumentParser()
    p.add_argument('movie',type=Path,nargs='?')
    p.add_argument('--skip',type=int,default=540)
    p.add_argument('--count',type=int,default=780)
    p.add_argument('--json',type=Path)
    args=p.parse_args()
    test()
    if args.movie:
        stats=measure(args.movie,args.skip,args.count)
        print(json.dumps(stats,ensure_ascii=False),flush=True)
        if args.json:args.json.write_text(json.dumps(stats,indent=2)+'\n',encoding='utf-8')
    print('DRIFT_TEST_OK')
