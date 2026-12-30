"""Asteria coastal engineering kit. Blender 5.1, metres, +X forward.
Combine like parts per editable collection, retaining actual hinge origins.
This file has no network, add-on or external file requirements.
"""
# SPDX-License-Identifier: MIT
import bpy,math,random,struct,json
from pathlib import Path
from math import pi,cos,sin,sqrt,radians,tau
from mathutils import Matrix, Vector, Euler
V=Vector
X=V((1,0,0));Y=V((0,1,0));Z=V((0,0,1));O=V((0,0,0))
def rx(a):return Matrix.Rotation(radians(a),3,'X')
def ry(a):return Matrix.Rotation(radians(a),3,'Y')
def rz(a):return Matrix.Rotation(radians(a),3,'Z')
def mix(a,b,t):return a+(b-a)*t
I=Matrix.Identity(3)
materials={}
class Finish:
    def __init__(self,name,hex_,rough=.45,metal=.18,group=0):
        self.name=name;self.tint=tuple(bytes.fromhex(hex_))
        self.linear=tuple((i/255.)**2.2 for i in self.tint)
        self.group=group;self.rough=rough;self.metal=metal
        self.blend=None
        materials[name]=self
    def make(self):
        if self.blend:return self.blend
        b=bpy.data.materials.new(self.name)
        b.use_nodes=True;b.diffuse_color=(*self.linear,1)
        b.metallic=self.metal;b.roughness=self.rough
        p=b.node_tree.nodes.get('Principled BSDF')
        for key,val in [('Base Color',b.diffuse_color),('Roughness',self.rough),('Metallic',self.metal)]:
            p.inputs[key].default_value=val
        if self.group==4:
            p.inputs['Emission Color'].default_value=b.diffuse_color
            p.inputs['Emission Strength'].default_value=4.8
        elif self.group==3:
            p.inputs['Coat Weight'].default_value=.76
            p.inputs['Coat Roughness'].default_value=.064
        self.blend=b
        return b
pearl=Finish('Ceramic shell / oyster','e5e1cd',.31,.14)
bone=Finish('Composite / porcelain','fbf7e8',.28,.15)
greige=Finish('Kevlar / linen','afa892',.5,.13)
ash=Finish('Woven ceramic / shale','7c8581',.6,.16)
sea=Finish('Pressure skin / inlet','245e65',.34,.23)
reeF=Finish('Insulation / sea salt','61aeaa',.32,.32)
brass=Finish('Anodized aluminium','d5a458',.33,.66,1)
paint=Finish('Baked enamel / ochre','ed8729',.33)
warning=Finish('Rescue orange','fa4d20',.31)
lemon=Finish('Aid / pollen','ffd767',.31)
iron=Finish('Anodized steel / graphite','39424a',.42,.69,1)
midnight=Finish('Carbon / midnight','152836',.37,.34)
soot=Finish('Primer','181f26',.55,.14)
slate=Finish('Tungsten','5d7077',.31,.74,1)
zinc=Finish('Titanium','b4c1c3',.24,.77,1)
copper=Finish('Helical coil','bf6e41',.28,.81,1)
glass=Finish('Camera / polarized quartz','183a47',.088,.4,3)
blue=Finish('PV / cobalt','264567',.18,.48,3)
jade=Finish('Blue ice / aerogel','578998',.19,.46,3)
tyre=Finish('Foam tread','24282c',.78,0,2)
rubber=Finish('Nitrile','10151a',.72,.0,2)
mesh=Finish('Louvre','1c2732',.57,.58,5)
light=Finish('Day white','bffafa',.2,.28,4)
nav=Finish('Navigation','4afbe1',.24,.3,4)
led=Finish('Aft repeater','ff4b21',.2,.24,4)
warm=Finish('Living quarters','ffcc73',.31,.17,4)
parts={}
class Chunk:
    def __init__(self,name):
        self.name=name
        self.v=[];self.f=[];self.mat=[];self.shade=[]
    def push(self,coords,polys,mat,shade=False):
        i=len(self.v)
        self.v.extend(coords)
        for k,poly in enumerate(polys):
            self.f.append(tuple(i+j for j in poly))
            self.mat.append(mat[k] if isinstance(mat,list) else mat)
            self.shade.append(shade[k] if isinstance(shade,list) else shade)
class Assembly:
    def __init__(self,key,location,group):
        assert key not in parts
        self.key=key;self.pivot=V(location);self.group=group
        self.chunks={};self.objects=[]
        parts[key]=self
def part(key,location=(0,0,0),group='Coastal exchange'):
    global current
    current=Assembly(key,location,group)
    piece(key)
def piece(label):
    global chunk
    chunk=current.chunks.setdefault(label,Chunk(label))
def surface(coords,polys,mat,shade=False):
    chunk.push(coords,polys,mat,shade)
def join(rings,m,closed=False,smooth=False,cap=True,reverse=False):
    n=len(rings[0]);count=len(rings)
    faces=[];soft=[];mats=[]
    for k in range(count if closed else count-1):
        a,b=k*n,((k+1)%count)*n
        for i in range(n):
            j=(i+1)%n
            faces.append((a+i,a+j,b+j,b+i))
            mats.append(m[k] if isinstance(m,list) else m)
            soft.append(smooth)
    if not closed and cap:
        faces.extend((tuple(reversed(range(n))),tuple(range((count-1)*n,count*n))))
        soft.extend((False,False));mats.extend([m[0],m[-1]] if isinstance(m,list) else [m,m])
    if reverse:faces=[f[::-1] for f in faces]
    surface([tuple(p) for ring in rings for p in ring],faces,mats,soft)
def outline(halfY,halfZ,bevel,segments=2):
    # Counterclockwise in the YZ plane, along local X.
    b=min(halfY*.997,halfZ*.997,bevel)
    if b<=.00001:return [(halfY,-halfZ),(halfY,halfZ),(-halfY,halfZ),(-halfY,-halfZ)]
    return [(sy*(halfY-b)+b*cos((i+j/segments)*pi/2),sz*(halfZ-b)+b*sin((i+j/segments)*pi/2))
        for i,(sy,sz) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))) for j in range(segments+1)]
def loft(stations,m,seg=2,rot=I,at=O):
    # station x, full width, bottom, top, corner radius[, lateral centre, taper at roof]
    rings=[]
    for x,w,z,t,b,*more in stations:
        cy=more[0] if more else 0
        taper=more[1] if len(more)>1 else 0
        rings.append([V(at)+rot@V((x,cy+y*(1-taper*(h/(t-z)+.5)),(t+z)*.5+h)) for y,h in outline(w*.5,(t-z)*.5,b,seg)])
    assert len(set(map(len,rings)))==1
    join(rings,m)
def box(at,size,mat,lip=0.,rot=I,seg=1):
    x,y,z=[q*.5 for q in size];b=min(x*.6,y*.57,z*.57,lip)
    if b<.00002:
        coords=[V(at)+rot@V((i*x,j*y,k*z)) for i in [-1,1] for j,k in ((1,-1),(1,1),(-1,1),(-1,-1))]
        surface(coords,[(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7),(3,2,1,0),(4,5,6,7)],mat)
        return
    data=[(-x,b*.71,b*.29),(-x+b,0,b),(x-b,0,b),(x,b*.71,b*.29)]
    rings=[[V(at)+rot@V((a,c,d)) for c,d in outline(y-inset,z-inset,r,seg)] for a,inset,r in data]
    join(rings,mat)
def face(coords,mat):
    surface([V(p) for p in coords],[tuple(range(len(coords)))],mat)
def plate(loop,normal,depth,mat):
    u=V(normal).normalized()*depth
    a=[V(p) for p in loop]
    if (a[1]-a[0]).cross(a[2]-a[0]).dot(u)<0:a.reverse()
    join([a,[p+u for p in a]],mat)
def axes(axis):
    u=V(axis).normalized()
    a=(X if abs(u.z)>.8 else Z).cross(u).normalized()
    b=u.cross(a)
    return a,b,u
def lathe(at,axis,profile,mat,n=24,closed=False,smooth=True,cap=True,phase=0):
    a,b,u=axes(axis);origin=V(at)
    rim=[a*cos(tau*k/n+phase)+b*sin(tau*k/n+phase) for k in range(n)]
    rings=[[origin+u*z+r*v for v in rim] for z,r in profile]
    join(rings,mat,closed,smooth,cap)
def cyl(at,axis,r,len_,mat,n=24,b=0):
    h=len_*.5
    if b:
        b=min(h*.73,b,r*.47)
        lathe(at,axis,[(-h,r-b),(-h+b,r),(h-b,r),(h,r-b)],mat,n)
    else:lathe(at,axis,[(-h,r),(h,r)],mat,n,smooth=False)
def rod(a,b,r,m,n=10):
    x,y=V(a),V(b);d=y-x
    if d.length>1.e-5:cyl(.5*(x+y),d,r,d.length,m,n)
def tube(points,r,m,n=10):
    # Joined pipe, capped at both ends. Preserve a common normal through bends.
    p=[V(x) for x in points];a=None;rings=[]
    for i,c in enumerate(p):
        u=(p[min(i+1,len(p)-1)]-p[max(0,i-1)]).normalized()
        if a is None or abs(a.dot(u))>.96:a,b,_=axes(u)
        else:a=(a-u*a.dot(u)).normalized();b=u.cross(a)
        rings.append([c+r*(cos(j*tau/n)*a+sin(j*tau/n)*b) for j in range(n)])
    join(rings,m,smooth=True)
def ring(at,axis,r,width,depth,m,n=32,bevel=.009):
    a=r-width;b=r;h=depth*.5;k=min(width*.25,h*.36,bevel)
    profile=[(-h,b-k),(-h+k,b),(h-k,b),(h,b-k),(h,a+k),(h-k,a),(-h+k,a),(-h,a+k)]
    if not k:profile=[(-h,b),(h,b),(h,a),(-h,a)]
    lathe(at,axis,profile,m,n,True)
def bolts(at,axis,r,bolt,mat,n=8):
    a,b,u=axes(axis)
    for j in range(n):
        p=V(at)+r*(cos(j*tau/n)*a+sin(j*tau/n)*b)
        cyl(p,u,bolt,bolt*.8,mat,6)
def rail(a,b,w,t,m):
    start,end=V(a),V(b)
    diff=end-start
    box(.5*(start+end),(diff.length,w,t),m,0,diff.to_track_quat('X','Z').to_matrix())
def collar(a,b,r,m,s=iron):
    a,b=V(a),V(b)
    rod(a,b,r,m,14)
    for u in [.035,.19,.81,.965]:
        cyl(mix(a,b,u),b-a,r*1.18,r*.63,s,16,.019)
def sphere(at,axes_,m,n=18,l=9):
    x,y,z=axes_
    rings=[]
    for j in range(l+1):
        phi=-pi*.499+pi*.998*j/l
        rings.append([V(at)+V((cos(i*tau/n)*x*cos(phi),sin(i*tau/n)*y*cos(phi),z*sin(phi))) for i in range(n)])
    join(rings,m,smooth=True)
def lens(at,axis,r,m=glass,outer=iron):
    a=V(at);u=V(axis).normalized()
    cyl(a,u,r,.41*r,outer,28,.035*r)
    ring(a+u*r*.22,u,r*.91,r*.11,r*.14,zinc,28,.012*r)
    cyl(a+u*r*.25,u,r*.78,r*.136,m,28,.016*r)
    if m==glass:
        ring(a+u*r*.32,u,r*.45,r*.034,r*.047,nav,30,0.)
        cyl(a+u*r*.34,u,r*.34,r*.085,midnight,24)
def grill(at,length,width,mat,rot=I,ribs=12):
    box(at,(length,width,.043),mesh,.014,rot)
    for j in range(ribs):
        box(V(at)+rot@V(((j+.5-ribs/2)*length/ribs,0,.023)),(length/ribs*.44,width*.93,.044),mat,0,rot@ry(17))
def steps(start,end,h,m):
    a,b=V(start),V(end)
    rod(a,b,.029,m)
    rod(a+Z*h,b+Z*h,.036,m)
    rod(a+Z*(h*.55),b+Z*(h*.55),.016,m)
    n=math.ceil((b-a).length/2)
    for i in range(n+1):rod(mix(a,b,i/n),mix(a,b,i/n)+Z*h,.031,m)
digits=['abcdef','bc','abged','abgcd','fgbc','afgcd','afgecd','abc','abcdefg','afgbcd']
def number(at,across,up,text,height,m):
    # Stencilled serials are actual geometry, visible in arbitrary inspections.
    start=V(at);a=V(across).normalized()*(height*.52);b=V(up).normalized()*height
    paths=[((0,1),(1,1)),((1,1),(1,.5)),((1,.5),(1,0)),((0,0),(1,0)),((0,.5),(0,0)),((0,1),(0,.5)),((0,.5),(1,.5))]
    for char in text:
        for seg in digits[int(char)] if char.isdigit() else 'g':
            (x,y),(u,v)=paths[ord(seg)-97]
            rod(start+x*a+y*b,start+u*a+v*b,.052*height,m,6)
        start+=1.46*a
def finish(label,data,loc):
    bm=bpy.data.meshes.new(label)
    bm.from_pydata(data.v,[],data.f)
    bm.update(calc_edges=True)
    references={}
    for m in data.mat:
        if m not in references:
            references[m]=len(references)
            bm.materials.append(m.make())
    bm.polygons.foreach_set('material_index',[references[m] for m in data.mat])
    bm.polygons.foreach_set('use_smooth',data.shade)
    bm.update()
    if label.split('.')[0] in ('Badger','Heron','Petrel','Duct0','Duct1','Wheel0','Wheel1','Scanner'):
        # Smooth the curved pressings, retain the folded edge of each seam.
        bm.polygons.foreach_set('use_smooth',[True]*len(bm.polygons))
        bm.set_sharp_from_angle(angle=radians(31.))
        bm.update()
    obj=bpy.data.objects.new(label,bm)
    loc.objects.link(obj)
    return obj
def export(blend,blob):
    folders={};records=[]
    blob.parent.mkdir(exist_ok=True,parents=True)
    stream=bytearray(b'MRD11A01'+struct.pack('<I',len(parts)))
    import Occlusion
    for part_ in parts.values():
        if part_.group not in folders:
            folder=bpy.data.collections.new(part_.group)
            bpy.context.scene.collection.children.link(folder)
            index=len(folders);offset=V((0,20*index,0)) if index<=3 else V(((index-4)%5*85,145+(index-4)//5*106,0))
            folders[part_.group]=(folder,offset)
        folder,offset=folders[part_.group]
        root=bpy.data.objects.new(part_.key,None)
        folder.objects.link(root);root.location=part_.pivot+offset
        root.empty_display_size=.27
        verts={};faces=[];info={};payload=bytearray()
        stats={'part':part_.key,'group':part_.group,'hinge':list(part_.pivot)}
        for key,data in part_.chunks.items():
            if not data.f:continue
            obj=finish(part_.key+'.'+key,data,folder)
            obj.parent=root;part_.objects.append(obj)
            me=obj.data
            me.calc_loop_triangles()
            points=[v.co for v in me.vertices]
            normals=me.corner_normals
            loops=me.loops
            for tri in me.loop_triangles:
                if tri.area<1.e-9:continue
                coat=data.mat[tri.polygon_index]
                tint=(*coat.tint,coat.group)
                flat=tuple(abs(v) for v in tri.normal)
                k=flat.index(max(flat))
                mirror=(key=='Equipment deck' and part_.key=='Badger' and coat==bone) or (key=='Pilothouse' and part_.key=='Petrel' and coat==bone and all(points[loops[j].vertex_index].x < -1.5 for j in tri.loops))
                indices=[]
                for lid in tri.loops:
                    pos=points[loops[lid].vertex_index].copy();normal=normals[lid].vector.copy()
                    if mirror:pos.y=-pos.y;normal.y=-normal.y
                    uv=(pos.y,pos.z) if k==0 else (pos.x,pos.z) if k==1 else (pos.x,pos.y)
                    packed=struct.pack('<fffhhh4B2eH',*pos,*(round(f*32767) for f in normal),*tint,*uv,
                        round(coat.metal*255)*256+round(coat.rough*255))
                    if packed not in verts:
                        verts[packed]=len(verts)
                        payload+=packed
                    indices.append(verts[packed])
                faces.extend(indices if mirror else (indices[0],indices[2],indices[1]))
        if part_.key.startswith('Wheel'):
            sign=-1 if part_.key.endswith('0') else 1
            for j,(x,y) in enumerate([(-.723,2.021),(-2.929,2.015)]):
                axle=bpy.data.objects.new(part_.key+' / axle '+str(j+2),None)
                folder.objects.link(axle);axle.location=V((x,y*sign,.76))+offset
                axle.empty_display_size=.23
                for ob in part_.objects:
                    inst=ob.copy();folder.objects.link(inst);inst.parent=axle
        if part_.key in {'ZWaterjet','ZScrew'}:
            root.location.y-=1.571
            tandem=bpy.data.objects.new(part_.key+' / starboard',None)
            folder.objects.link(tandem);tandem.location=root.location+Y*3.142
            for child in part_.objects:
                copy=child.copy();folder.objects.link(copy);copy.parent=tandem
        if part_.key=='ZArm':
            for i,(x,y) in enumerate([(2.943,1.993),(-.723,2.021),(-2.929,2.015)]):
                for j in [-1,1]:
                    for k in [-1,1]:
                        unit=root if i==0 and j==k==-1 else bpy.data.objects.new('ZArm / link',None)
                        if unit!=root:
                            folder.objects.link(unit)
                            for child in part_.objects:
                                copy=child.copy();folder.objects.link(copy);copy.parent=unit
                        pt=V((x+.44*k,1.099*j,1.244))
                        delta=V((x+.218*k,(y-.351)*j,.76))-pt
                        unit.location=pt+offset
                        unit.rotation_euler=delta.to_track_quat('X','Z').to_euler()
                        unit.scale.x=delta.length
        Occlusion.finish(part_.key,payload,faces)
        stats['vertices']=len(verts);stats['triangles']=len(faces)//3;stats['objects']=len(part_.objects)
        records.append(stats)
        assert len(part_.key)<32 and len(faces)
        stream+=struct.pack('<32s3fII',part_.key.encode(),*part_.pivot,len(verts),len(faces))+payload
        import array
        stream+=array.array('I',faces).tobytes()
        print('BAKED',part_.key,len(faces)//3,len(verts),flush=True)
    blob.write_bytes(stream)
    blob.with_suffix('.json').write_text(json.dumps(records,indent=2)+'\n','utf8')
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.world=bpy.data.worlds.new('Observatory')
    scene.world.color=(.12,.15,.22)
    scene.render.engine='CYCLES'
    scene.cycles.samples=24
    blend.parent.mkdir(exist_ok=True,parents=True)
    bpy.context.preferences.filepaths.save_version=0
    # A factory workspace can still remember the OS documents directory.
    # Normalise inactive File Browser spaces as well as the active workspace.
    for screen in bpy.data.screens:
        for area in screen.areas:
            for space in area.spaces:
                if space.type=='FILE_BROWSER' and space.params:
                    space.params.directory=b'//'
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True,relative_remap=False)
    print('MERIDIAN_YARD',len(records),'assemblies',sum(t['triangles'] for t in records),len(stream))
