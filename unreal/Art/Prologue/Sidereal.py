"""Bake the original spherical star census / interstellar dust field (scene linear RGB).
This is a deterministic signal generator. It reads no images or footage."""
import os
os.environ['OPENCV_IO_ENABLE_OPENEXR']='1'
from pathlib import Path
import numpy as np, cv2
from scipy.ndimage import map_coordinates, gaussian_filter
rng=np.random.default_rng(230105)
out=Path(__file__).resolve().parents[2]/'Saved/Reel'
out.mkdir(parents=True,exist_ok=True)
W,H=8192,4096
def field(w,h):
    return rng.standard_normal((h,w),dtype=np.float32)
clouds=[field(15*2**i,8*2**i) for i in range(9)]
other=[field(11*2**i,6*2**i) for i in range(8)]
def sample(n,x,y,k=1):
    return map_coordinates(n,(y*n.shape[0],x*n.shape[1]),order=k,mode='grid-wrap',prefilter=(k>1))
def fractal(grid,u,v):
    z=0
    for j,n in enumerate(grid):
        z=z+sample(n,u,v,3 if j<4 else 1)*(.702**j)
    return z
def save(name,y):
    assert cv2.imwrite(str(out/(name+'.exr')),np.ascontiguousarray(y[:,:,::-1]),[cv2.IMWRITE_EXR_TYPE,cv2.IMWRITE_EXR_TYPE_HALF])
galaxy=np.zeros((H,W,3),dtype='f')
for row in range(0,H,128):
    y,x=np.mgrid[row:row+128,0:W].astype('f')
    u=(x+.5)/W;v=(y+.5)/H
    phi=u*(2*np.pi)
    dy=(v-.5)+.048*np.cos(phi+.71)+.016*np.sin(2*phi-.71)
    y=.51+dy
    warp=sample(other[0],u,y)*.021+sample(other[3],u,y)*.003
    wu=u+warp*.77
    wv=y+sample(clouds[1],wu,y)*.012+sample(clouds[3],u,y)*.0032
    emission=fractal(clouds,wu,wv)
    dust=fractal(other,u-.006*emission,y-.006*warp+.006*emission)
    arms=np.exp(-(.7*dy/.048)**2)*(1.23+.84*np.cos(phi*3.-2)+.6*np.sin(phi*7+.33))
    kernel=(.32+np.maximum(.16,arms))*np.exp(-np.abs(dy/.068)**1.36)
    lane=np.exp(-((dy+.013*np.sin(phi*11)+.008*emission)/.031)**2)
    white=np.exp(np.clip(.74*emission,-3,3.5))*(kernel+.034)
    obsc=np.exp(-np.clip(1.25*(dust+1.52*lane-.53),.0,4.3))
    hot=np.exp(-np.abs(dy/.039)**2)*np.maximum(0,1.+np.sin(phi*9+.34))*np.clip(.3*dust+.55,0,1)
    core=np.minimum(.086,white*.0038*obsc*.94)
    v=galaxy[row:row+128]
    grain=np.clip(1+.23*rng.standard_normal(x.shape,dtype='f'),.12,2.)
    for k,(a,b,c) in enumerate(zip((.42,.65,.98),(.96,.41,.10),(.000175,.00031,.00062))):
        v[:,:,k]=grain*(core*(a+hot*b)+c*(.87+.21*emission))
print('Dust field baked',flush=True)
# Solid angle corrected sampling and a second population concentrated in the disk.
for count,scale,sigma,plane in [(1270000,.005,.46,False),(873000,.007,.35,True),
        (96500,.038,.55,False),(6800,.31,.84,False),(212,3.8,.94,False)]:
    x=rng.integers(W,size=count)
    a=(x+.5)*(np.pi*2./W)
    if plane:
        y=(H*(.5-.048*np.cos(a+.71)-.016*np.sin(2*a-.71)+rng.normal(0,.041,count))).astype(int)%H
    else:y=((.5+np.arcsin(rng.uniform(-1,1,count))/np.pi)*H).astype(int)%H
    energy=scale*(.21+rng.power(.37,count)*2.13)
    tint=rng.uniform(-1,1,count)
    for i,color in enumerate([.81+.355*tint,.87+.094*tint,1.-.41*tint]):
        arr=np.zeros((H,W),dtype='f');np.add.at(arr,(y,x),energy*color)
        galaxy[:,:,i]+=cv2.GaussianBlur(arr,(0,0),sigma)
        if count<=6800:galaxy[:,:,i]+=cv2.GaussianBlur(arr,(0,0),sigma*4)*.53
        if count<=212:galaxy[:,:,i]+=cv2.GaussianBlur(arr,(0,0),8,sigmaY=.66)*.096
save('Belt',galaxy)
print('Wrote Belt.exr',flush=True)
