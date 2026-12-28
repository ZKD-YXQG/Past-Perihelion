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
    if any(offset):
        for j in range(31):
            t=j/30.
            # A take-up, constant haul and a slow seating stroke. The camera
            # always moves at a uniform speed between editorial cuts.
            def speed(v):
                if v<.13:return v*v/(2*.13*.87)
                if v<.87:return (v-.065)/.87
                return 1-(1-v)**2/(2*.13*.87)
            pos(q,V(offset)*(1.-speed(t)),1+60*(begin+(end-begin)*t))
    mechanisms.append(q)
    return q

def build_carriers10():
    cradle=install('00 / thrust frame',(0.,0.,0.),0.,0.,'Keel',tag='frame')
    drivebins=[[] for _ in range(6)]
    for name,side,index,(xyz,slots) in section_skin(launch_skin(root,bpy,drivebins)):
        if side:
            stop=(55.68 if side>0 else 60.82)+.284*max(0,index-2)
            if index==0:
                # The tail-end adapter halves are placed on the keel first.
                stop=7.19-(.41 if side>0 else 0.)
                delta=side*65.13
                start=1.86
            else:
                delta=side*(60. if side>0 else 209.)
                start=stop-5.7
            parent=install(('Port' if side<0 else 'Starboard')+' / shell %02d'%(index+1),(0,delta,0),start,stop,'Skin')
            shell9[side,index]=parent
        else:parent=cradle
        obj=mesh(name,xyz.reshape(-1,3),np.arange(xyz.size//3).reshape(-1,3),F,slots,parent)
        obj['System']='SKIN' if side else 'KEEL'
    for j,parts in enumerate(drivebins):
        stop=(10.16,11.38,13.43,12.89,14.41,13.91)[j]
        unit=drive10.MAIN[j]
        q=install(unit['id']+' / drive bell',(-77.4-4.44*j,0,0),stop-5.831,stop,'Drive',tag=unit['id'])
        xyz,slots=combine(parts)
        body=mesh('Magnetic engine / '+unit['id'],xyz.reshape(-1,3),np.arange(xyz.size//3).reshape(-1,3),F,slots,q)
        body['System']='MAIN';body['Socket']=unit['id'];body['Outlet']=list(unit['exit'])
        body['Capacity MN']=unit['force']/1.e6
    for side in (-1,1):
        suffix='P' if side<0 else 'S'
        dt=.82 if side>0 else 0.
        for key,stage,stop in [('RX','Plant',20.793),('HX','Plant',23.097),('T1','Storage',27.14),
                               ('T2','Storage',28.93),('aux','Plant',16.57),('ENV','Ecology',31.48),('GROW','Ecology',47.32)]:
            code=key+'-'+suffix
            # All six work trains lower from overhead. The reactor and the
            # storage columns are outside the pressure drums' vertical path.
            delta=(0.,0.,69.7 if key!='aux' else 65.)
            install(code+' / supply',delta,stop-5.9-dt,stop-dt,stage,tag=code)
        for lane in range(3):
            stop=67.19-.486*lane-dt
            unit=install('Radiator '+suffix+str(lane+1),(0.,side*20.61,5.1),stop-3.861,stop,'Thermal',
                         shell9[side,1],f'wing-{suffix}{lane}')
            for k in range(8):
                leaf=leaf_model(unit,F)
                if side>0:leaf.scale.y=-1.
                leaf.location=leaf_station(lane,k,side)
                leaf.rotation_euler=(side*LEAF_PITCH[lane],0,0)
                leaf.name=f'{suffix}{lane+1} / panel {k+1:02}'
                leaf['System']='FIN'
    for k,(i,j,name,_) in enumerate(BLOCKS):
        stop=(30.38,33.55,34.91,36.25,38.031,37.43,40.29,42.24,44.18)[k]
        q=install(name+' / pressure cell',(0,0,63.+(k%3)*3.72),stop-7.172,stop,'Cell',tag=name)
        q['Centreline']=(STATIONS[i]+STATIONS[j])*.5
    install('Flight services / transverse stays',(0,0,52.),42.98,48.05,'Rest',tag='tight')
    install('Emergency lock / seal',(0,-69.,0),43.61,48.42,'Rest',tag='LOCK')
    install('Recovery dock / stroke',(0,-78.,0),43.93,49.482,'Rest',tag='BAY')
    for record in drive10.PORTS:
        k=record['id'];side=sign(k[-1]);index=9 if k[0]=='F' else 1
        # Internal distribution lines seat on their own sides. The two vertical
        # groups ride with the plates rather than crossing occupied decks.
        mount=shell9[side,index]
        stageshift=V(record['axis'])*9.71
        stop=mount['Seated']+.98
        q=install('Vernier / '+k,stageshift,stop-1.78,stop,'RCS',mount,'pod-'+k)
        mounts10['line-'+k]=mount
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
load('Crane')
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
 (0,7.8,'01  Keel',(80,-152,47),(-36,-139,32),(-53,0,-12),(-146,0,-9),33,34,-5,-2),
 (7.8,15.,'02  Engine bells',(-374,-164,65),(-316,-127,43),(-220,0,1),(-224,-17,4),31,34,-3,1),
 (15.,23.8,'03  Conversion',(-199,-103,65),(-107,-94,10),(-156,-32,59),(-139,-28,-3),31,36,5,1),
 (23.8,31.5,'04  Propellant',(-148,-106,29),(-36,-105,21),(-90,-25,23),(-41,-25,1),38,41,3,-2),
 (31.5,38.25,'05  Pressure drums',(122,-137,58),(43,-109,48),(21,0,22),(-16,0,3),35,37,-4,-2),
 (38.25,43.8,'06  07-08-X',(25.32,-.327,1.787),(29.76,-.053,1.713),(33.14,-.073,1.784),(36.52,.124,1.831),29,26,0,0),
 (43.8,49.4,'07  Services',(-96.402,-37.12,-11.23),(-87.921,-35.11,-12.181),(-91.731,-28.,-13.64),(-91.267,-28.,-13.682),44,39,-4,1),
 (49.4,55.3,'08  Cutaway',(361,-163,112),(223,-178,76),(54,0,0),(-68,0,0),28,29,5,1),
 (55.3,62.1,'09  Jacket',(115,-654,149),(-143,-589,124),(15,-43,0),(-37,0,1),39,37,1,-3),
 (62.1,68.001,'10  Acceptance',(-468,-629,248),(-573,-569,201),(-37,0,6),(-38,0,6),44,44,-5,-2)]
def gallery_eye(v):
    t=v*(N-1)/60.
    for a,b,name,p,q,c,d,m,n,l,r in shots10:
        if a<=t<b:
            f=(t-a)/(b-a)
            return V(p).lerp(V(q),f),V(c).lerp(V(d),f),tween(m,n,f),tween(l,r,f)
camera(gallery_eye)
for j in shots10:s.timeline_markers.new(j[2],frame=1+round(j[0]*60))
print('BUILD_COMPLETE',len(mechanisms),len(s.objects),flush=True)
