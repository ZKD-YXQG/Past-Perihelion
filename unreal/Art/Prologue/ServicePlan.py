"""As-built services in ASTERIA's local metre frame.

Nodes name real ports. A branch is subdivided at every coupling, so both
the drawing and the model can be traced without guessing which tubes touch.
No dimensions in this fictional layout describe a real propulsion plant.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import sys,json,math
from collections import Counter,defaultdict
from FramesPlan import manifest,STATIONS,RISER,SHAFTS,PLANS
import Propulsion as flight
# Partitions follow stress transitions, not a repeated shipping-container pitch.
# start frame index, end (exclusive), module code, Chinese name, length station
BLOCKS=((0,2,'AFT','动力隔舱'),(2,4,'SHOP','机务与散热'),(4,5,'BUS','配电脊'),
        (5,7,'CRYO','休眠救援段'),(7,9,'BIO','生态与计算'),(9,11,'LAB','生活实验段'),
        (11,12,'OPS','航控接口'),(12,13,'DOCK','回收船坞'),(13,15,'BOW','导航与探测'))
def block(i):return next(name for start,end,name,_ in BLOCKS if start<=i<end)
def sign(key):return -1 if key=='P' else 1
def station(x):
    return next((i for i,b in enumerate(STATIONS[1:]) if x<b),len(STATIONS)-2)
def room(d,i,side):
    return f'{d:02}-{i+1:02}-{side}' if (d,i,side)!=(8,12,'P') else '09-13-P'
def jamb(i,side):return STATIONS[i]+(5.21 if i in SHAFTS and side=='S' else 1.54)
def tap(i):return STATIONS[i]+.826
def origin(d):return (7-d)*RISER
def reach(keys,edges):
    todo=list(keys);seen=set(todo)
    while todo:
        a=todo.pop()
        for b in edges[a]:
            if b not in seen:seen.add(b);todo.append(b)
    return seen

LEGEND={
    'FUEL':('燃料供给','Reactor fuel','b683ce'),
    'MASS':('推进工质','Propellant','e98639'),
    'RCS':('姿控供给','Attitude feed','f2b650'),
    'ELEC':('动力母线','Power bus','ffe493'),
    'HOT':('热回流','Hot return','ec5c43'),
    'COLD':('冷却供给','Coolant','42bddb'),
    'WATER':('循环水','Water','5a8fe8'),
    'AIR':('新风','Supply air','68cab0'),
    'EXHAUST':('回风','Return air','a1b6ac'),
    'DATA':('指令与遥测','Avionics','79d7ee'),
    'PRESS':('增压储气','Pressurant','e0ded0')}
# Radii for headers in m. Branches have their own reducers.
RADIUS=dict(FUEL=.226,MASS=.563,RCS=.228,ELEC=.263,HOT=.35,COLD=.35,WATER=.132,AIR=.142,EXHAUST=.124,DATA=.103,PRESS=.139)
def rounded_route(points,r):
    """Stock centreline in metres. Quadratic, tangent elbows match the mesh rings."""
    pts=[tuple(p) for p in points]
    out=[pts[0]]
    for a,b,c in zip(pts,pts[1:],pts[2:]):
        u,v=math.dist(a,b),math.dist(b,c)
        assert min(u,v)>1.e-7,(a,b,c)
        left=[(x-y)/u for x,y in zip(a,b)]
        right=[(x-y)/v for x,y in zip(c,b)]
        if sum(x*y for x,y in zip(left,right))<-.9999:continue
        cut=min(1.61*r,.211*u,.211*v)
        for j in range(5):
            t=j*.25
            out.append(tuple(x+cut*(l*(1.-t)**2+k*t*t) for x,l,k in zip(b,left,right)))
    return out+[pts[-1]]

class Yard:
    def __init__(self):
        self.nodes={};self.lines=[];self.ports={};self.doors=[]
        self.rooms=manifest()['rooms'];self.docks={}
    def node(self,k,pos,kind='tee',name='',part='frame',**info):
        assert k not in self.nodes,k
        assert len(pos)==3 and all(math.isfinite(v) for v in pos)
        self.nodes[k]=dict(pos=tuple(pos),kind=kind,part=part,name=name or k,**info)
        return k
    def line(self,circuit,a,b,*via,r=None,parent='frame',valve=False,page=True):
        pts=[self.nodes[a]['pos'],*via,self.nodes[b]['pos']]
        p=[pts[0]]
        for q in pts[1:]:
            if math.dist(q,p[-1])>1.e-5:p.append(tuple(q))
        assert len(p)>1,(a,b)
        uid=f'{circuit}.{len(self.lines)+1:04}'
        self.lines.append(dict(id=uid,net=circuit,src=a,dst=b,path=p,r=r or RADIUS[circuit],
                               group=parent,shutoff=valve,inspect=page))
        return uid
    def tower(self,tag,side,co,shape,description,part,**kw):
        return self.node(tag+'-'+side,(co[0],sign(side)*co[1],co[2]),shape,description,part,**kw)
    def zones(self):
        for i,(a,b) in enumerate(zip(STATIONS,STATIONS[1:])):
            for d in range(5,11):
                z=origin(d)
                if i:
                    self.doors.append(['SPINE',f'{d:02}-{i+1:02}-X',(a+.149,0,z),block(i)])
                if d==7 and i in (6,7):self.doors.append(['BYPASS',f'RESCUE-{i}',(a+.149,-8.414,z),block(i)])
                for side in 'PS':
                    key=room(d,i,side)
                    if d==7 and i==6:continue # two open banks inside a shared sealed ward
                    self.doors.append(['ROOM',f'{d:02}-{i+1:02}-{side}',(jamb(i,side)+1.145,sign(side)*1.72,z),block(i)])
                if i in SHAFTS and d<10:
                    self.doors.append(['LADDER',f'{d:02}-{i+1:02}-T',(a+2.851,4.01,z),block(i)])
        assert len(self.doors)==289
    def build(self):
        self.zones()
        for side in 'PS':
            s=sign(side)
            def n(k,co,kind='tee',desc='',part='frame',**kw):return self.tower(k,side,co,kind,desc,part,**kw)
            def q(x,y,z):return (x,s*y,z)
            line=self.line
            # Thick shadow walls at both ends of each plant segregate crew and
            # active machinery. A service turret doubles as the reactor head.
            power=n('RX',(-147.8,32.,0.),'reactor','封装反应堆','RX-'+side)
            store=n('PELLET',(-148.3,30.75,-15.07),'fuel','燃料匣','RX-'+side)
            line('FUEL',store,power,q(-148.3,31.,-11.17),q(-147.8,32.,-10.46),valve=True,parent='RX-'+side)
            turbo=n('GEN',(-124.51,31.2,1.27),'converter','能量转换机组','RX-'+side)
            line('ELEC',power,turbo,q(-134.,32.,.0),q(-130.73,31.2,1.27),r=.781,valve=True,parent='RX-'+side)
            high=n('INVERTER',(-124.51,31.20,-9.18),'bus','整流柜','RX-'+side)
            line('ELEC',turbo,high,q(-124.51,31.2,-5.23),r=.575,parent='RX-'+side)
            relay=n('AUX',(-114.75,24.015,-16.14),'battery','黑启动电池','aux-'+side)
            board=n('HV',(-122.43,17.702,-18.84),'switch','直流母排')
            line('ELEC',high,board,q(-124.51,31.2,-13.5),q(-124.51,27.,-17.),q(-122.43,23.1,-18.84),r=.436,valve=True)
            line('ELEC',relay,board,q(-114.75,22.,-18.84),q(-117.,20.,-18.84),valve=True)
            # Pair of segregated fluid trains. Joined at controlled cross-ties.
            a=n('T1',(-83.,28.,.76),'tank','推进工质罐 A','T1-'+side,span=40.)
            b=n('T2',(-36.7,28.,.76),'tank','推进工质罐 B','T2-'+side,span=42.)
            for index,(src,px) in enumerate([(a,-83.),(b,-36.7)],1):
                holder=f'T{index}-'+side
                gas=n(f'G{index}',(px+4.5,25.72,13.71),'bottle','增压瓶组',holder)
                line('PRESS',gas,src,q(px+4.5,28.,13.71),q(px,28.,11.94),q(px,28.,9.71),valve=True,parent=holder)
                feed=n(f'TAP{index}',(px,28.,-13.82),'flange','低温连接座')
                line('MASS',src,feed,q(px,28.,-9.1),valve=True,parent=holder)
            pump=n('TURBO',(-105.17,28.,-13.82),'pump','输送泵站','aux-'+side)
            line('MASS','TAP2-'+side,'TAP1-'+side)
            line('MASS','TAP1-'+side,pump)
            trim=n('CTRL',(-111.66,23.26,-19.9),'regulator','姿控分压器','aux-'+side)
            line('RCS',pump,trim,q(-105.17,28.,-17.36),q(-107.71,25.1,-19.9),r=.362,valve=True)
            header=n('MAIN',(-174.45,26.12,-15.72),'manifold','推进总管')
            line('MASS',pump,header,q(-109.75,28.,-13.82),q(-111.32,28.01,-15.72),q(-119.,28.01,-15.72),q(-125.,26.12,-15.72),valve=True)
            aftbus=n('DRV',(-174.45,21.305,-17.77),'bus','推力室母排')
            line('ELEC',board,aftbus,q(-128.28,19.81,-18.84),q(-168.84,19.81,-18.84),q(-170.12,21.305,-17.77),r=.396)
            # Split pressure manifolds, two headers per end. Each RCS bell
            # has a feed and an electric lead. Inlet points come from flight.
            splitter=n('SPLIT',(-111.66,20.41,-20.5),'tee','姿控总管')
            line('RCS',trim,splitter,valve=True)
            for tag,x,*_ in flight.STATIONS_RCS:
                box=n('REG'+tag,(x,20.41,-20.5),'regulator','姿控阀箱')
                line('RCS',splitter,box,valve=True)
                for port in flight.PORTS:
                    code=port['id']
                    if code[0]!=tag or code[-1]!=side:continue
                    local='pod-'+code
                    start=flight.inlet(port)
                    self.node(code,start,'rcs','姿态发动机',local,outlet=port['at'],axis=port['axis'])
                    if len(code)==2:
                        # Turn around the pressure drum, never through a cabin.
                        pts=[q(x,42.7 if tag=='A' else 33.5,-20.5),q(x,46.8 if tag=='A' else 36.4,-16.8),q(x,46.8 if tag=='A' else 36.4,-2.1)]
                    elif code[1]=='D':
                        pts=[q(x,17.11,-22.41),q(x,11.6,-22.41)]
                    else:
                        pts=[q(x+3.1,21.83,-18.92),q(x+3.1,21.83,17.82),q(x,17.31,20.36),q(x,11.6,20.36)]
                    line('RCS',box,code,*pts,r=.208,valve=True,parent='line-'+code)
                    line('ELEC',box,code,*[(u+.84,v,w) for u,v,w in pts],r=.091,parent='line-'+code)
            # Redundant power backbone with isolated section taps.
            previous=None
            for i in range(15):
                ax=tap(i)
                tapkey=n('DB%02d'%(i+1),(ax,16.69,-16.22),'bus','分电箱')
                if previous:line('ELEC',*([tapkey,previous] if i<=2 else [previous,tapkey]),r=.202)
                if i==2:line('ELEC',board,tapkey,q(ax,16.69,-18.84),valve=True)
                previous=tapkey;lower=tapkey
                for d in range(10,4,-1):
                    if (d,i,side)==(8,12,'P'):continue
                    key=room(d,i,side)
                    z=origin(d)+2.627
                    if (d,i,side)==(9,12,'P'):z=origin(d)+7.455
                    riser=self.node('J-'+key,q(ax,16.69,z),'riser','立管三通',block(i))
                    line('ELEC',lower,riser,r=.112,parent=block(i),page=False)
                    load=self.node('E-'+key,q(ax,15.013,z),'outlet',self.rooms[key]['zh'],block(i),room=key)
                    line('ELEC',riser,load,r=.073,parent=block(i),page=False)
                    lower=riser
            for device,point,br in [('REGF','DB15',201.),('REGA','DB01',-170.),('TURBO','DB03',-105.17)]:
                line('ELEC',point+'-'+side,device+'-'+side,q(br,18.,-16.86),r=.129)
            core=n('DPU',(39.65,12.,1.82),'computer','主控机房','BIO')
            n('REPEATER',(39.65,17.21,8.412),'network','光纤分配器','BIO')
            line('ELEC','E-07-08-'+side,core,q(39.65,14.73,2.627),parent='BIO',r=.079)
            line('DATA',core,'REPEATER-'+side,q(39.65,16.293,1.82),q(39.65,17.21,3.464),parent='BIO')
            for u in [0,1]:
                target=n('AV'+str(u),(201.8 if u else -170.83,17.21,8.412),'network','远端控制器','BOW' if u else 'AFT')
                line('DATA','REPEATER-'+side,target)
                line('DATA',target,('REGF-' if u else 'REGA-')+side,q(201.8 if u else -170.83,19.31,6.877),
                     q(201.8 if u else -170.83,19.31,-18.12))
                if not u:line('DATA',target,aftbus,q(-171.5,18.763,6.343),q(-171.5,18.763,-13.9))
            hx=n('HX',(-117.2,27.42,17.3),'heat','舰外换热器','HX-'+side)
            # Load coolant is isolated from the panel fluid at the exchanger.
            for c,off in [('HOT',-1.),('COLD',1.)]:
                hub=n('DR'+c,(-175.87,24.23+off*1.45,18.94),'manifold','推力室冷却汇管')
                xf=-147.8+off*2.51
                path=[q(xf,31.,10.38),q(xf,31.,15.01+off),q(xf+2.,29.,17.17+off),q(-123.,29.,17.17+off)]
                engine=[q(-170.93,25.+off*1.18,20.61),q(-128.,25.+off*1.18,20.61)]
                if c=='HOT':
                    line(c,power,hx,*path,valve=True)
                    line(c,hub,hx,*engine,valve=True)
                else:
                    line(c,hx,power,*reversed(path),valve=True)
                    line(c,hx,hub,*reversed(engine),valve=True)
            for j,x in enumerate(flight.SHOES):
                node=n(f'RAD{j+1}',(x,42.6,22.7),'radiator','散热翼根',f'wing-{side}{j}')
                for c,f in [('HOT',-1.),('COLD',1.)]:
                    y=34.4+2.11*j
                    delta=(.578 if j==2 else .421)*f
                    deckz=19.62+1.711*j+delta
                    nx=-118.4+2.08*j
                    route=[q(nx,30.44,17.56+1.71*j+delta),q(nx,y,deckz),
                           q(x,y,deckz),q(x,39.96,22.7+f*.638)]
                    if c=='HOT':line(c,hx,node,*route,r=.279,valve=True,parent='tight')
                    else:line(c,node,hx,*reversed(route),r=.279,valve=True,parent='tight')
            life=n('ENV',(61.2,27.86,1.11),'atmos','气体处理机','ENV-'+side)
            line('ELEC','DB09-'+side,life,q(54.21,20.66,-16.22),q(55.7,25.,-11.33),q(55.7,27.86,1.11),r=.204)
            water=n('WTR',(26.53,27.914,-.18),'water','循环水储罐','ENV-'+side)
            mix=n('H2O',(37.,26.11,-8.3),'pump','净化泵','ENV-'+side)
            line('WATER',water,mix,q(26.53,27.914,-7.91),valve=True,parent='ENV-'+side)
            line('WATER',mix,life,q(58.21,26.11,-8.3),q(61.2,27.86,-5.27),valve=True)
            line('ELEC','DB08-'+side,mix,q(37.,23.11,-16.22),r=.084)
            # Life-support feed and recovery standpipes. Two different
            # sides of the passage carry air in opposite directions.
            vents=[]
            for d in range(10,4,-1):
                z=origin(d)
                flow='AIR' if side=='P' else 'EXHAUST'
                main=n(f'VENT{d}',(74.82,17.69,z+3.687),'duct','气密风管','BIO')
                if vents:
                    line(flow,*( [vents[-1],main] if side=='P' else [main,vents[-1]] ),parent='BIO')
                elif side=='P':
                    line(flow,life,main,q(73.22,27.,1.11),q(74.82,24.39,-1.28),q(74.82,24.39,z+3.687),r=.324)
                else:line(flow,main,life,q(74.82,24.39,z+3.687),q(74.82,24.39,-1.28),q(73.22,27.,1.11),r=.324)
                vents.append(main)
                stations=[]
                for i,(a,b) in enumerate(zip(STATIONS,STATIONS[1:])):
                    xx=74.82 if i==8 else a+(6.02 if i in SHAFTS else 4.41)
                    tee=n(f'VT{d}-{i}',(xx,.69,z+3.687),'duct','送回风三通',block(i))
                    if i==8:
                        via=[q(74.82,14.91,z+3.687)]
                        if side=='P':line(flow,main,tee,*via,parent='BIO')
                        else:line(flow,tee,main,*via,parent='BIO')
                    if stations:
                        backward=(i<=8)==(side=='P')
                        line(flow,*( [tee,stations[-1]] if backward else [stations[-1],tee]),parent=block(i),page=False)
                    stations.append(tee)
                    for bank in 'PS':
                        key=room(d,i,bank)
                        if (d,i,bank)==(8,12,'P'):continue
                        leg=xx+(-.346 if side=='P' else .346)
                        coords=(leg,sign(bank)*2.694,z+3.317)
                        grille=self.node(flow+'-'+key,coords,'grille','舱内风口',block(i),room=key)
                        via=[q(leg,.69,z+3.349),(leg,sign(bank)*2.281,z+3.317)]
                        if side=='P':line(flow,tee,grille,*via,r=.073,parent=block(i),page=False)
                        else:line(flow,grille,tee,*reversed(via),r=.073,parent=block(i),page=False)
            # Clean water and grey-water return for occupied bays.
            for key,record in self.rooms.items():
                if record['side']!=side or record['system'] not in 'GLMY':continue
                i=record['frame']-1
                a,b=record['x'];xx=b-2.587-.752*(record["deck"]-5)
                z=record['z']+1.66
                p=self.node('T-'+key,q(xx,15.12,z),'tap','水站',block(i),room=key)
                for offs in [-1,1]:
                    y=17.18+offs*.26
                    tee=n(f'WT{offs}'+key,(xx+.19*offs,y,14.36+offs*.291),'valve','净水接口',block(i))
                    line('WATER',tee if offs<0 else p,p if offs<0 else tee,q(xx+.19*offs,y,z+.31*offs),r=.119,parent=block(i),valve=True)
            # The optical cultivation vessel is outside the shielded seed
            # laboratory. A pair of umbilicals couples its end bells.
            nursery=n('GROW',(99.71,27.8,3.41),'horticulture','培养回路','GROW-'+side)
            line('WATER',life,nursery,q(69.12,30.,1.11),q(76.41,30.,2.31),r=.226,valve=True)
            line('WATER',nursery,mix,q(82.58,27.8,3.41),q(76.12,27.8,-8.86),q(54.,30.41,-8.86),r=.199,valve=True)
            line('ELEC','DB10-'+side,nursery,q(80.83,21.6,-14.87),q(86.47,25.9,-8.16),r=.146)
            line('AIR',life,nursery,q(69.18,24.33,2.93),q(78.18,24.33,4.297),r=.27,valve=True)
            # A tee at every water drop, no duplicate longitudinal runs.
            for offs in (-1,1):
                taps=[k for k in self.nodes if k.startswith('WT'+str(offs)) and k.endswith(side)]
                root=n(f'W-HEAD{offs}',(37.,17.18+offs*.26,14.36+offs*.291),'valve','BIO')
                taps.append(root);taps.sort(key=lambda k:self.nodes[k]['pos'][0])
                for j in range(len(taps)-1):
                    fwd=(j>=taps.index(root))==(offs<0)
                    line('WATER',*([taps[j],taps[j+1]] if fwd else [taps[j+1],taps[j]]),parent=self.nodes[taps[j]]['part'])
                via=[q(37.+offs*.244,20.1+offs*.33,-6.6),q(37.+offs*.244,20.1+offs*.33,12.87)]
                if offs<0:line('WATER',mix,root,*via,valve=True)
                else:line('WATER',root,mix,*reversed(via),valve=True)
        self.line('EXHAUST','ENV-S','ENV-P',(64.22,28.,-17.66),(61.2,25.1,-22.46),
                  (61.2,-25.1,-22.46),(64.22,-28.,-17.66),r=.395,parent='frame')
        for k,c,x,z in [('MAIN','MASS',-171.63,-24.5),('HV','ELEC',-122.43,-21.68),('CTRL','RCS',-109.16,-24.99)]:
            self.line(c,k+'-P',k+'-S',(x,-15.,z),(x,15.,z),valve=True)
        self.motors()
        return self
    def motors(self):
        # Each service plug in the thrust plate mates to a distinct fitting on
        # the engine head. A/B supplies cover upper and lower pairs separately.
        for j,entry in enumerate(flight.MAIN):
            x,y,z=entry['at'];id=entry['id']
            side='P' if j in (0,2,4) else 'S'
            plug=(x+52.8,y,z)
            self.node(id,plug,'engine','主推进器 '+id,part=id,outlet=entry['exit'],axis=entry['axis'])
            for k,(net,tag,radius) in enumerate([('MASS','MAIN',.488),('ELEC','DRV',.323),('HOT','DRHOT',.204),('COLD','DRCOLD',.204)]):
                s=sign(side)
                start=tag+'-'+side
                # Four lugs on the floating saddle face.
                y0=y+sign(side)*(-1.63 if k%2==0 else 1.63)
                z0=z+(-1.59 if k<2 else 1.59)
                terminal=(plug[0]+1.14,y0,z0)
                m=self.node(id+'-'+net,terminal,'union',id+' / '+net,'frame')
                a,b,c=self.nodes[start]['pos']
                if j<2:
                    tx=-186.-1.74*k
                    y1=(19.16+.86*k)*s
                    travel=[(a-3.422,b-1.26*s,c+(1.15 if k%2==0 else -.72)),(tx,y1,c),
                            (tx,y1,z0),(tx,y0,z0)]
                elif j<4:
                    tx=-181.91-1.07*k
                    travel=[(a-3.44,b+(1.+k*.1)*s,c+2.1+(1.61 if k==3 else 0)),(tx,y0,c+2.1+(1.61 if k==3 else 0)),(tx,y0,z0)]
                else:
                    tx=-176.12+.615*k
                    travel=[(a-.827,b-.8*s,c-3.43+(1.72 if k==3 else 0)),(tx,y0,c-3.43+(1.72 if k==3 else 0)),(tx,y0,z0)]
                if net=='HOT':
                    self.line(net,id,m,r=radius,parent=id)
                    self.line(net,m,start,*reversed(travel),r=radius,valve=True)
                else:
                    self.line(net,start,m,*travel,r=radius,valve=True)
                    self.line(net,m,id,r=radius,parent=id)
    def check(self):
        graph=defaultdict(lambda:defaultdict(set))
        degrees=Counter()
        used=set()
        for e in self.lines:
            a,b=e['src'],e['dst'];c=e['net']
            assert a!=b and e['id'] not in used
            assert e['path'][0]==self.nodes[a]['pos'] and e['path'][-1]==self.nodes[b]['pos']
            assert min(math.dist(p,q) for p,q in zip(e['path'],e['path'][1:]))>.048,(e['id'],a,b)
            graph[c][a].add(b);degrees[a]+=1;degrees[b]+=1
            used.add(e['id'])
        assert not set(self.nodes)-set(degrees),set(self.nodes)-set(degrees)
        def walk(c,starts,ends):
            got=reach(starts.split(),graph[c])
            assert set(ends)<=got,(c,starts,sorted(set(ends)-got)[:5])
        engines={r['id'] for r in flight.MAIN}
        pods={r['id'] for r in flight.PORTS}
        for side in 'PS':
            heat='HX-'+side;core='RX-'+side
            fins={'RAD'+str(j+1)+'-'+side for j in range(3)}
            walk('HOT',core,fins)
            for x in fins:walk('COLD',x,[core])
            walk('FUEL','PELLET-'+side,[core])
            for tank in (1,2):
                t='T'+str(tank)+'-'+side
                walk('PRESS','G'+str(tank)+'-'+side,[t])
                walk('MASS',t,['MAIN-'+side])
            walk('ELEC',core,['HV-'+side,'TURBO-'+side])
            walk('DATA','DPU-'+side,['DRV-'+side,'REGF-'+side,'REGA-'+side])
        walk('ELEC','RX-P RX-S',engines|pods|{'E-'+k for k in self.rooms})
        walk('MASS','T2-P T2-S',engines)
        walk('RCS','TURBO-P TURBO-S',pods)
        walk('COLD','HX-P HX-S',engines)
        for k in engines:
            bank='P' if k in ('M1','M3','M5') else 'S'
            walk('HOT',k,['HX-'+bank])
        walk('AIR','ENV-P',{'AIR-'+k for k in self.rooms})
        walk('WATER','WTR-P WTR-S',['GROW-P','GROW-S'])
        for k in self.rooms:walk('EXHAUST','EXHAUST-'+k,['ENV-P'])
        for k in self.rooms:
            if 'T-'+k not in self.nodes:continue
            walk('WATER','WTR-P WTR-S',['T-'+k])
            walk('WATER','T-'+k,['H2O-'+k[-1]])
        return dict(Counter(e['net'] for e in self.lines))
    def save(self,path):
        data=dict(nodes=self.nodes,routes=self.lines,doors=self.doors,rooms=self.rooms,legend=LEGEND,blocks=BLOCKS,
                  propulsion=flight.data(),counts=self.check(),unit='m')
        Path(path).write_text(json.dumps(data,ensure_ascii=False,indent=1),encoding='utf8')

if __name__=='__main__':
    yard=Yard().build()
    print('NETWORK',yard.check(),len(yard.nodes),len(yard.lines),len(yard.doors))
    if len(sys.argv)>1:yard.save(sys.argv[1])
