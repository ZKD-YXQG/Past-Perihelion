"""Bake physical data, not a painted globe: sphere samples for terrain height,
moisture, relief and advected cloud density. RGBA data is stored as an unlit,
linear GPU lookup. The same longitude is used by navigation and the ports."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import numpy as np
import re,struct
from scipy.ndimage import map_coordinates

UE=Path(__file__).resolve().parents[2]
source=(UE/'Source/PastPerihelion/Meridian.h').read_text('utf8')
ports=np.asarray([tuple(map(float,x)) for x in re.findall(r'\{\s*(-?\d+\.\d+)f,\s*(-?\d+\.\d+)f,\s*\d+,',source)],np.float32)
assert len(ports)==6
def direction(lat,lon):
    return np.cos(lat)*np.cos(lon),np.cos(lat)*np.sin(lon),np.sin(lat)+0*lon
grid=np.random.default_rng(11208).standard_normal((119,119,119),dtype=np.float32)
def noise(p,s,pivot=0):
    return map_coordinates(grid,[p[2]*s+7.61+pivot,p[1]*s+84.62-pivot,p[0]*s+17.27],
        order=1,mode='grid-wrap',prefilter=False)
def band(x):return np.clip(x,0,1)
def block(lat,lon):
    p=direction(lat,lon)
    a,b,c=noise(p,4.34),noise(p,4.79,17),noise(p,6.91,58)
    q=(p[0]+a*.056,p[1]+b*.062,p[2]+c*.051)
    terrain=np.zeros_like(q[0]);texture=np.zeros_like(terrain);wet=np.zeros_like(terrain)
    for j in range(11):
        k=2.94*1.96**j
        v=noise(q,k,j)
        terrain+=v*.675**j
        if j>=3:texture+=np.abs(v)*.73**(j-3)
        if j in (1,3,4,6):wet+=noise(q,k,51)*.214
    s=terrain-.128+(texture-1.31)*.24
    for latitude,longitude in ports:
        x,y,z=direction(*np.radians([latitude,longitude]))
        # Sheltered promontories with an eastward outlet. Centre each
        # outpost on the coast instead of putting its pin out at sea.
        distance=(p[0]-x)**2+(p[1]-y)**2+(p[2]-z)**2
        near=np.exp(-distance*39)
        shore=p[0]*y-p[1]*x
        here=.021+shore*5.4+np.sqrt(distance)*(c+terrain*.83)*1.27
        s=s*(1-near)+near*here
    s+=.21*band((np.abs(lat)-.524)*2.6)
    humidity=.421+wet+.094*texture+.077*b
    ridge=np.minimum(1,np.abs(texture*1.454-1.922))*.266+.051*c+.355+.64*np.maximum(terrain*.37,0.)
    twist=.21*np.sin(7*lat+c*.48)+.118*a
    atm=direction(lat+b*.076,lon+twist)
    clouds=.05+noise(atm,6.984,8)*.3
    for j in range(8):clouds+=noise(atm,17.*2**j,1)*.181*.804**j
    clouds+=.123*np.sin(13*lat+2*c)+.145*np.abs(lat)
    # TGA's physical layout is BGRA.
    return np.rint(255*band(np.stack((ridge,humidity,.5+s*.219,clouds+.216),axis=2))).astype(np.uint8)
def main():
    path=UE/'Saved'/'MeridianIn'/'T_M11_Geodesy.tga'
    path.parent.mkdir(exist_ok=True,parents=True)
    w,h=4096,2048
    lon=((np.arange(w,dtype=np.float32)+.5)/w-.5)[None,:]*np.pi*2
    total=0
    with path.open('wb') as f:
        f.write(struct.pack('<BBB5s4sHHBB',0,0,2,bytes(5),bytes(4),w,h,32,40))
        for row in range(0,h,128):
            lat=(.5-(np.arange(row,row+128,dtype=np.float32)+.5)/h)[:,None]*np.pi
            data=block(lat,lon)
            total+=int((data[:,:,2]>128).sum())
            f.write(data.tobytes())
    assert .22<total/w/h<.71
    print('SURVEY GRID',w,h,'coverage',total/w/h)
    raw=np.fromfile(path,dtype=np.uint8,offset=18).reshape(h,w,4)
    for a,b in ports:
        z=raw[int((.5-a/180)*h),int((.5+b/360)*w),2]
        print(a,b,z);assert 119<=z<=137
if __name__=='__main__':main()
