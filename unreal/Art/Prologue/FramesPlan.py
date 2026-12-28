"""ASTERIA 07 • Pressure and service compartments. All units are metres."""
# SPDX-License-Identifier: MIT
import json
from pathlib import Path
# x points toward the nose. D07 is the sill of the surviving egress lock.
STATIONS=(-182.,-151.,-120.,-88.,-56.,-24.,-5.83,32.,56.,80.,104.,130.,154.,178.,200.,212.)
RISER=4.4
SHAFTS=(1,4,7,10,13)
# Every string is one longitudinal run from stern to bow. The other side
# carries a different load. M is mechanical service, not an occupied deck.
PLANS={
 5:('RHRVTSAAGGWNCCT','VHRATSAGGWNCCNT'),
 6:('PHVCEWWMMLLNNCT','PHAVEMWCMLLNCTT'),
 7:('RPMFWSYEEBANCTT','RPAVWSYBEEANCCT'),
 8:('PHFMKSWMSVEBJKT','PHPWKSMMSVEWFKT'),
 9:('PVHSKTAVBKFWJKT','PHSKKTBVBAFFKKT'),
10:('PHVVKSBASVBTKKV','PHVAKBSVTTBVKKV')}
# Equipment, printable label, Chinese label, restoration circuit.
SYSTEMS={
'R':('Drive control','推进控制室','power'),'P':('Induction plant','感应动力室','power'),
'H':('Heat exchanger','换热机房','power'),'V':('Baffled reservoirs','隔舱水库','water'),
'S':('Distribution board','分电间','power'),'T':('Sensor trunks','探测阵列','navigation'),
'W':('Pressure shop','气密修造间','repair'),'F':('Fabrication','构件工场','repair'),
'K':('Secured freight','系固货舱','stores'),'A':('Atmosphere loop','空气循环舱','life'),
'G':('Seed laboratory','种源培养室','garden'),'M':('Medical bay','医疗舱','life'),
'L':('Galley and mess','餐厅与配餐间','life'),'B':('Crew bunks','船员住舱','passage'),
'E':('Compute banks','计算阵列','compute'),'Y':('Ward 036–079','休眠区 036–079','berths'),
'N':('Optical navigation','光学导航室','navigation'),'C':('Flight deck','飞行指挥室','navigation'),
'J':('Recovery dock','回收船坞','hangar')}
def manifest():
    rooms={}
    edges=[]
    def edge(a,b,kind='door'):edges.append([a,b,kind])
    for deck,(port,star) in PLANS.items():
        assert len(port)==len(star)==len(STATIONS)-1
        for i,(a,b) in enumerate(zip(STATIONS,STATIONS[1:])):
            wing=f'{deck:02}-{i+1:02}'
            hall=wing+'-X'
            if i:edge(f'{deck:02}-{i:02}-X',hall,'pressure door')
            if i in SHAFTS and deck>5:edge(f'{deck-1:02}-{i+1:02}-X',hall,'ladder')
            for letter,code in zip('PS',(port[i],star[i])):
                key=wing+'-'+letter
                en,zh,rule=SYSTEMS[code]
                if code=='J' and deck==8:
                    edge(hall,'09-13-P','mezzanine')
                    continue
                rooms[key]=dict(side=letter,frame=i+1,deck=deck,x=[a,b],z=(7-deck)*RISER,
                                system=code,en=en,zh=zh,restore=rule)
                edge(hall,key)
    edge('07-06-P','07-07-P','rescue bypass')
    edge('07-07-P','07-08-P','rescue bypass')
    edge('07-07-P','LOCK-P','collar')
    edge('09-13-P','BAY-P','external shutter')
    return dict(rooms=rooms,edges=edges,stations=STATIONS,ladder_frames=[s+1 for s in SHAFTS])
def verify(data):
    rooms=data['rooms'];seen={'LOCK-P'}
    assert len(rooms)==179 and all(len(r['x'])==2 for r in rooms.values())
    for _ in range(len(rooms)):
        for a,b,_ in data['edges']:
            if a in seen or b in seen:seen.update((a,b))
    assert set(rooms)<=seen and 'BAY-P' in seen and len(seen)==271
    assert all(STATIONS[k+1]-a>11 for k,a in enumerate(STATIONS[:-1]))
    return len(rooms),len(data['edges'])
if __name__=='__main__' and __file__.endswith('FramesPlan.py'):
    d=manifest();print('COMPARTMENTS',verify(d))
