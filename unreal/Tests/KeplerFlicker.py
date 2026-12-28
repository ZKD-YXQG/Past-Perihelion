"""Temporal checks on an uninterrupted take, in video-range luma code values.
A cut, a lamp switch and an actual one-frame dropout should be reviewed separately.
Use --skip and --frames to exclude the cut and measure just the traveling shot.
No resizing/denoising or frame modification is applied to the movie.
"""
import argparse
import json
from pathlib import Path
import av
import numpy as np

def read_neighbors(path,mid):
    """Return three consecutive frames around a zero-based index."""
    images=[]
    with av.open(str(path)) as movie:
        stream=movie.streams.video[0]
        stream.thread_count=2
        fps=float(stream.average_rate)
        movie.seek(int(max(0.,mid-1.1)/fps/stream.time_base),stream=stream,backward=True)
        for f in movie.decode(video=0):
            tick=round(f.pts*stream.time_base*fps)
            if tick<mid-1:continue
            if tick>mid+1:break
            assert tick==mid-1+len(images)
            p=f.planes[0]
            y=np.frombuffer(p,dtype='uint8').reshape(p.height,p.line_size)
            images.append(y[:,:p.width].copy())
    assert len(images)==3
    return images

def follow_column(images,col):
    """Fit horizontal travel of a vertical feature, independently of the
    middle exposure. No frame numbers or scene boundaries are assumed.
    A predicted tile has to agree with actual pixels, not just mean luma.
    """
    h,w=images[0].shape
    assert w%24==0 and h%12==0
    width=w//24
    left=col*width
    right=left+width
    limit=width//3
    lo=max(limit,left)
    hi=min(w-limit,right)
    a,c=[f.mean(axis=0,dtype=np.float32) for f in (images[0],images[2])]
    scores={v:np.abs(a[lo-v:hi-v]-c[lo+v:hi+v]).mean() for v in range(-limit,limit+1)}
    speed=min(scores,key=scores.get)
    # Reject a stationary or ambiguous strip, including any flash on
    # stationary scenery. A weak shift is never grounds for a waiver.
    if not 0<abs(speed)<limit or scores[speed]>=3 or scores[speed]*5>=scores[0]:
        return None
    full=max(abs(speed),left)
    end=min(w-abs(speed),right)
    m=images[0][:,full-speed:end-speed].astype('float32')
    n=images[2][:,full+speed:end+speed].astype('float32')
    endpoints=np.abs(m-n).reshape(12,-1).mean(1)
    expected=np.zeros((h,width),np.float32)
    weight=np.zeros((1,width),np.float32)
    for frame,v in ((images[0],-speed),(images[2],speed)):
        first=max(0,-left-v)
        last=min(width,w-left-v)
        expected[:,first:last]+=frame[:,left+first+v:left+last+v]
        weight[:,first:last]+=1
    # At the image boundary compare to the neighbour that is still in view.
    # The middle frame, including the edge pixels, always contributes in full.
    assert np.all(weight>0)
    err=np.abs(expected/weight-images[1][:,left:right]).reshape(12,-1).mean(1)
    return speed,endpoints,err

def classify(path,skip,detected):
    unknown=detected.copy()
    tracked=[]
    for t,cells in enumerate(detected):
        cols=np.flatnonzero(cells.sum(axis=0)>=3)
        if not len(cols):continue
        images=read_neighbors(path,skip+t+1)
        for col in cols:
            fit=follow_column(images,int(col))
            if fit is None:continue
            speed,endpoints,residual=fit
            good=cells[:,col]&(endpoints<3.)&(residual<3.)
            if not np.any(good):continue
            unknown[t,good,col]=False
            tracked.append(dict(frame=skip+t+2,column=int(col),shift_px=int(speed),
                                cells=int(good.sum()),max_abs_error=float(residual[good].max())))
    return float(unknown.mean(axis=(1,2)).max()),tracked

def report(path,skip,count,track_pan=False):
    history=[]
    with av.open(str(path)) as movie:
        stream=movie.streams.video[0]
        stream.thread_count=3
        fps=float(stream.average_rate)
        if skip:movie.seek(int((skip-.1)/fps/stream.time_base),stream=stream,backward=True)
        for frame in movie.decode(video=0):
            i=round(frame.pts*frame.time_base*fps)
            if i<skip:continue
            if count and i>=skip+count:break
            assert i==skip+len(history),(i,len(history),skip)
            plane=frame.planes[0]
            assert frame.format.name in ('yuv420p','yuvj420p')
            y=np.frombuffer(plane,dtype='uint8').reshape(plane.height,plane.line_size)[:,:plane.width]
            # 24 by 12 tile integration, no aliasing from point decimation.
            h,w=y.shape[0]//12,y.shape[1]//24
            history.append(y[:12*h,:24*w].reshape(12,h,24,w).mean(axis=(1,3),dtype='float32'))
    assert len(history)>=3
    if count:assert len(history)==count
    y=np.stack(history)
    avg=y.mean(axis=(1,2))
    diff=np.diff(y,axis=0)
    hits=np.maximum(np.minimum(abs(diff[1:]),abs(diff[:-1]))*(diff[1:]*diff[:-1]<0),0)
    broad=np.mean(hits,axis=(1,2))
    fraction=(hits>6.).mean(axis=(1,2))
    score=sorted(range(len(broad)),key=lambda i:-broad[i])[:8]
    report={'name':path.name,'frames':len(y),'mean':float(avg.mean()),'fps':fps,
            'p99_step_luma':float(np.percentile(abs(np.diff(avg)),99)),
            'p99_reversal':float(np.percentile(broad,99)),'worst_step_luma':float(abs(np.diff(avg)).max()),
            'largest_reversal':float(broad.max()),'max_flash_area':float(fraction.max()),
            'largest_events':[{'frame':int(skip+i+2),'s':round((skip+i+1)/fps,3),
                'bounce':round(float(broad[i]),4),'area':round(float(fraction[i]),4),
                'luma':[round(float(v),3) for v in avg[i:i+3]]} for i in score]}
    if track_pan:
        area,tracked=classify(path,skip,hits>6.)
        report['max_unexplained_area']=area
        report['tracked']=tracked
    return report

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('movie',type=Path)
    parser.add_argument('--skip',type=int,default=0)
    parser.add_argument('--frames',type=int,default=0)
    parser.add_argument('--out',type=Path)
    parser.add_argument('--steady',action='store_true',help='Apply only on shots without deliberate power loss')
    parser.add_argument('--track-pan',action='store_true',help='Verify moving verticals using held-out middle frames. Preserve raw flash metrics.')
    args=parser.parse_args()
    result=report(args.movie,args.skip,args.frames,args.track_pan)
    data=json.dumps(result,indent=2)
    print(data)
    if args.out:args.out.write_text(data+'\n',encoding='utf8')
    if args.steady:
        area=result.get('max_unexplained_area',result['max_flash_area'])
        assert result['largest_reversal']<1.4 and area<.05, result['largest_events'][0]
