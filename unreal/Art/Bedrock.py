"""Pure construction of the ice basin, with the same array read by UE and Cycles.
Coordinates are east/north in metres. Contour heights are stored in 2.5 cm units."""
import numpy as np, cv2, sys
from scipy.ndimage import gaussian_filter
from pathlib import Path
base=Path(__file__).resolve().parents[1]
path=base/'Content/Geometry/Vigil.topo'
r=np.random.default_rng(30317)
N=2049
def lattice(n,m=None):
    row=r.standard_normal((m or n,n),dtype='f')
    return cv2.resize(row,(N,N),interpolation=cv2.INTER_CUBIC)
def fade(a,b,x):
    t=np.clip((x-a)/(b-a),0,1);return t*t*(3-2*t)
def pulse(x):return np.exp(-x*x)
def ridge(x,y,scale):
    k=int(5120/scale)+3
    n=r.standard_normal((k,k),dtype='f')
    a=cv2.remap(n,(x+2560.)/scale,(y+2560.)/scale,cv2.INTER_CUBIC,borderMode=cv2.BORDER_REFLECT_101)
    return 1./(1.+np.abs(a)*.96)
def solve():
    y,x=np.mgrid[-1024:1025,-1024:1025].astype('f')*2.5
    d=np.hypot(x,y)
    uu=x+.22*y+lattice(13)*83+lattice(42)*27+lattice(121)*6.+lattice(271)*2.
    vv=y-.17*x+lattice(8)*79+lattice(51)*30+lattice(153)*7.+lattice(259)*2.
    m=0.;strength=1.
    for scale,level in [(541,.484),(283,.255),(162,.147),(84,.123),(40,.061),(19,.028),(9,.014),(4,.006)]:
        height=ridge(uu,vv,scale)
        m+=level*height*strength
        strength=np.clip(height*1.54,.55,1.)
    relief=np.maximum(0.,m-.288)
    # Split horizon, hanging valley to the west where the vessel approached.
    table=206.*fade(320.,910.,d)+315.*fade(860.,2010.,d)
    pathline=y-33.*np.cos(.013*x)-42.-.17*x
    bank=fade(34.,728.,np.abs(pathline)+.36*np.maximum(0,x))
    height=(table*(.037+relief**1.47*1.67)+44.*relief*fade(215,418,d))*(.11+.88*bank)
    height+=100.*fade(470.,1420.,d)*(.15+.85*bank)
    height+=3.1*lattice(48)+1.16*lattice(147)+.91*lattice(289)
    for cx,cy,span,top in [(945,-1030,479,241),(1425,-960,336,221),(413,-651,409,117),(-437,-857,476,159),
                          (-933,861,511,303),(-524,488,172,116),(1082,632,489,226),(778,415,188,54)]:
        height+=top*np.clip(1.-np.sqrt(((x-cx)*.86)**2+((y-cy)*1.21)**2)/span,0,1)**1.54*(.376+1.35*relief)
    height=height*fade(180,381,d)
    print('Initial height range',height.min(),height.max(),flush=True)
    # Upwind transport and accumulated runoff. Rock stays on the divide. Fines
    # are distributed to the lower cell along the local flow, carving fans.
    water=np.ones_like(x);ash=water*.72
    for step in range(44):
        lower=np.minimum.reduce([height,np.roll(height,1,0),np.roll(height,-1,0),np.roll(height,1,1),np.roll(height,-1,1)])
        steep=np.maximum(.0,height-lower)
        entrain=.031*steep*np.minimum(np.sqrt(water),3.)+.091*np.maximum(steep-3.32,0)
        change=height-entrain
        total=np.maximum(.001,steep*.05)
        for axis,direction in [(0,1),(1,1),(0,-1),(1,-1)]:total+=np.maximum(.0,height-np.roll(height,direction,axis)-.31*steep)
        new=ash.copy()
        for axis,direction in [(0,1),(1,1),(0,-1),(1,-1)]:
            f=np.maximum(.0,height-np.roll(height,direction,axis)-.31*steep)/total
            new+=np.roll(.949*water*f,-direction,axis)
            change+=np.roll(.713*entrain*f,-direction,axis)
        height=change
        water=np.minimum(new,255)
    # Relax over-steep eroded summits to fracture angles. The uneroded pass
    # otherwise leaves single-texel needles on distant divides.
    d2=fade(371,1288,d)
    floors=gaussian_filter(height,4.2)
    height=(height*.73+floors*.27)*(1.-.17*d2)
    threshold=2.5*(1.56+.18*lattice(48))
    threshold=np.clip(threshold,2.3,5.31)
    for iteration in range(43):
        neighbours=cv2.erode(height,np.array([[0,1,0],[1,1,1],[0,1,0]],np.uint8))
        height=np.minimum(height,neighbours+threshold)
    hx,hy=np.gradient(height,2.5)
    slope=np.hypot(hx,hy)
    height+=np.clip(slope*.63,0,2.)*(lattice(359)*1.4+.54*lattice(865))
    height=height*.862+gaussian_filter(height,1.12)*.138
    height=np.ascontiguousarray(np.rint((height+160)*40),dtype='<u2')
    assert height.min()>500 and height.max()<65530
    height.tofile(path)
    print('Wrote',path.name,path.stat().st_size,height.min()*.025-160,height.max()*.025-160)
if __name__=='__main__':solve()
