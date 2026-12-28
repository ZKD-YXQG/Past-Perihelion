"""ASTERIA engineering datums. Source for Blender, UE and the steering tests.
All coordinates are in ship-local metres, the vector is EXHAUST, not force.
The mass schedule and ratings are design values for the fictional ship.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import math,json,sys
ART=Path(__file__).resolve().parents[1]
if str(ART) not in sys.path:sys.path.insert(0,str(ART))
from KeplerStations import ENGINES, SHOES, LEAF_PITCH, LEAF_STEP, leaf_station
# Major masses (metric tons), longitudinal centroid and equivalent envelope.
# Y and Z are trimmed with the paired transfer tanks before the trial. The
# tanks are not drained one side at a time during a 10–40 second manoeuvre.
WEIGHTS=(
    ('Primary structure',31500,-1,469,75,55),
    ('Engines and thrust frame',21100,-206,72,106,58),
    ('Power island',15400,-145,58,83,65),
    ('Heat radiators',2750,-151,83,272,60),
    ('Propellant and cryostats',21900,-62,112,72,48),
    ('Pressure spine',31300,27,364,38,30),
    ('Stores and port tender',17200,123,121,75,41),
    ('Bridge, sensors and shield',13700,193,98,64,47),
    ('Longitudinal services',6900,7,407,41,45))
MASS=sum(k[1] for k in WEIGHTS)*1000
CG=sum(k[1]*k[2]*1000 for k in WEIGHTS)/MASS
INERTIA=tuple(sum(1000*m*(((sx,sy,sz)[(axis+1)%3]**2+(sx,sy,sz)[(axis+2)%3]**2)/12.+((x-CG)**2 if axis else 0)) for _,m,x,sx,sy,sz in WEIGHTS) for axis in range(3))
# Main nozzle thrust is cross-trimmed around the local centre of mass.
# The top and bottom banks do not share an exit area or a moment arm.
def main_table():
    unscaled=[r*r for x,y,z,r in ENGINES]
    up=sum(a*c[2] for a,c in zip(unscaled,ENGINES) if c[2]>0)
    down=sum(-a*c[2] for a,c in zip(unscaled,ENGINES) if c[2]<0)
    amounts=[a*(down/up if c[2]>0 else 1.) for a,c in zip(unscaled,ENGINES)]
    return [dict(id='M%d'%(i+1),at=(x,y,z),axis=(-1.,0.,0.),radius=r,force=1.204e9*q/sum(amounts)) for i,((x,y,z,r),q) in enumerate(zip(ENGINES,amounts))]
# Ark.py uses a 1.19 m wide outboard collar and protruding 0.875 m vanes.
# Attach the optically visible jet just outside this lip. This axial shift
# cannot change the torque of a pure +X main thrust.
MAIN_LIP=.887
MAIN=main_table()
for motor in MAIN:
    x,y,z=motor['at'];motor['exit']=(x-MAIN_LIP,y,z)
# At the bow, the transverse manifolds land on frame 15, ahead of the bay.
# At the stern, they clear the outboard leaves on the plane z=0. Vertical
# pods flank the centreline and can be metered differentially for roll.
# Yaw pairs: FP/AS, FS/AP. Pitch pairs: down at bow, up at stern and vice versa.
STATIONS_RCS=(('F',201.,49.65,33.1,-33.1),('A',-170.,62.8,55.2,-39.95))
PAIR_SPAN=STATIONS_RCS[0][1]-STATIONS_RCS[1][1]
ROLL_ARM=11.6
def attitude_table():
    out=[]
    for tag,x,beam,high,low in STATIONS_RCS:
        for side,sign in [('P',-1.),('S',1.)]:
            out.append(dict(id=tag+side,at=(x,sign*beam,0.),axis=(0.,sign,0.),radius=3.65,force=291.e6))
        for face,sign,z in [('U',1.,high),('D',-1.,low)]:
            for side,y in [('P',-ROLL_ARM),('S',ROLL_ARM)]:
                out.append(dict(id=tag+face+side,at=(x,y,z),axis=(0.,0.,sign),radius=2.69,force=146.e6))
    return out
PORTS=attitude_table()
def point(pt,n,delta):return tuple(x+y*delta for x,y in zip(pt,n))
def inlet(r):return point(r['at'],r['axis'],-(12.2 if r['axis'][1] else 11.0))
def header():
    yield '// Generated from Art/Prologue/Propulsion.py. SI units. Outward exhaust normals.'
    yield '#pragma once'
    yield 'namespace PP7::Prop {'
    yield 'struct Socket { const char* Label; double X,Y,Z,Ex,Ey,Ez,Radius,Force; };'
    for key,value in [('Mass',MASS),('Cog',CG),('Ixx',INERTIA[0]),('Iyy',INERTIA[1]),('Izz',INERTIA[2])]:
        yield 'inline constexpr double %s = %.16e;'%(key,value)
    for name,records in [('Main',MAIN),('Trim',PORTS)]:
        yield 'inline constexpr Socket '+name+'[] = {'
        for r in records:
            fields=[*r.get('exit',r['at']),*r['axis'],r['radius'],r['force']]
            yield '    {"%s",%s},'%(r['id'],','.join(format(v,'.16g') for v in fields))
        yield '};'
    yield '}'
def data():return dict(axes='m, forward +X, starboard +Y, dorsal +Z, nozzle exhaust OUT',mass_kg=MASS,cg=(CG,0,0),inertia_kgm2=INERTIA,main=MAIN,thrusters=PORTS,schedule=WEIGHTS)
if __name__=='__main__':
    dest=ART.parent/'Source/PastPerihelion/PrismPorts.h'
    src='\n'.join(header())+'\n'
    if '--check' in sys.argv:assert dest.read_text('utf8')==src
    else:dest.write_bytes(src.encode())
    if '--json' in sys.argv:Path(sys.argv[sys.argv.index('--json')+1]).write_text(json.dumps(data(),indent=2),encoding='utf8')
    print('Ships mass:',MASS,'kg, CoM',CG,'Iy,Iz',INERTIA[1:],'max yaw',math.degrees(PAIR_SPAN*PORTS[0]['force']/INERTIA[2]))
    print([round(m['force']/1e6,1) for m in MAIN])
