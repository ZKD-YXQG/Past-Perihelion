"""Sparse cut check against the Blender negative. No window or GPU required.

For each pickup, compare actual decoded luma on both reel sizes to the
corresponding source, including the frames immediately around contacts. Also
check the two 3:47 presentations when --screening is supplied.
"""
from pathlib import Path
from fractions import Fraction
import argparse
import numpy as np
import av
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Art/Prologue'))
from PrismReel import segments,length,new,times

def footprint(plane):
    # Corresponding 10x8 and 5x4 blocks cover exactly the same field of view.
    # Average at native precision, avoiding an extra colour conversion.
    height,width=plane.shape
    assert (width,height) in {(3840,1608),(1920,804)}
    return plane.reshape(201,height//201,384,width//384).mean(axis=(1,3),dtype=np.float32)
def jpeg_luma(frame):
    # The JPEG source has full-range BT.601 YCbCr. Convert it to RGB, then
    # use the same Rec.709 coefficients as the master encoder.
    rgb=frame.reformat(format='rgb24',src_colorspace='ITU601').to_ndarray()
    return footprint(rgb@np.array([.2126,.7152,.0722],dtype='f'))
def print_luma(frame):
    # Check matrix/range tags and measure the decoded Y plane itself.
    # A second, default YUV-to-RGB conversion skews red emergency lighting.
    assert frame.format.name=='yuv420p' and frame.colorspace==1 and frame.color_range==1,(
        frame.format.name,frame.colorspace,frame.color_range)
    y=frame.planes[0]
    data=np.frombuffer(y,dtype=np.uint8).reshape(-1,y.line_size)
    return (footprint(data[:frame.height,:frame.width])-16.)*(255./219.)
def reference(image):
    with av.open(str(image)) as f:
        src=next(f.decode(video=0))
        assert (src.width,src.height)==(3840,1608),image
        return jpeg_luma(src)
def read_at(source,v,offset):
    stamp=Fraction(offset,60)/v.time_base
    assert stamp.denominator==1
    source.seek(int(stamp),stream=v,backward=True,any_frame=False)
    for frame in source.decode(video=0):
        if frame.pts==stamp:
            return print_luma(frame)
        if frame.pts>stamp:break
    raise ValueError((source.name,'Missing frame',offset))
def test(path,seconds,table):
    worst=(0.,None)
    with av.open(str(path)) as source:
        video=source.streams.video[0]
        video.codec_context.thread_count=3
        assert video.frames==seconds*60 and video.average_rate==60,path
        for frame_no,shot,image in table:
            exp=read_at(source,video,frame_no)
            error=np.abs(image-exp)
            # Mean luminance error over an 8-bit frame. Compare contrast as
            # well to distinguish drift from small colour conversion changes.
            lum=float(np.mean(error))
            rms=float(np.mean((image-exp)**2)**.5)
            if lum>worst[0]:worst=(lum,(frame_no,shot))
            if not (lum<5.75 and rms<13.5):
                raise ValueError((path.name,frame_no,shot,round(lum,2),round(rms,2)))
    print('MATCHED',path.name,len(table),'worst mean error',round(worst[0],2),'at',worst[1],flush=True)
p=argparse.ArgumentParser()
p.add_argument('production',type=Path)
p.add_argument('--screening',action='store_true')
p.add_argument('--reel',choices=[label for label,_ in segments])
options=p.parse_args()
root=Path(__file__).resolve().parents[1]
negative=options.production/'Production/3840_60'
prints=root/'Saved/PrismReels'
inspect={'post':[51,170,263],'shield':[203,212,315],'stasis':[121,330,487],
         'interrupt':[24,193,618,895],'sentience':[26,448],'disconnect':[53,154,253],
         'graze':[116,359,391,601],'corehit':[203,208,226,309],'coast':[112,541],
         'bowshock':[127,297,501],'strikeice':[145,190,305]}
all_cuts=[]
for i,(name,shots) in enumerate(segments):
    if options.reel and name!=options.reel:continue
    offset=0
    table=[]
    for s in shots:
        if s in new:
            for j in inspect.get(s,[1+length[s]*30]):
                assert 1<=j<=length[s]*60
                q=reference(negative/s/('%04d.jpg'%j))
                table.append((offset+j-1,s,q))
                all_cuts.append((60*sum(times[:i])+offset+j-1,s,q))
        offset+=60*length[s]
    for kind in ('HD','4K'):
        test(prints/(name+'_'+kind+'.mp4'),times[i],table)
if options.screening:
    for kind in ('HD','4K'):
        test(options.production/'Deliverables'/('Prism-0.0.7-'+kind+'60.mp4'),sum(times),all_cuts)
print('EXPOSURES_OK',len(all_cuts))
