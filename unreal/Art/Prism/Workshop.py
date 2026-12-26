"""Shared fabrication bench for Eos + companion compartments."""
import bpy,math,struct,random,warnings
from pathlib import Path
from math import tau,pi,cos,sin,sqrt
from mathutils import Vector as V,Matrix as M,Euler
warnings.filterwarnings('ignore',category=DeprecationWarning)
root=Path(__file__).resolve().parents[2];rng=random.Random(702)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.scale_length=.01
def ob(label,data,parent=None):
    o=bpy.data.objects.new(label,data);scene.collection.objects.link(o)
    if parent:o.parent=parent
    return o
exec(compile((root/'Art/Prologue/Machinery.py').read_bytes(),'Machinery.py','exec'))
mats=[]
for i,(name,c) in enumerate([('Manganese',(.111,.138,.143)),('Enamel',(.828,.817,.763)),('Polymer',(.073,.139,.126)),
 ('Safety primer',(.846,.26,.03)),('Red',(1.,.05,.01)),('Ice',(.76,.85,.91)),('Carbide',(.037,.038,.044)),
 ('Arc',(.27,.84,1.)),('Steel',(.433,.464,.536)),('Oxide',(.313,.046,.007)),('Warm',(1.,.491,.132)),('PV',(.031,.066,.106))]):
    m=bpy.data.materials.new(name);m.diffuse_color=(*c,1);m.use_nodes=True
    p=m.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=(*c,1)
    p.inputs['Metallic'].default_value=.7 if i in (0,2,8,11) else .2
    p.inputs['Roughness'].default_value=.31 if i!=11 else .15
    if i in (4,7,10):p.inputs['Emission Color'].default_value=(*c,1);p.inputs['Emission Strength'].default_value=4
    mats.append(m)
fe,iv,blue,amber,red,frost,black,lit,inox,ox,warm,pv=mats
def write(g,label,k,edge=0,at=None):
    o=g.put(label)
    if edge:
        q=o.modifiers.new("Wear radius","BEVEL")
        q.width=edge;q.segments=2;q.harden_normals=True;q.limit_method='ANGLE';q.angle_limit=.73
        q.use_clamp_overlap=False
        bpy.context.view_layer.objects.active=o
        bpy.ops.object.modifier_apply(modifier=q.name)
    data=o.data;data.calc_loop_triangles()
    with (root/'Content/Geometry'/('Site'+label+'.meshbin')).open('wb') as h:
        for tri in data.loop_triangles:
            if tri.area<1.e-4:continue
            slot=mats.index(data.materials[tri.material_index])
            a,b,c=[data.vertices[i].co for i in tri.vertices]
            h.write(struct.pack('<I9f',slot,*c,*b,*a))
        print(label,h.tell()//40)
    o.location=at if at else (2550*(k%5),2410*(k//5),0)
    return o
