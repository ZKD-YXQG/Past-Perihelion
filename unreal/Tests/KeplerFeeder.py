"""Proof of the atlas links independently of the UE draw code."""
# SPDX-License-Identifier: MIT
from pathlib import Path
from math import sin,cos,radians,dist
from collections import defaultdict
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Art/Prologue'))
from CircuitBook import plan,walk
from RoomRuns import register,write_table
from FramesPlan import STATIONS
from ServicePlan import rounded_route

xyz,refs,gates,rooms=table=register(plan,walk)
header=Path(__file__).resolve().parents[1]/'Source/PastPerihelion/PrismLeads.inc'
assert header.read_text('utf8')=='\n'.join(write_table(table))+'\n'
points=lambda p:tuple(round(x,5) for x in p)
def at(key):return points(plan.nodes[key]['pos'])
# A correct tag is insufficient if the highlighted curve shortcuts a fitting,
# reverses a stream, or steps across to the other side of a crossing.
allowed=defaultdict(set)
for edge in plan.lines:
    curve=list(map(points,rounded_route(edge['path'],edge['r'])))
    allowed[edge['net']].update(zip(curve,curve[1:]))
def route(span,net,head,tail):
    a,n,length=span
    path=[xyz[i] for i in refs[a:a+n]]
    assert len(path)==n and path[0]==at(head) and path[-1]==at(tail)
    assert all(link in allowed[net] for link in zip(path,path[1:]))
    assert abs(sum(map(dist,path,path[1:]))-length)<.0003
    return path

def camera(pos,centre,range_,yaw,el):
    # Constraining dimension is the 1600 x 900 design rectangle.
    a,b=map(radians,(yaw,el))
    x,y,z=(u-v for u,v in zip(pos,centre))
    radial=x*cos(a)+y*sin(a)
    f=800/(.477*(range_-radial*cos(b)-z*sin(b)))
    return 800+f*(x*sin(a)-y*cos(a)),450-f*(z*cos(b)-radial*sin(b))

def check(index,points,centre,range_,yaw=-90,el=52):
    seen=[]
    for spot in points:
        px,py=camera(spot,centre,range_,yaw,el)
        assert 19<px<1581 and 154<py<655,(index,spot,px,py)
        seen.append((px,py))
    return seen

def fit(index,paths):
    corners=list(zip(*paths))
    size=[max(p)-min(p) for p in corners]
    centre=[(max(p)+min(p))*.5 for p in corners]
    x,y,z=size
    depth=.6157*y+.7881*z
    distance=max(100,1.38*x+.5*depth,4.13*(.7881*y+.6157*z)+.5*depth)
    centre[2]-=distance*.022
    check(index,paths,centre,distance)

networks=set()
for index,(key,power,air,exhaust,j,n) in enumerate(rooms):
    points_here=route(power,'ELEC','RX-'+key[-1],'E-'+key)
    first=route(air,'AIR','ENV-P','AIR-'+key)
    last=route(exhaust,'EXHAUST','EXHAUST-'+key,'ENV-S')
    networks.add(key)
    fit(index,points_here)
    fit(index,first+last)
    bay=index%30//2
    centre=[sum(STATIONS[bay:bay+2])*.5,5.72 if index%2 else -5.72,(2-index//30)*4.4+1.72]
    if index in (114,144):centre[1:]=[-7.7,-4.2]
    check(index,[xyz[vertex] for vertex,_,_ in gates[j:j+n]],centre,83,-93,59)
assert len(networks)==179
# One continuous selection graph, including climbing up from D10.
seen=set()
todo=[72]
while todo:
    item=todo.pop()
    if item in seen:continue
    seen.add(item)
    first,count=rooms[item][-2:]
    todo.extend(to for _,to,_ in gates[first:first+count] if to not in seen)
assert len(seen)==180
print('FEEDERS_OK',len(seen),'addresses',len(networks)*3,'unique paths',len(gates),'links')
