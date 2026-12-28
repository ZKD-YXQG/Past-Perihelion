"""Installation datums for Kepler's third working slipway. Units are metres.
No animated scaling of flight hardware. Clear a real bore for each moving
engine, counterbore the pressure wells, leave a small gap for the weld bead.
"""
# SPDX-License-Identifier: MIT
def relief(surface,normal,b):
    """Split triangles by a plane, keeping the original winding and slot IDs."""
    v,m=surface
    if not len(v):return surface,surface
    n=np.asarray(normal,np.float64)
    coord=(v@n)-b
    low=coord.max(1)<=0
    high=(coord.min(1)>=0)&~low
    both=~(low|high)
    if not both.any():return (v[low],m[low]),(v[high],m[high])
    ds=coord[both];points=v[both].astype(np.float64);slots=m[both]
    def one(side,mask):
        tris=[v[mask]];materials=[m[mask]]
        ok=ds*side>=0
        for count in (1,2):
            rows=ok.sum(1)==count
            if not rows.any():continue
            indices=(ok[rows] if count==1 else ~ok[rows]).argmax(1)
            ix=np.arange(len(indices))[:,None],(indices[:,None]+np.arange(3))%3
            a,c,d=points[rows][ix].transpose((1,0,2))
            fa,fc,fd=ds[rows][ix].T
            p=a+(c-a)*(fa/(fa-fc))[:,None]
            q=a+(d-a)*(fa/(fa-fd))[:,None]
            for tri in ([(a,p,q)] if count==1 else [(p,c,d),(p,d,q)]):
                t=np.asarray(tri,dtype=np.float32).transpose((1,0,2))
                valid=np.sum(np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])**2,1)>1.e-13
                tris.append(t[valid]);materials.append(slots[rows][valid])
        return np.concatenate(tris),np.concatenate(materials)
    return one(-1,low),one(1,high)

def mouth11(surface,unit):
    # Open from aft all the way to the thrust face. A plunger can be withdrawn
    # on the same path. A conventional blind hole would still clip at the rim.
    x,y,z=unit['at']
    r=unit['radius']*1.178+.56
    v,slots=surface
    k=((v[:,:,1].max(1)>y-r-.6)&(v[:,:,1].min(1)<y+r+.6)&
       (v[:,:,2].max(1)>z-r-.6)&(v[:,:,2].min(1)<z+r+.6))
    if not k.any():return surface
    waste,free=divide((v[k],slots[k]),0,x+55.01)
    keep=[(v[~k],slots[~k]),free]
    for i in range(28):
        a=tau*i/28
        waste,off=relief(waste,(0,cos(a),sin(a)),r+y*cos(a)+z*sin(a))
        keep.append(off)
        if not len(waste[0]):break
    return combine(keep)

def machine11(unit,index,side):
    # Each removable flight plate has a clear opening in its travel direction.
    # Aft mask and the fixed toe of the keel are machined before assembly.
    if index==0:
        unit=carve(unit,((-182.23,-181.82),(-19.72,19.72),(-29.,61.)))
        for u in drive10.MAIN:
            if u['at'][1]*side>=0:unit=mouth11(unit,u)
        return unit
    if index==1:
        for u in drive10.MAIN[4:]:
            if u['at'][1]*side>0:unit=mouth11(unit,u)
    # Envelopes of the six decks, lugs, coil rooms, heat exchangers and tanks.
    # The port lock and tender extend out past the plates later on.
    cuts=[
       (-182.,212.24,19.535,-25.12,23.6),
       (-182.,212.24,11.53,-53.,-24.91),
       (-182.,-176.61,41.24,-29.18,21.94),
       (-176.61,-167.2,39.1,-25.28,-5.),
       (-118.07,-109.79,35.68,-26.21,-23.71),
       (-167.2,-123.,43.42,-24.81,-12.719),
       (-123.,-106.,35.91,-25.,-9.1),
       (-106.,-14.,36.95,-25.,-10.91),
       (14.,134.,37.01,-25.,-8.783),
       (67.,189.,27.01,-21.1,17.591),
       (-168.,-167.2,43.42,-17.,-7.),
       (-182.,212.24,16.5,23.56,24.63),
       (-27.,33.1,13.6,23.58,25.53),
       (79.7,130.4,13.6,23.58,27.14),
       (-169.,-124.14,42.84,-17.18,11.08),
       (-130.12,-118.18,36.68,-11.,7.74),
       (-125.13,-109.01,33.17,-22.44,22.12),
       (-109.01,-101.48,31.65,-22.44,0.),
       (-103.8,-14.83,36.83,-15.09,14.95),
       (16.92,69.12,36.29,-12.34,8.23),
       (78.02,123.09,34.35,-10.95,9.49)]
    if side==-1:cuts.extend([(10.035,14.385,70.,-.237,4.108),(153.56,178.39,65.,-8.89,.473)])
    for a,b,w,h,t in cuts:
        if not len(unit[0]):break
        vs=unit[0]
        if vs[:,:,0].max()<a or vs[:,:,0].min()>b:continue
        unit=carve(unit,((a,b),(-w,w),(h,t)))
    return unit

def slide11(v):
    # S-curve acceleration, a long constant-speed interval, four percent
    # creep. No pause or reversal in the middle of a stroke.
    v=clamp(v)
    if v<.16:return 3.125*v*v/.821
    if v<.802:return (v-.08)/.821
    return 1-(1.-v)**2/(.396*.821)
def fits11(obj,samples):
    obj.animation_data_clear()
    for t,p in samples:pos(obj,V(p),1+60*t)
    for f in obj.animation_data.action.layers[0].strips[0].channelbags[0].fcurves:
        for k in f.keyframe_points:k.interpolation='LINEAR'
def stroke11(node,delta,a,b):
    fits11(node,[(a+(b-a)*j/48,V(delta)*(1-slide11(j/48))) for j in range(49)])

def press11(obj,block):
    # The rail keeps each drum axially clear during the lift. After all nine
    # shoes touch, a train of eight short draw strokes seats the dry flanges.
    # Movement of any station is the sum of its unclosed aft joints.
    j=block
    start=9.71+j*.178
    travel=27.8+3.125*(j%3)
    end=11.97+j*.152
    gap=1.614
    def here(t):
        dz=travel*(1-slide11((t-start)/(end-start)))
        dx=sum(gap*(1-slide11((t-13.223-.134*i)/1.233)) for i in range(1,j+1))
        return (dx,0.,dz)
    tt=np.arange(561,941,2)/60.
    fits11(obj,[(t,here(t)) for t in tt])
    obj['Travel (m)']=list(here(9.35))
    obj['Move in']=start
    obj['Seated']=(13.223+.134*j+1.233) if j else end

def timed11(obj,a,b=None):
    # Off-camera staging occurs on an actual cut. The hardware is full scale
    # throughout its on-screen stroke, including the final preload.
    if a:
        kv(obj,'hide_render',True,1)
        kv(obj,'hide_render',False,1+round(60*a))
    if b:
        if not a:kv(obj,'hide_render',False,1)
        kv(obj,'hide_render',True,1+round(60*b))

def route11(part):
    while part:
        if 'Travel (m)' in part or part.get('Stage')=='Joint':return part
        part=part.parent
    return None

def reservation11():
    """Finish the external ribs to fit the wells before the lifts.
    The outer coaming is swaged inboard. Regulator runs that bridge two
    pressure units are installed *after* both units have seated.
    """
    s.frame_set(N)
    key=mounts10['frame']
    deferral=[]
    for obj in tuple(s.objects):
        if obj.type not in ('MESH','CURVE','FONT'):continue
        carrier=route11(obj)
        if not carrier:continue
        stage=carrier['Stage'];net=obj.get('System','')
        if stage=='Cell' and obj.type=='MESH':
            a,b=carrier['Limits']
            m=obj.data
            vs=np.empty(3*len(m.vertices),np.float32)
            m.vertices.foreach_get('co',vs)
            vs=vs.reshape(-1,3)
            mat=np.array(obj.matrix_world,dtype='f')
            v=vs@mat[:3,:3].T+mat[:3,3]
            # No translating stub longer than a gasket may bridge stations.
            if (v[:,0].max()>b+.48 or v[:,0].min()<a-.48) and net in LEGEND:
                deferral.append(obj)
            w=np.abs(v[:,1])
            # Do not swage a service run. Its endpoint must remain coaxial
            # with the corresponding port in the engineering register.
            if w.max()>17.38 and net in ('HAB','JACKET','FRAME'):
                assert m.users==1,obj.name
                v[:,1]=np.sign(v[:,1])*(np.minimum(w,17.38)+np.maximum(w-17.38,0.)*.434)
                inv=np.linalg.inv(mat)
                xyz=np.ascontiguousarray(v@inv[:3,:3].T+inv[:3,3],np.float32)
                m.vertices.foreach_set('co',xyz.reshape(-1));m.update()
        if stage=='Keel' and net in LEGEND:timed11(obj,18.6)
        elif stage=='Keel' and net=='FRAME' and ('REG' in obj.name):timed11(obj,21.6)
        elif stage=='Joint':timed11(obj,18.6)
        elif stage=='Rest':
            # The radiator pivots, nozzle supports and their flexible lines
            # are fed through the external access bays after jacket capture.
            t=31.2 if net in ('HOT','COLD','POD','RCS','ELEC') or 'Radiator / pivot' in obj.name else 21.6
            timed11(obj,t)
        elif stage=='Cell':timed11(obj,9.6)
        elif stage in ('Plant','Storage','Ecology'):timed11(obj,15.6)
        elif stage=='Skin' and carrier.get('Flight plate',-1)!=0:timed11(obj,27.6)
        elif stage in ('RCS','Thermal'):timed11(obj,31.2)
        elif stage=='Drive':timed11(obj,3.6)
    for obj in deferral:
        m=obj.matrix_world.copy()
        obj.parent=key;obj.matrix_world=m
        timed11(obj,18.6)
    print('LATE INTERCONNECTS',len(deferral),flush=True)
    s.frame_set(1)
