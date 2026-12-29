"""Sparse cut check against the Blender negative. No window or GPU required.

For each pickup, compare actual decoded luma on both reel sizes to the
corresponding source, including the frames immediately around contacts. Also
check the presentations when --screening is supplied. In --study mode compare all twelve new negatives to the actual Blender exposures. Compare other shots to the conformed camera rolls.
"""
from pathlib import Path
from fractions import Fraction
import argparse
import numpy as np
import av
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Art/Prologue'))
from PrismReel import segments,length,new,times,camera_source
from FrameCut import RELAY_SHOTS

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
        assert (src.width,src.height)==((1920,804) if options.study else (3840,1608)),image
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
p.add_argument('--study',action='store_true')
p.add_argument('--reel',choices=[label for label,_ in segments])
options=p.parse_args()
root=Path(__file__).resolve().parents[1]
negative=options.production/('Frames/1920_60' if options.study else 'Production/3840_60')
prints=root/'Saved/KeplerReels'
# One-based negative indices. Include the handover, the bright bus pulse
# and emergency circuit, the last above-ground frame and the first frozen
# pose. These pairs guard continuity even when adjacent luminance is close.
inspect={'assembly':[1,91,216,217,336,396,397,531,576,577,756,757,922,936,937,1116,1117,1203,1247,1296,1297,1420,1476,1477,1656,1657,1805,1872,1873,1994,2016,2017,2160],'join':[1,121,240],
         'burn':[1,82,181,283,401,540],'limb':[1,680,900],'nova':[1,266,301,391,407],
         'crossing':[1,369,485,518,640,779,780],'vault':[1,2,92,382,839],
         'wake':[500,561,859],'pulse':[62,239,451,452],'hush':[1,194,515,573,660],
         'bootstrap':[17,156,253,325],'genesis':[18,76,239,331,414],'post':[51,170,203,263],'shield':[203,212,313,315],'stasis':[121,330,487],
         'interrupt':[24,193,308,309,310,478],'answer':[1,138,268,415],'sentience':[26,126,130,145,212,329,404,448],'disconnect':[53,154,253],
         'flash':[23,59,79,161],'failure':[12,152,166,422,579,600],
         'graze':[116,359,391,601],'corehit':[78,203,206,207,208,225,226,309,571],'coast':[112,472,541,665,792,839],
         'bowshock':[1,3,14,35,60,127,297,372,501,581,660,720],
         'strikeice':[1,118,140,141,145,162,190,208,305,368,422,423,510,600]}
all_cuts=[]
for i,(name,shots) in enumerate(segments):
    if options.reel and name!=options.reel:continue
    offset=0
    table=[]
    for s in shots:
        if s in new:
            retained=options.study and camera_source(s)[0] not in RELAY_SHOTS
            roll=av.open(str(options.production/'Work/Picture'/(s+'-HD.mp4'))) if retained else None
            try:
                cues=sorted(set([1,length[s]*60]+inspect.get(s,[1+length[s]*30])))
                for j in cues:
                    assert 1<=j<=length[s]*60
                    q=read_at(roll,roll.streams.video[0],j-1) if retained else reference(negative/camera_source(s)[0]/('%04d.jpg'%(j+camera_source(s)[1])))
                    table.append((offset+j-1,s,q))
                    all_cuts.append((60*sum(times[:i])+offset+j-1,s,q))
            finally:
                if roll:roll.close()
        offset+=60*length[s]
    for kind in (('HD',) if options.study else ('HD','4K')):
        test(prints/(name+'_'+kind+'.mp4'),times[i],table)
if options.screening:
    assert not options.reel, 'Use the complete six-reel timeline'
    if options.study:
        test(options.production/'Review/Asteria-HD60.mp4',sum(times),all_cuts)
    else:
        for kind in ('HD','4K'):
            test(options.production/'Deliverables'/('Relay-0.1.0-'+kind+'60.mp4'),sum(times),all_cuts)
print('EXPOSURES_OK',len(all_cuts))
