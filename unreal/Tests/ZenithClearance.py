"""Factory Blender, no active file. Trace the cooked kit's real triangle pairs."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import sys,math,struct
import numpy as np
from mathutils.bvhtree import BVHTree
U=Path(__file__).resolve().parents[1]
G=U/'Content/Geometry'
sys.path.insert(0,str(U/'Art/Zenith'))
if '--' in sys.argv and sys.argv[-1].endswith('m11'):B=Path(sys.argv[-1])
else:B=G/'Flotilla.m11'
data=B.read_bytes()
assert data[:8]==b'MRD11A01'
parts={}
index=12
for j in range(struct.unpack_from('<I',data,8)[0]):
    key,x,y,z,a,b=struct.unpack_from('<32sfffII',data,index)
    index+=52
    v=np.ndarray((a,3),'<f4',data,index,(28,4)).copy()
    index+=a*28
    tri=np.ndarray((b//3,3),'<u4',data,index).copy()
    index+=b*4
    parts[key.rstrip(b'\0').decode()]=(v,tri,np.array([x,y,z]))
assert index==len(data)
def ramp(x):
    t=min(1.,max(0.,x))
    return t*t*(3.-2.*t)
def tree(v,f):
    return BVHTree.FromPolygons(v.tolist(),f.tolist(),all_triangles=True)
def moving(key,R=np.eye(3),delta=np.zeros(3)):
    v,f,_=parts[key]
    pts=v@R.T+delta
    return tree(pts,f),pts[f].mean(1)
def rx(a):
    u,w=math.cos(a),math.sin(a)
    return np.array([[1,0,0],[0,u,-w],[0,w,u]])
def ry(a):
    u,w=math.cos(a),math.sin(a)
    return np.array([[u,0,w],[0,1,0],[-w,0,u]])
def rz(a):
    u,w=math.cos(a),math.sin(a)
    return np.array([[u,-w,0],[w,u,0],[0,0,1]])
def gate(key,hit,t,pts=None):
    if hit and key not in bad:
        bad.add(key)
        item='' if pts is None else (' point='+str(np.round(pts[int(hit[0][0])],2)))
        print('OVERLAP',key,len(hit),'pose',round(t,3),item,flush=True)
bad=set()
nozzle=parts['ZVane'][2]
# Same 16-pin spacing as the engine. Test alternating inner and outer travel.
for t in np.linspace(0,1,41):
    hinges=[]
    for k in range(3):
        arm=rx(k*math.pi/8)
        angle=math.radians(9.71-23.58*t+(.68 if k%2 else -.68))
        hinges.append(moving('ZVane',arm@rz(angle),arm@nozzle))
    for i in range(2):
        probe=hinges[i][0].overlap(hinges[i+1][0])
        gate('nozzle neighbours',probe,t,hinges[i][1])
# Check the entire extension envelope. Ignore only the inner 2.25 m of the
# shoulder, where the concentric pin is intentionally seated in its journal.
pod=moving('Lifter')[0]
spanMin=999;spanMax=0;nearest=999
for d in [-1,1]:
    pivot=np.array([d*21.37,2.5,-3.08])
    # Include the theoretical extremes of a compressed or fully extended leg.
    for terrain in [5.67,10.73,14.17]:
        h=62.64-13.6-3.08-terrain-1.842
        for t in np.linspace(0.,1.,33):
            turn=ramp((t-.021)/.676)
            angle=(1.-turn)*math.radians(79.86)+turn*math.atan2(7.94,h)
            delta=ramp((t-.446)/.554)
            stroke=(1.-delta)*25.73+math.hypot(7.94,h)*delta
            spanMin=min(spanMin,stroke);spanMax=max(spanMax,stroke)
            arm=ry(-d*angle)
            axis=-arm[:,2]
            shoe=pivot+axis*stroke
            sole=ry(-d*angle*.296*(1.-ramp((t-.278)/.482)))
            model={}
            for key,at,m in [('ZStrut',pivot,arm),('ZPiston',pivot+axis*((stroke-16.41)*.501),arm),
                    ('ZRam',shoe-axis*16.41,arm),('Foot',shoe,sole)]:
                item,geo=moving(key,m,at)
                clash=item.overlap(pod)
                if key=='ZStrut':
                    clash=[p for p in clash if np.linalg.norm(geo[p[0]]-pivot)>2.25]
                gate('lift pod / '+key,clash,t,geo)
                model[key]=item
                if key=='Foot':
                    minx=np.min(geo[:,0]*d)
                    nearest=min(nearest,minx)
                    assert minx>15.6,(minx,t)
            gate('foot / strut',model['Foot'].overlap(model['ZStrut']),t)
            gate('foot / sleeve',model['Foot'].overlap(model['ZPiston']),t)
            gate('actuator / barrel',model['ZStrut'].overlap(model['ZPiston']),t)
            gate('rod / sleeve',model['ZRam'].overlap(model['ZPiston']),t)
print('GEAR_TRAVEL',round(spanMin,3),round(spanMax,3),'minimum foot offset',round(nearest,3))
if bad:raise ValueError(sorted(bad))
# Bound each triangle against the full transparent lift volume, including
# magnetic deflection. Use a plane parallel to the thrust axis so that a
# lateral correction anywhere in [-.097, .097] cannot shrink the bound.
def test_jet():
    smallest=1e6
    frames=0
    for d in [-1,1]:
        pivot=np.array([d*21.37,2.5,-3.08])
        j=np.array([d*23.93,6.84,-1.124])
        for height in [5.67,6.8,10.73,14.17]:
            h=62.64-13.6-3.08-height-1.842
            # The other nominal intervals are either covered by the folded leg or have zero deflection.
            for k in [*range(120,367),*range(1920,3061)]:
                t=k/60.
                spread=1.-ramp((t-2.63)/3.1)+ramp((t-46.4)/3.86)
                turn=ramp((spread-.021)/.676)
                angle=(1.-turn)*math.radians(79.86)+turn*math.atan2(7.94,h)
                delta=ramp((spread-.446)/.554)
                stroke=(1.-delta)*25.73+math.hypot(7.94,h)*delta
                arm=ry(-d*angle)
                axis=-arm[:,2]
                shoe=pivot+axis*stroke
                sole=ry(-d*angle*.296*(1.-ramp((spread-.278)/.482)))
                jack=pivot+arm@np.array([0,3.338,-9.16])-j
                y=np.array([-jack[1],jack[0],0])
                y/=np.linalg.norm(y)
                z=np.cross(jack,y)/np.linalg.norm(jack)
                linkage=np.column_stack((jack,y,z))
                rev=ramp((t-32.6)/8.)*(1-ramp((t-45.79)/3.61))
                tilt=.422*rev-.071*ramp((t-3)/3)*(1-ramp((t-8)/5))
                frames+=1
                for key,at,m in [('ZStrut',pivot,arm),('ZPiston',pivot+axis*((stroke-16.41)*.501),arm),
                        ('ZRam',shoe-axis*16.41,arm),('Foot',shoe,sole),('ZLink',j,linkage)]:
                    xyz,tri,_=parts[key]
                    # From either local heading, keep all triangles which
                    # could be downstream of the finite nozzle mouth.
                    p=xyz@m.T+at
                    zz=p[:,2]+18.2
                    xx=p[:,0]
                    gate=zz-tilt*xx-.097*np.abs(p[:,1])
                    if gate.min()>0:continue
                    mask=(gate<=0)[tri].any(1)
                    clearance=d*(xx+tilt*zz)/math.hypot(1.,tilt)-1.64*11.68
                    gap=clearance[tri[mask]].min()
                    smallest=min(smallest,gap)
                    if gap<=0:raise ValueError((d,t,height,key,gap))
    print('JET_STROKE_OK',frames,'samples, minimum separation',round(smallest,4),'m',flush=True)
test_jet()

print('ZENITH_CLEARANCE_OK',flush=True)
