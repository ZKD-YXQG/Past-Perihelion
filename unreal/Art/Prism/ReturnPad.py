"""The room behind the electrochromic shutter after the occupant leaves.

The reference is the same set of head supports and thermal pads used by the
flight recorder. No passenger, texture plate or private scene is imported.
Run with Blender. The editable assembly is in metres. Output uses UE cm.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import textwrap
import numpy as np
exec(compile(Path(__file__).with_name('Workshop.py').read_bytes(),'Workshop.py','exec'))
scene.unit_settings.scale_length=1.
s=scene
kit=(root/'Art/Prologue/CabinKit.py').read_text('utf-8-sig')
exec(compile(kit[kit.index('def pill8'):kit.index('def loops8')],'CabinKit.py','exec'))
exec(compile(kit[kit.index('def radiused8'):kit.index('opal=powder8')],'CabinKit.py','exec'))
cradle=ob('07  /  Isolation tub',None)
cradle.location=(-.072,0,1.431)
cradle.rotation_euler=(0,.344,0)
names=['Returned']
who=0
wick=canvas=bone=frost
bronze=steel=inox
duck=spruce=blue
opal=iv
dim=seal=graphite=black
cove=chassis=fe
copper=ox
def material(*args):return warm
medical=(root/'Art/Prologue/Medical.py').read_text('utf-8-sig')
# Do not put a live patient behind the monitor of an empty berth.
source=medical[medical.index("    sphere('Neck support'"):medical.index('        # The back of the visor')]
source+=medical[medical.index('    pill8(a,(-.598'):medical.index('    label((-.624')]
exec(compile(textwrap.dedent(source),'Medical.py','exec'))
# Side supports and the hanging woven tails of the disconnected chest lock.
recovery=Parts()
for sign in (-1,1):
    y=sign*.134
    pts8=radiused8([(-.334,y,.103),(-.322,y*1.18,.179),(-.295,y*1.30,.21),
                    (-.24,y*1.56,.297),(-.183,y*1.6,.33)],1)
    for start,stop in zip(pts8,pts8[1:]):
        recovery.rod(start,stop,.027,amber,thick=.007)
    for z in (.144,.152,.16):
        recovery.box((-.351,y,z),(.01,.049,.004),black,(.18*sign,.17,0))
    pill8(recovery,(-.35,y,.183),(.022,.062,.049),.008,inox,0)
    pill8(recovery,(-.365,y,.183),(.011,.043,.033),.006,blue,0)
    for z in (.761,.774,.787,.8):
        recovery.rod((-.156,.19*sign,z),(-.163,.191*sign,z),.0047,warm if z<.77 else fe,9)
    pill8(recovery,(-.147,.19*sign,.781),(.022,.027,.074),.008,fe,0)
    recovery.cable([(-.136,.193*sign,.774),(-.019,.225*sign,.79),(.014,.247*sign,.62)],.008,black)
# The liner arcs down behind the shoulders to the lower sleeping bag.
for k in range(10):
    z=.345-.032*k
    pill8(recovery,(.028-.0021*k,0,z),(.109,.39+.0078*k,.031),.013,
          fe if k in (1,7) else blue,0,5)
for k in range(7):
    z=.443+.03*k
    pill8(recovery,(-.027,0,z),(.023,.156+.017*cos(k*.781),.016),.006,iv,0)
recovery.put('Disconnected harness • emergency buckle',cradle,.0009,2)
# Export the unrounded fastener profiles in native order. Bevels are visible
# in the authoring file. Match the handedness of the original SiteCradle.
for obj in scene.objects:
    for modifier in obj.modifiers:modifier.show_viewport=False
bpy.context.view_layer.update()
deps=bpy.context.evaluated_depsgraph_get()
out=root/'Content/Geometry/SiteRecline.meshbin'
with out.open('wb') as target:
    for obj in sorted(scene.objects,key=lambda o:o.name):
        if obj.type not in ('MESH','CURVE'):continue
        ev=obj.evaluated_get(deps)
        mesh8=ev.to_mesh()
        mesh8.calc_loop_triangles()
        points=[V((100*x,-100*y,100*z)) for x,y,z in (ev.matrix_world@v.co for v in mesh8.vertices)]
        ids8=[mats.index(m.original) for m in mesh8.materials]
        for tri in mesh8.loop_triangles:
            a,b,c=[points[i] for i in tri.vertices]
            if (b-a).cross(c-a).length<.00014:continue
            target.write(struct.pack('<I9f',ids8[tri.material_index],*a,*b,*c))
        ev.to_mesh_clear()
    print('RETURN_LINER',len(scene.objects),target.tell()//40,'triangles')
for obj in scene.objects:
    for md in obj.modifiers:md.show_viewport=True
scene.name='07  /  Post-revival inspection'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Prism/ReturnPad.blend'),compress=True)
