"""Check both nameplates, winding and exact marking bounds in the two export poses."""
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[1]
# The spacecraft keeps the same registry when the executable version changes.
def registry(file, *phrases):
    text = ' '.join((root / file).read_text('utf-8-sig').split())
    for phrase in phrases:
        assert phrase in text, (file,phrase)
registry('Art/KeplerHull.py','ASTERIA/07')
registry('Art/Prologue/Telemetry.py','ASTERIA / 07')
registry('Art/Prologue/PrismReel.py','ASTERIA 07 / CP 171')
registry('Source/PastPerihelion/PrismMenu.cpp','07 / MISSION CONTROL','07 / HOLD')
registry('Source/PastPerihelion/PrismPaint.cpp','07 / PRIMARY')
u,w=np.deg2rad((7.5,10.5))
b=np.array([[np.cos(u),0,np.sin(u)],[0,1,0],[-np.sin(u),0,np.cos(u)]])@np.array([[1,0,0],[0,np.cos(w),-np.sin(w)],[0,np.sin(w),np.cos(w)]])
def check(name):
    a=np.fromfile(root/'Content/Geometry'/('Ark'+name+'.meshbin'),dtype=[('slot','<u4'),('p','<f4',(3,3))])
    xyz=a['p'].astype(float)
    if name=='Ground':xyz=(xyz-[1221,-500,320])@b+[1221,-4910,190]
    if name=='Ground':
        upper=np.fromfile(root/'Content/Geometry/SiteHorizon.topo',dtype='u1',offset=12)
        assert upper.size==len(a)
        assert np.all(upper[np.isin(a['slot'],(4,5,7,10))])
        assert np.all(upper[a['p'][:,:,2].max(axis=1)>6600])
        print('HORIZON',np.sum(upper),'aerial,',len(a),'near')
    found=[]
    for side in (-1,1):
        ids=np.flatnonzero(np.isin(a['slot'],(1,3)) & ((abs(xyz[:,:,0]-1300)<1960) & (xyz[:,:,1]*side>3390) & (xyz[:,:,1]*side<3760) & (xyz[:,:,2]>2510) & (xyz[:,:,2]<2980)).all(1))
        assert len(ids)==32*28 and np.all(np.diff(ids)==1)
        if name=='Ground':assert np.all(upper[ids]), 'Broken lettering from the aerial camera'
        world=a['p'][ids].astype(float)
        assert world[:,:,2].min()>1600. and abs(world[:,:,0]).max()<4200.
        axis=b[:,0] if name=='Ground' else np.array([1.,0,0])
        origin=np.array([1221,-500,320])-b@[1221,-370,0] if name=='Ground' else np.zeros(3)
        reflected=world+2*(1300.-(world-origin)@axis)[:,:,None]*axis
        reflected[:,[1,2]]=reflected[:,[2,1]]
        def normals(pts):return np.cross(pts[:,2]-pts[:,0],pts[:,1]-pts[:,0])
        n=normals(world)
        assert np.allclose(normals(reflected),n-2*(n@axis)[:,None]*axis,atol=.00001)
        local=(reflected-[1221,-500,320])@b+[1221,-4910,190] if name=='Ground' else reflected
        # First stroke of A precedes the final stroke of 7 from both sides in UE.
        assert side*(local[:28,:,0].mean()-local[-28:,:,0].mean())<0
        assert np.all(a['slot'][ids[:25*28]]==1) and np.all(a['slot'][ids[25*28:]]==3)
        found.append(local)
    return np.stack(found)
flight=check('Flight')
ground=check('Ground')
assert np.max(abs(flight-ground))<.01
print('KEPLER_STENCIL_OK each=1792 max cm error',np.max(abs(flight-ground)))
