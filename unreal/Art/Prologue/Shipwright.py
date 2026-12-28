"""ASSEMBLY / keel, engines, pressure drum, services, heat rejection, closeout."""
# SPDX-License-Identifier: MIT
load('Drydock')
load('FramesPlan')
load('ShipSkin')
load('Maneuver')
load('Ironwork')
load('PressureForms')
load('DockJoint');load('Equipment10')
bpy.data.objects.remove(old,do_unlink=True)
SHEET=manifest()
verify(SHEET)
YARD10=Yard().build()
print('SERVICE_CONTINUITY',YARD10.check(),flush=True)
mechanisms=[];shell9={};mounts10={}
def install(name,offset,begin,end,kind,parent=None,tag=None):
    q=axis(name,parent=parent if parent is not None else ship)
    q['Stage']=kind;q['Move in']=begin;q['Seated']=end
    q['Travel (m)']=list(offset)
    if tag:mounts10[tag]=q
    if any(offset):stroke11(q,offset,begin,end)
    mechanisms.append(q)
    return q

load('SlipFit')

def build_carriers10():
    cradle=install('00 / thrust frame',(0.,0.,0.),0.,0.,'Keel',tag='frame')
    drivebins=[[] for _ in range(6)]
    for name,side,index,(xyz,slots) in section_skin(launch_skin(root,bpy,drivebins)):
        if side:
            xyz,slots=machine11((xyz,slots),index,side)
            # The aft mask is fixed and bored out. The rest seats from the
            # centre outwards with no lateral travel across a drive bell.
            rank=abs(5-index)
            stop=29.912+rank*.168+(.258 if side<0 else 0.)
            start=stop-2.224
            delta=side*(43.2 if side>0 else 57.4)
            if not index:delta=0.;start=stop=0.
            parent=install(('Port' if side<0 else 'Starboard')+' / shell %02d'%(index+1),(0,delta,0),start,stop,'Skin')
            parent['Flight plate']=index
            shell9[side,index]=parent
        else:parent=cradle
        obj=mesh(name,xyz.reshape(-1,3),np.arange(xyz.size//3).reshape(-1,3),F,slots,parent)
        obj['System']='SKIN' if side else 'KEEL'
    for j,parts in enumerate(drivebins):
        stop=(7.19,8.153,6.119,7.839,8.837,8.427)[j]
        unit=drive10.MAIN[j]
        q=install(unit['id']+' / drive bell',(-53.71 if j==2 else -26.1-2.44*j,0,0),max(3.6,stop-3.811),stop,'Drive',tag=unit['id'])
        xyz,slots=combine(parts)
        body=mesh('Magnetic engine / '+unit['id'],xyz.reshape(-1,3),np.arange(xyz.size//3).reshape(-1,3),F,slots,q)
        body['System']='MAIN';body['Socket']=unit['id'];body['Outlet']=list(unit['exit'])
        body['Capacity MN']=unit['force']/1.e6
    for side in (-1,1):
        suffix='P' if side<0 else 'S'
        dt=.116 if side>0 else 0.
        # The reactor, heat exchanger and auxiliary plant share a single skid.
        # No suspended pump has to pass through the cooler above it.
        for key,stage,stop in [('RX','Plant',17.869),('HX','Plant',17.869),('T1','Storage',17.869),
                               ('T2','Storage',18.399),('aux','Plant',17.869),('ENV','Ecology',18.153),('GROW','Ecology',17.991)]:
            code=key+'-'+suffix
            delta=(0.,0.,27.62)
            install(code+' / supply',delta,15.6+max(0.,stop-18.),stop-dt,stage,tag=code)
        for lane in range(3):
            stop=33.17-.267*lane-dt
            unit=install('Radiator '+suffix+str(lane+1),(0.,side*12.05,0.),31.21+lane*.047,stop,'Thermal',
                         shell9[side,1],f'wing-{suffix}{lane}')
            for k in range(8):
                leaf=leaf_model(unit,F)
                if side>0:leaf.scale.y=-1.
                leaf.location=leaf_station(lane,k,side)
                leaf.rotation_euler=(side*LEAF_PITCH[lane],0,0)
                leaf.name=f'{suffix}{lane+1} / panel {k+1:02}'
                leaf['System']='FIN'
    for k,(i,j,name,_) in enumerate(BLOCKS):
        q=install(name+' / pressure cell',(0,0,0),0.,0.,'Cell',tag=name)
        q['Limits']=(STATIONS[i],STATIONS[j])
        q['Centreline']=(STATIONS[i]+STATIONS[j])*.5
        press11(q,k)
    # The fixed inner ducts, stays and the RCS foundations are installed
    # between lifts. Carrying these on the jackets would rake the apparatus.
    for tag,name in [('tight','Flight services'),('LOCK','Emergency lock'),('BAY','Recovery dock')]:
        install(name+' / bolt up',(0,0,0),21.6,21.6,'Rest',tag=tag)
    for record in drive10.PORTS:
        k=record['id'];side=sign(k[-1]);index=9 if k[0]=='F' else 1
        mount=shell9[side,index]
        stageshift=V(record['axis'])*6.14
        stop=32.401+(.143 if side<0 else 0.)
        q=install('Vernier / '+k,stageshift,31.221,stop,'RCS',mount,'pod-'+k)
        mounts10['line-'+k]=mounts10['tight']
        pod10(q,F,record,True)['System']='POD'
    print('CARRIERS',len(mechanisms),flush=True)
build_carriers10()
STANCHION8=247.;CROWN8=121.
dock=yard([ship]*3)
key=(.275,-.65,.72)
earth((.127,1.,-.324),key,-.396,-.236)
sun(key,(1.,.848,.671),5.38,1.14)
sun((-.57,-.74,.18),(.43,.577,1.),1.28,9.67)
sun((.53,.3,-.43),(.28,.5,.94),.85,19.73)
s.view_settings.exposure=.103
load('Deckworks')
shop=Ironwork(YARD10,mounts10)
shop.girders();shop.plant();shop.services();shop.seals(deck_roots)
pressure10(shop);finish10(shop)
load("Hardpoints");load("SpineSockets")
print('MACHINERY READY',len(shop.objects),'OBJECTS',len(s.objects),flush=True)
reservation11()
load('Crane')
load('ArcYard')
# Drawing and corridor relays get real illumination rather than composited
# on-screen graphics. Aiming lights follow the work at full scale.
def work_lights10():
    for j in range(8):
        x=18.344+j*3.717
        light('D07 / inspection strip',(x,.109,3.171),(x+.67,0,.65),(.72,.842,1.),91.,2.091,'AREA',.461,parent=mounts10['BIO' if x>32 else 'CRYO'])
    light('D07 / door',(29.,.733,1.95),(32.,0.,1.561),(1.,.736,.447),84.,1.3,'AREA',1.71,parent=mounts10['CRYO'])
    light('D07 / reverse',(34.83,-.782,1.65),(32.,0.,1.637),(.488,.781,1.),138.,1.74,'AREA',1.02,parent=mounts10['BIO'])
    for ix,x in enumerate([-152.,-86.,-20.,47.,99.,168.]):
        light('Gantry spot '+str(ix), (x,-54.,38.),(x-3.,-17.,3.),(.743,.896,1.),34211.,31.,height=13.,parent=dock)
work_lights10()
# A module is rigged off-stage before its lift. No mass floats in the hero
# path. In the master file these pieces are always available in the outliner.
shots10=[
 (0,3.6,'01  Rail weld',(-69,-35,-7),(-103,-55,1),(-81,-16,-15),(-114,-13,-13),34,31,-6,-2),
 (3.6,6.6,'02  Bearing race',(-300,-124,38),(-266,-91,24),(-246,-47,12),(-228,-56,12),35,42,3,0),
 (6.6,9.6,'03  Six thrusters',(-348,-177,81),(-361,-131,57),(-232,-9,2),(-242,-7,0),32,33,-5,-1),
 (9.6,12.6,'04  Pressure train',(214,-170,81),(119,-144,59),(21,2,18),(-23,0,-1),29,33,-4,0),
 (12.6,15.6,'05  Paired collars',(62,-46,23),(42,-38,14),(33,-16,9),(32,-19,7.53),35,42,-2,0),
 (15.6,18.6,'06  Power and remass',(-179,-98,46),(-88,-95,16),(-135,-32,21),(-64,-28,0),31,32,2,0),
 (18.6,21.6,'07  CP-171',(-96.402,-37.12,-11.23),(-87.921,-35.11,-12.181),(-91.731,-28.,-13.64),(-91.267,-28.,-13.682),44,39,-4,1),
 (21.6,24.6,'08  First passage',(25.32,-.327,1.787),(29.76,-.053,1.713),(33.14,-.073,1.784),(36.52,.124,1.831),29,26,0,0),
 (24.6,27.6,'09  Open ship',(308,-186,106),(167,-181,79),(45,0,0),(-86,0,1),27,31,5,1),
 (27.6,31.2,'10  Cladding',(85,-477,164),(-104,-474,128),(23,-12,0),(-28,-1,3),34,35,1,-3),
 (31.2,33.6,'11  Radiator shoes',(-80,-182,101),(-164,-218,107),(-117,-49,28),(-179,-59,26),32,30,-3,-1),
 (33.6,36.001,'12  Hand-over',(-512,-614,229),(-588,-537,168),(-39,0,4),(-40,0,5),44,44,-5,-2)]
def gallery_eye(v):
    t=v*(N-1)/60.
    for a,b,name,p,q,c,d,m,n,l,r in shots10:
        if a<=t<b:
            f=(t-a)/(b-a)
            return V(p).lerp(V(q),f),V(c).lerp(V(d),f),tween(m,n,f),tween(l,r,f)
camera(gallery_eye)
for j in shots10:s.timeline_markers.new(j[2],frame=1+round(j[0]*60))
print('BUILD_COMPLETE',len(mechanisms),len(s.objects),flush=True)
