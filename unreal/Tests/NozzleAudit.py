"""Probe each actual UE throat, not the PBR hull's bounding box."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import numpy as np
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Art/Prologue'))
from Propulsion import *
def triangles(key):
    records=np.fromfile(root/'Content/Geometry'/(key+'.meshbin'),dtype=[('slot','<u4'),('p','<f4',(3,3))])
    return records['p']*.01
classic='--classic' in sys.argv
parts=[triangles(k) for k in ['ArkFlight' if classic else 'SiteRelay','SitePumpFace','SiteTrim']]
leaves={1:'SiteLeafRoot',4:'SiteLeafStripe',7:'SiteLeafCap'}
for i,roll in enumerate(LEAF_PITCH):
    s,c=np.sin(-roll),np.cos(-roll)
    r=[[1,0,0],[0,c,-s],[0,s,c]]
    for j in range(i+1,8):
        panels=triangles('SiteSail' if classic else leaves.get(j,'SiteLeaf'))
        parts.append(panels@np.transpose(r)+np.array(leaf_station(i,j)))
hull=np.concatenate(parts)
ports=triangles('SiteRCS')
allgeom=np.concatenate([hull,ports])
def test(asset,centre,direction,dist,radius):
    axis=np.argmax(np.abs(direction))
    others=[j for j in range(3) if j!=axis]
    end=centre+direction*dist
    bound=(np.minimum(centre,end)-radius,np.maximum(centre,end)+radius)
    k=np.logical_and(asset.max(1)>=bound[0],asset.min(1)<=bound[1]).all(1)
    tr=asset[k]
    cen=tr[:,0]
    b,c=tr[:,1]-cen,tr[:,2]-cen
    def ray(q):
        k1=np.cross(direction,c);det=np.einsum('ij,ij->i',b,k1)
        inv=np.divide(1.,det,out=np.zeros_like(det),where=abs(det)>1e-9)
        gap=q-cen
        u=np.einsum('ij,ij->i',gap,k1)*inv
        k2=np.cross(gap,b)
        v=np.sum(k2*direction,axis=1)*inv
        depth=np.einsum('ij,ij->i',c,k2)*inv
        return ((u>=0)&(v>=0)&(u+v<=1)&(depth>1.e-4)&(depth<dist)).any()
    found=0
    for i in range(41):
        phi=math.pi*2*i/20
        q=centre.copy()
        q[others]+=np.array([math.sin(phi),math.cos(phi)])*(0 if not i else radius*(1 if i>20 else .48))
        found+=int(ray(q))
    return found
for k in MAIN+PORTS:
    at=np.array(k.get('exit',k['at']));d=np.array(k['axis'])
    r=k['radius']
    back=test(hull,at,-d,12.3 if k in PORTS else 27.,r*.67)
    blocked=test(allgeom,at+d*.077,d,r*(20.7 if k in PORTS else 11),.895*r)
    print(k['id'],'overlap probes',back,'exhaust obstructions',blocked,flush=True)
    if k in PORTS:
        assert "--report" in sys.argv or back>=24, (k['id'],'mount does not seat on hull')
        rim=ports.reshape(-1,3)-at
        assert np.count_nonzero((np.abs(np.linalg.norm(rim,axis=1)-r)<.003)&(np.abs(rim@d)<.003))>=32
    if "--report" not in sys.argv:assert not blocked
if '--report' not in sys.argv:print('PORTS CLEAR')
