"""A flight model of the survey quadrotor. Static skiffs stay in the archive and hangar."""
# SPDX-License-Identifier: MIT
import bpy
from math import sin, cos, tau
from mathutils import Vector
from pathlib import Path
import struct

here=Path(__file__).resolve().parent
airframe=here.parent/'Skiff.py'
# Share the deck's dimensions and materials. Do not overwrite its static mesh.
env={'__file__':str(airframe)}
prefix,sep,_=airframe.read_text('utf-8-sig').partition('deps=bpy.context.evaluated_depsgraph_get()')
assert sep
exec(compile(prefix,str(airframe),'exec'),env)
box,ring,axle,slots,add=[env[k] for k in ('box','ring','axle','slots','add')]
scene=bpy.context.scene
for part in list(scene.objects):
    if part.name.startswith('Blade'):
        bpy.data.objects.remove(part,do_unlink=True)

# Ribbed titanium battery straps, latches, belly sensor and two GNSS patches.
for sign in (-1,1):
    box('Latch',(-3+sign*8.3,0,12.54),(1.43,17.74,.52),0,.16)
    for y in (-7.3,7.3):
        axle((-3+sign*8.3,y,12.83),.39,.32,1,'Z')
    box('Antenna',(sign*20.4,1.,10.77),(7.6,8.31,1.58),1,.58)
    box('Antenna insulator',(sign*20.4,1.,11.56),(5.,4.1,.3),2,.14)
    for j in range(4):
        box('Link',(-7+j*2.87,sign*12.23,5.),(1.91,.71,.69),7 if j<3 else 0,.17)
    box('Runner',(-.7,sign*13.07,-16.1),(43,2,.91),6,.26)
    for fore in (-1,1):
        x=fore*27
        y=sign*34
        for a in (0,tau/3,2*tau/3):
            box('Stator',(x+10.12*cos(a),y+10.12*sin(a),-.65),
                (14.26,1.21,.91),0,.31,(0,0,a))
        ring((x,y,1.32),16.86,.39,2)
        for k in range(8):
            a=tau*k/8
            box('Duct clip',(x+19.14*cos(a),y+19.14*sin(a),3.77),
                (1.78,1.11,.78),6,.18,(0,0,a))
for j in (-1,1):
    axle((30.36,8*j,-.41),2.14,1.,6,'X')
    axle((30.93,8*j,-.41),1.19,.4,2,'X')
box('Rangefinder',(27.,0.,6.79),(2.9,11,2.3),6,.55)
box('Rangefinder window',(28.51,0.,6.79),(.42,7.2,1.31),2,.18)
hull=list(scene.objects)
rotors=[]

# A tapered, twisted blade. Tail and nose rotate in opposite directions along
# each side. The in-game instance mirrors the local Y axis for the other pitch.
for fore,side in ((-1,-1),(-1,1),(1,-1),(1,1)):
    pitch=fore*side
    pivot=bpy.data.objects.new('Motor %d'%(len(rotors)+1),None)
    pivot.empty_display_type='PLAIN_AXES'
    pivot.empty_display_size=4
    bpy.context.collection.objects.link(pivot)
    pivot.location=(fore*27.,side*34.,3.)
    start=set(scene.objects)
    for i in range(3):
        angle=i*tau/3
        for span,mat in ((range(0,10),1),(range(9,12),3)):
            verts=[]
            for j in span:
                t=j/11.
                r=3.2+t*12.9
                chord=(1.12+1.18*sin(2.31*t))*(1.-.59*t**5)
                skew=-1.57*t*t
                for edge,face in ((-1,-1),(1,-1),(1,1),(-1,1)):
                    v=edge*chord
                    a=skew+v
                    z=.13*r/18.+v*(.41-.28*t)+face*.176
                    verts.append((r*cos(angle)-a*sin(angle),pitch*(r*sin(angle)+a*cos(angle)),z))
            quads=[]
            for j in range(len(span)-1):
                for k in range(4):
                    b=4*j+k
                    c=4*j+(k+1)%4
                    quads.append((b,c,c+4,b+4))
            if span.start==0:
                quads.append((3,2,1,0))
            if span.stop==12:
                a=len(verts)-4
                quads.append((a,a+1,a+2,a+3))
            if pitch<0:
                quads=[q[::-1] for q in quads]
            add('Twisted impeller' if mat==1 else 'Painted tip',verts,quads,mat)
    axle((0,0,2.72),3.51,1.33,0,'Z')
    axle((0,0,3.58),1.63,.63,3,'Z')
    ring((0,0,3.25),2.72,.26,1)
    blades=sorted(set(scene.objects)-start,key=lambda o:o.name)
    for ob in blades:
        ob.parent=pivot
    rotors.append((pivot,blades,pitch))

folder=here.parents[1]/'Content/Geometry'
def write(name,objects,origin=Vector((0,0,0))):
    deps=bpy.context.evaluated_depsgraph_get()
    with (folder/(name+'.meshbin')).open('wb') as out:
        for obj in objects:
            evaluated=obj.evaluated_get(deps)
            mesh=evaluated.to_mesh()
            mesh.calc_loop_triangles()
            for tri in mesh.loop_triangles:
                data=[slots.index(obj.data.materials[0])]
                for idx in reversed(tri.vertices):
                    data.extend((evaluated.matrix_world@mesh.vertices[idx].co)-origin)
                out.write(struct.pack('<I9f',*data))
            evaluated.to_mesh_clear()
        print('AIRFRAME',name,out.tell()//40)
write('SiteSurveyor',hull)
write('SiteImpeller',rotors[0][1],rotors[0][0].location)
scene.render.fps=60
scene.frame_start=1
scene.frame_end=240
for j,(motor,_,pitch) in enumerate(rotors):
    for f in (1,241):
        motor.rotation_euler.z=pitch*(.33*j+tau*23*(f-1)/240.)
        motor.keyframe_insert(data_path='rotation_euler',index=2,frame=f)
    for layer in motor.animation_data.action.layers:
        for strip in layer.strips:
            for channel in strip.channelbags:
                for curve in channel.fcurves:
                    for pt in curve.keyframe_points:
                        pt.interpolation='LINEAR'
scene.frame_set(1)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(here/'Surveyor.blend'))
print('PRISM_FLIGHT_RIG_OK')
