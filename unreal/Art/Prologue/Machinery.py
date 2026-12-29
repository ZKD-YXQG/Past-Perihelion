"""Batcheable fabrication primitives. +X along ship, Z up."""
from collections import defaultdict
def mesh(label,pts,faces,mats,ids=None,parent=None,smooth=False):
    m=bpy.data.meshes.new(label);m.from_pydata(pts,[],faces);m.update()
    for mat in mats:m.materials.append(mat)
    if ids is not None:m.polygons.foreach_set('material_index',ids)
    if smooth:m.polygons.foreach_set('use_smooth',[True]*len(faces))
    return ob(label,m,parent)
def bevel(o,w=.012,segments=2):
    q=o.modifiers.new('Bead','BEVEL');q.width=w;q.segments=segments;q.harden_normals=True;q.limit_method='ANGLE'
    m=o.modifiers.new('Normals','WEIGHTED_NORMAL');m.keep_sharp=True
    return o
def sphere(label,p,scale,mat,parent=None,steps=64):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=steps,ring_count=steps//2)
    o=bpy.context.object;o.name=label;o.data.materials.append(mat);o.parent=parent;o.location=p
    o.scale=scale if isinstance(scale,(list,tuple,V)) else (scale,)*3
    o.data.polygons.foreach_set('use_smooth',[True]*len(o.data.polygons));return o
def clone(o,p,parent=None,rotation=None):
    q=o.copy();s.collection.objects.link(q);q.parent=parent;q.location=p
    if rotation is not None:q.rotation_euler=rotation
    return q
X=(1,0,0);Y=(0,1,0);Z=(0,0,1)
class Parts:
    def __init__(self):
        self.pts=[];self.faces=[];self.ids=[];self.mat={}
    def geo(self,pts,faces,material):
        m=self.mat.setdefault(material,len(self.mat))
        i=len(self.pts);self.pts.extend(pts)
        for f in faces:
            self.faces.append(tuple(j+i for j in f));self.ids.append(m)
    def box(self,p,size,mat,turn=None):
        x,y,z=V(size)*.5
        pts=[V((a*x,b*y,c*z)) for c in [-1,1] for b in [-1,1] for a in [-1,1]]
        if turn is not None:
            rot=Euler(turn).to_matrix() if isinstance(turn,(tuple,list)) else turn
            pts=[rot@v for v in pts]
        p=V(p)
        self.geo([p+v for v in pts],[(0,2,3,1),(4,5,7,6),(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5)],mat)
    def rod(self,a,b,w,mat,n=12,thick=None):
        a,b=V(a),V(b);d=(b-a)
        if d.length<.00001:return
        if thick:
            self.box((a+b)*.5,(w,thick,d.length),mat,d.to_track_quat('Z','Y'));return
        self.lathe((a+b)*.5,d,[(-d.length/2,w),(d.length/2,w)],mat,n)
    def lathe(self,p,ax,profile,mat,n=40,closed=False):
        d=V(ax).normalized()
        a=d.orthogonal().normalized();b=d.cross(a);p=V(p)
        rim=[cos(tau*i/n)*a+sin(tau*i/n)*b for i in range(n)]
        pts=[p+r*v+d*m for m,r in profile for v in rim]
        rows=len(profile)
        faces=[]
        for j in range(rows if closed else rows-1):
            k=(j+1)%rows
            faces.extend([(i+n*j,(i+1)%n+n*j,(i+1)%n+n*k,i+n*k) for i in range(n)])
        if not closed:faces.extend([tuple(reversed(range(n))),tuple(range(n*(rows-1),n*rows))])
        self.geo(pts,faces,mat)
    def ring(self,p,ax,r,w,h,mat,n=48):
        self.lathe(p,ax,[(-h/2,r),(h/2,r),(h/2,r-w),(-h/2,r-w)],mat,n,True)
    def cable(self,p,r,mat,n=8):
        for a,b in zip(p,p[1:]):self.rod(a,b,r,mat,n)
    def put(self,label,parent=None,rounding=0,steps=2):
        q=mesh(label,self.pts,self.faces,list(self.mat),self.ids,parent)
        if rounding:bevel(q,rounding,steps)
        return q
def font(label,loc,text,size,mat,turn=(pi/2,0,0),parent=None,mid=True,font=None):
    d=bpy.data.curves.new(label,'FONT');d.body=text;d.size=size;d.resolution_u=4
    if mid:d.align_x='CENTER'
    d.align_y='CENTER'
    if font is not None:d.font=font
    q=ob(label,d,parent);q.location=loc;q.rotation_euler=turn;d.materials.append(mat)
    return q
def polyline(label,pts,r,mat,parent=None,closed=False):
    d=bpy.data.curves.new(label,'CURVE');d.dimensions='3D';d.bevel_depth=r;d.bevel_resolution=1
    c=d.splines.new('POLY');c.points.add(len(pts)-1)
    for i,v in enumerate(pts):c.points[i].co=(*v,1)
    c.use_cyclic_u=closed
    q=ob(label,d,parent);d.materials.append(mat);return q
def ark(parent,damage=False):
    # Construct the film version from the flight silhouette rather than animated stills.
    in_service=globals().get('shot') in ('burn','limb','wake','shield','graze','corehit','coast','bowshock','strikeice','marquee')
    name='ArkGround' if damage else 'SiteRelay' if in_service else 'ArkFlight'
    f=root/'Content/Geometry'/(name+'.meshbin')
    a=np.fromfile(f,dtype=[('slot','<u4'),('xyz','<f4',(3,3))])
    load('SurfaceFinish')
    mat=enamel8()
    coords=np.ascontiguousarray(a['xyz'][:,::-1,:].reshape(-1,3)*.01)
    q=mesh('PP-07 • '+name,coords,np.arange(len(a)*3).reshape(-1,3),mat,a['slot'].copy().astype(np.int32),parent)
    if damage:return q,mat
    q.name='Asteria • 07'
    if globals().get('shot')!='assembly':
        load('Maneuver')
        attitudes10(parent,mat)
    return q,mat
exec(compile((root/'Art/KeplerStations.py').read_bytes(),'KeplerStations','exec'))
bell=ENGINES
def refit(parent,F,live=True,sails=True):
    load('FluxCollar')
    rail=Parts();hot=Parts();trim=Parts()
    for i,(x,y,z,r) in enumerate(bell):
        power=material('Magnetic pinch %02d'%i,(.137,.482,.949),.22,.17,(4.1 if live else .005))
        impingement8(hot,rail,power,F,(x,y,z,r))
        for j in range(3):
            hot.ring((x+.9+j*1.51,y,z),X,r*(.94-.025*j),.16+j*.06,.35,power if j==2 else F[8],80)
        # A cage and concentric throat retain detail in the hot part of the engine.
        for j in range(10):
            f=.78-j*.058
            hot.ring((x+6.+.41*j,y,z),X,r*f,r*(.021 if j%2==0 else .037),.35,power if j in (1,7) else F[6] if j in (3,5) else F[8],84)
        hot.lathe((x+9.62,y,z),X,[(-.21,r*.207),(.18,r*.225)],power,80)
        for a in np.arange(0,tau-.001,tau/60):
            for f,df in [(.82,.206),(.49,.28)]:
                rail.rod((x+4.4,y+r*f*cos(a),z+r*f*sin(a)),(x+5.47,y+r*(f-df)*cos(a+.046),z+r*(f-df)*sin(a+.046)),.106,F[6],6)
            rail.rod((x+.24,y+r*.92*cos(a),z+r*.92*sin(a)),(x+4.4,y+r*.82*cos(a),z+r*.82*sin(a)),.077,F[2],6)
        for j in range(40):
            a=tau*j/40
            def pt(dx,dr):return V((x+dx,y+(dr*r)*cos(a),z+(dr*r)*sin(a)))
            rail.rod(pt(-.31,.949),pt(6.71,.824),.079,F[0],8)
            if j%2:continue
            rail.rod(pt(1,1.06),pt(16,.965),.108,F[6],8)
            rail.rod(pt(6.71,.824),pt(12,.624),.087,F[8],8)
            trim.box(pt(.19,1.07),(1.6,.53,.66),F[2],(a,0,0))
            trim.box(pt(-.72,1.07),(.31,.21,.32),F[10 if j%10==0 else 8],(a,0,0))
        for j in range(160):
            a=tau*j/160
            rr=1.017+rng.uniform(.016,.065)
            v=(x+2.59,y+r*rr*cos(a),z+r*rr*sin(a))
            trim.box(v,(rng.uniform(.39,2.16),.14,.37),F[6 if j%5 else 8],(a,0,0))
            if not j%4:
                rail.rod((x+3.32,v[1],v[2]),(x+9.,y+r*1.014*cos(a),z+r*1.014*sin(a)),.108,F[8],10)
        for j in range(4):rail.ring((x+.35+1.09*j,y,z),X,r*1.043,.111,.143,F[8],84)
    rail.put('Bell • struts',parent)
    hot.put('Magnetic compression',parent)
    for side in (-1,1):
        for j in range(11):
            x=-70.7+15.4*j
            for k in range(12):
                t=x+1.07*(k-5.5)
                trim.box((t,side*34.02,9.93),(.876,.13,.41),rng.choice((F[7],F[10],F[6],F[6],F[8])))
                trim.box((t,side*33.53,11.43),(.422,.94,.41),F[0])
            for h in range(3):
                z=11.52+h*.24
                trim.rod((x-7.48,side*34.24,z),(x+7.48,side*34.24,z),.072,F[1 if h==2 else 6],8)
            for u in (-1,1):
                x1=x+u*6.35
                trim.box((x1,side*34.51,11.74),(.39,.22,.97),F[8])
                trim.box((x1,side*34.68,11.59),(.22,.16,.31),F[4 if u==1 else 2])
        for x in WATER_BAYS:
            for j in range(73):
                dx=rng.uniform(-7.01,7.01);dz=rng.uniform(-8.17,8.97)
                trim.box((x+dx,side*42.14,dz),(rng.uniform(.31,1.19),.26,rng.uniform(.14,.36)),F[6 if j%6 else 8])
    # Sensor trenches, lifting lugs, wiring runs, bay service catwalks.
    for row in WATER_BAYS:
        for y,z in [(-42.47,-7.7),(-42.52,9.33)]:
            trim.box((row,y,z),(16.64,.22,.34),F[0])
            for k in range(15):
                u=row-7.77+1.12*k
                trim.box((u,y-.17,z+.381),(.073,.093,.69),F[8])
                trim.box((u,y-.19,z-.19),(.14,.157,.143),F[6])
            trim.rod((row-7.8,y-.21,z+.71),(row+7.98,y-.21,z+.71),.053,F[1],8)
            trim.rod((row-7.8,y-.21,z+.34),(row+7.98,y-.21,z+.34),.042,F[1],8)
        for u in (-1,1):
            for j in range(11):
                x=row+u*(9.22+.122*j)
                trim.rod((x,-43,8.33),(x+.43*u,-43,-4.92),.062,F[8 if j%3 else 6],8)
            trim.box((row+u*9.54,-43.48,6.63),(1.6,.32,.34),F[8])
        for k in range(4):
            x=row-5.7+3*k
            trim.box((x,-42.14,4.7),(2.21,.151,1.92),F[6])
            for j in range(15):
                trim.box((x,-42.35,3.88+.117*j),(2.19,.35,.05),F[8],(.4,0,0))
        font('Tugs',(row,-42.016,6.91),'ASTERIA     /    MAINTENANCE     WALKWAY         %02d'%abs(row),.5,F[8],parent=parent)
    for k in range(10):
        trim.rod((132.6,-20.8,32.91+k*.128),(180.2,-20.8,31.83+k*.128),.076,F[6 if k%2 else 8],8)
    for i in range(34):
        x=132.8+i*1.426
        trim.box((x,-21.08,33.65-.026*(x-132.)),(.218,.35,2.44),F[8])
        trim.box((x,-21.29,34.21-.026*(x-132.)),(.117,.29,.39),F[7 if i%8==1 else 6])
    if sails:
        for i in range(3):
            for j in range(i+1,8):
                leaf=leaf_model(parent,F,j)
                leaf.location=leaf_origin(i,j)
                leaf.rotation_euler=(-LEAF_PITCH[i],0,0)
    # Narrow dish feed on a double gimbal. Repeated runs are routed beneath it.
    tube=Parts()
    for k in range(13):
        color=F[(0,8,2,6,1,8,0,6,3,1,6,2,8)[k]]
        out=-33.9-.15*k
        z=12.42+k*.186
        tube.cable([(-40,out,z),(-15,out,z),(-12,out-1.9,z+1.5),(23,out-1.9,z+1.5),(26,out,z),(45,out,z)],.074,color,9)
        for j in range(12):
            u=-39+j*7.2
            y=out-1.9 if -14<u<26 else out
            zz=z+(1.5 if -14<u<26 else 0)
            tube.ring((u,y,zz),X,.105,.047,.167,F[8 if j%4 else 0],9)
    tube.put('Instrument feed • starboard',parent)
    q=Parts()
    q.lathe((162,-18.1,37.),Z,[(-2.1,1.88),(-.52,1.91),(.07,1.49),(.96,1.16)],F[2],48)
    for t in [.3,.64,.91]:q.ring((162,-18.1,37+t),Z,1.53,.18,.11,F[8],56)
    q.put('Ka antenna bearings',parent,.021)
    p=axis('Search',(162,-18.1,38),parent);p.rotation_euler=(.37,0,0)
    kcurve(p,'rotation_euler',lambda t:(.37,0,1.21*t-.68))
    q=Parts()
    q.lathe((0,0,2.29),Y,[(-1.23,2.75),(-.26,1.91),(.45,.51),(.69,.42)],F[8],72)
    q.lathe((0,-1.21,2.29),Y,[(-.031,2.731),(.039,2.72)],F[2],72)
    for i in range(3):
        a=2*pi*i/3
        q.rod((2.69*cos(a),-1.28,2.29+2.69*sin(a)),(0,-3.12,2.29),.038,F[1],7)
        q.ring((0,-1.266,2.29),Y,.81+.898*i,.042,.11,F[8],48)
    q.rod((0,-3.21,2.29),(0,-3.61,2.29),.212,F[10],12)
    for x in (-.81,.81):q.rod((x,0,0),(x,0,2.29),.204,F[1])
    q.put('Ranging antenna',p,.012)
    trim.put('Rescue numbers • service rails',parent,.027)
    for x in (-61.44,76.29):
        font('Airlock mark',(x,-34.16,-5.18),'07',3.01,F[1],parent=parent)
    pumps8(parent,F)
    if shot!='burn':add_mounts(parent,F)
    # The side pump is accessible while the fitting team is still welding.
    # Seal it for flight. The shield shot only sees the nose, while Scar
    # and Ice own their animated and ruptured variants of this same module.
    if shot in ('wake','limb','nova','burn','marquee'):
        load('Breakup')
        driveBay7(parent,F,'graze')
    return hot

def add_mounts(group,slots):
    rack={'ship':group, 'F':slots}
    exec(compile((arts/'Outrigger.py').read_bytes(),'Outrigger','exec'),dict(globals(),**rack))
def planet(p,r,tilt=.18,power=1.):
    m=material('Aegir • upper weather deck',(.08,.11,.2),0,.88)
    n,wire=graph(m)
    bs=m.node_tree.nodes.get('Principled BSDF')
    tc=n('TexCoord')
    tex=n('TexImage',{0:tc.outputs['UV']},image=loadtex(root/'Art/Orbit/T_JovianField.png',True))
    channels=n('SeparateColor',{0:tex.outputs[0]})
    ramp=n('ValToRGB',{0:channels.outputs[0]}).color_ramp
    ramp.elements.remove(ramp.elements[1])
    for i,(val,col) in enumerate([(.06,(.008,.022,.048)),(.29,(.055,.115,.174)),(.48,(.15,.238,.289)),(.63,(.312,.435,.5)),(.77,(.6,.646,.645)),(.96,(.79,.78,.71))]):
        e=ramp.elements.new(val) if i else ramp.elements[0];e.position=val;e.color=(*[j*power for j in col],1.)
    pattern=n('TexNoise',{'Vector':tc.outputs['Generated'],'Scale':191.,'Detail':6.5,'Roughness':.72,'Distortion':.77})
    mottled=n('Math',{0:pattern.outputs[0],1:.52,2:.693},operation='MULTIPLY_ADD')
    contrast=n('VectorMath',{0:m.node_tree.nodes.get('Color Ramp').outputs[0],'Scale':mottled.outputs[0]},operation='SCALE')
    wire(contrast.outputs[0],bs.inputs['Base Color'])
    bs.inputs['Specular IOR Level'].default_value=.033
    # Blue scattering at grazing angles. Twilight leaks through the thin high clouds.
    fres=n('LayerWeight',{'Blend':.5}).outputs['Facing']
    mask=n('Math',{0:fres,1:4.5},operation='POWER')
    glow=n('Math',{0:mask.outputs[0],1:.48},operation='MULTIPLY')
    bs.inputs['Emission Color'].default_value=(.239,.571,1.,1)
    wire(glow.outputs[0],bs.inputs['Emission Strength'])
    o=sphere('Aegir',p,r,m,None,256);o.rotation_euler=(tilt,.21,1.28)
    return o

def leaf_origin(lane,index):
    return V(leaf_station(lane,index))
def leaf_model(parent,F,index=None):
    name='SiteSail'
    if index is not None and globals().get('shot') in ('burn','limb','wake','shield','graze','corehit','coast','bowshock','strikeice','marquee'):
        name={1:'SiteLeafRoot',4:'SiteLeafStripe',7:'SiteLeafCap'}.get(index,'SiteLeaf')
    f=root/'Content/Geometry'/(name+'.meshbin')
    data=np.fromfile(f,dtype=[('slot','<u4'),('xyz','<f4',(3,3))])
    verts=np.ascontiguousarray(data['xyz'][:,::-1,:].reshape(-1,3)*.01)
    return mesh('Duplex radiator',verts,np.arange(len(verts)).reshape(-1,3),F,data['slot'].copy().astype(np.int32),parent)
