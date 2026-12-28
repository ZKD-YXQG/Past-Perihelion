"""Bake the visible service cover, punctures, debris and pressure ridges for UE.
Run after Ark.py and ContactTrace.py. Reads no private plates or animation data.
Each mesh uses the same unmodified authoring routines as the flight recorder.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import sys, json, struct
import bpy
import numpy as np
from mathutils import Vector as V, Matrix as M

root=Path(__file__).resolve().parents[2]
base=root/'Content/Geometry'
ref=root/'Art/Prologue/Camera.py'
env={'__file__':str(ref)}
bed=root/'Saved/Kepler/Bed'
bed.mkdir(parents=True,exist_ok=True)
inspect='--proof' in sys.argv
sys.argv=['blender','--','hush','1920','8','catalogue']
exec(compile(ref.read_bytes().split(b'\nscene()\n')[0],str(ref),'exec'),env)
env['scene']()
def simple(label,tint,metal,rough,*args):return env['material'](label,tint,metal,rough)
env.update(alloy=simple,KEPLER_GEOMETRY_ONLY=True)
for library in ('Machinery','Descent','SiteDatum','Vent','Inertia','Breakup'):
    env['load'](library)
anchor=env['axis']('Drive module')
source,palette=env['ark'](anchor)
env['refit'](anchor,palette,False,False)
s=env['s']
def bake(name,objects,assign,pose=None,relative=False):
    # The game's surface includes small wind drifts and level paths for the
    # player. Store height relative to the contact surface at the exact XY.
    bpy.context.view_layer.update()
    count=0
    dest=(bed if inspect or name=='Shear' else base)/('Site'+name+'.meshbin')
    data=bytearray()
    for ob in sorted(objects,key=lambda o:o.name):
        if ob.type!='MESH':continue
        m=ob.data
        m.calc_loop_triangles()
        transform=ob.matrix_world if pose is None else pose@ob.matrix_world
        xyz=np.array([tuple(transform@v.co) for v in m.vertices],dtype=np.float64)
        if relative:
            xyz[:,2]-=env['ground'](xyz[:,0],xyz[:,1])
        xyz*=100.
        ids=[assign(slot) for slot in m.materials]
        for tri in m.loop_triangles:
            if tri.area<.000002:continue
            a,b,c=tri.vertices
            data.extend(struct.pack('<I9f',ids[tri.material_index],*xyz[c],*xyz[b],*xyz[a]))
        count+=1
    assert count>2 and len(data)>30000,(name,count,len(data))
    dest.write_bytes(data)
    print('KEPLER',name,count,len(data)//40,'triangles',flush=True)

def pump(broken):
    phase='strikeice' if broken else 'graze'
    parent=env['axis']('Case / '+phase)
    env['driveBay7'](parent,palette,phase)
    if broken:env['port7'](anchor,palette)
    def surface(mat):
        if mat in palette:return palette.index(mat)
        return {'Feed channels':6 if broken else 7,'Injector copper':9,
                'Hot lip':9,'Exposed lining':9,'Ablated nickel':6,
                'Sintered carbon':6}[mat.name.split('.')[0]]
    items=list(parent.children_recursive)
    if broken:
        marks=[v for v in anchor.children if v.name.startswith('Impact gouge')]
        assert len(marks)==7
        items.extend(marks)
        Q=M.Rotation(env['rad'](7.5),3,'Y')@M.Rotation(env['rad'](10.5),3,'X')
        T=V((12.21,-5.,3.2))-Q@V((12.21,-49.1,1.9))
        bake('GroundBreach',items,surface,M.Translation(T)@Q.to_4x4())
    else:
        # The opaque plate completely covers the pump interior before the
        # impact. Keep the side frame where its exposed pipe clips are visible.
        assert len([o for o in items if o.name.startswith('Lock quadrant')])==18
    bake('PumpBreach' if broken else 'PumpFace',items,surface)
if not inspect:
    pump(False)
    pump(True)

env['survey']=json.loads((root/'Saved/Reel/KeplerContact.json').read_text(encoding='utf-8'))
frost=env['material']('Fractured rime',(.57,.753,.836),.048,.331)
slate=env['material']('Glacial till',(.096,.124,.138),.11,.585)
env['shards']=[env['stone']('Spindrift',frost if k%4 else slate,k,2 if k<12 else 3) for k in range(17)]
env['load']('IceBreak')
env['load']('IceScar')
def layer(mat):
    return {'Frozen silt':0,'Water line':2,'Clear lip':11,'White face':5,
            'Fractured rime':5,'Glacial till':0,'Rime cap':5,'Blue fracture • shadow':6,
            'Conchoidal ice':11}[mat.name.split('.')[0]]

chunks=[ob for ob in s.objects if ob.name.startswith(('Basal slab','Lateral ejecta','Overthrust / tilted slab'))]
assert len(chunks)==1058,len(chunks)
# The 817 splinters use the same ballistic poses as the film. Retain those
# visible at the strategy camera scale. Do not fill the emergency ramp.
def retained(o):
    if o.name.startswith('Lateral ejecta') and o.scale.x<1.15:return False
    x,y=o.location.xy
    if abs(x-12.21)<15 and -36.<y<8.:return False
    if -21.<x<32. and abs(y)<14.:return False
    if abs(x)<12 and abs(y)<26.:return False
    return True
blocks=list(filter(retained,chunks))
lines=[o for o in s.objects if o.name.startswith('Glacial stress / shear')]
# Parallax above a distant digital negative is useful for a flying camera.
# In a ground-level inspection it would leave flat strips above the boots.
# Keep the solid blocks. Project shear profiles into the terrain instead.
bake('Icefall',blocks,layer,relative=True)
bake('Shear',lines,layer,relative=True)
print('SITE_ASSEMBLED',len(blocks),'solid fragments',len(lines),'shear segments',flush=True)
