"""Verify the exported assembly and independent Blender data blocks. No writes."""
# SPDX-License-Identifier: MIT
import bpy, json, sys
from pathlib import Path

src=Path(sys.argv[sys.argv.index('--')+1])
manifest=json.loads(src.read_text('utf8'))
assert len(manifest)==108
assert not bpy.data.libraries and not bpy.data.texts
for item in manifest:
    obj=bpy.data.objects.get(item['part'])
    assert obj and obj.type=='EMPTY' and obj.name in bpy.context.scene.objects,item['part']
    assert len(obj.children)==item['objects'],obj.name
    for child in obj.children:
        mesh=child.data
        assert child.type=='MESH' and mesh.polygons and len(mesh.materials),child.name
        assert not mesh.validate(verbose=False,clean_customdata=False),child.name
for label in ('Wheel0','Wheel1'):
    for i in (2,3):
        axle=bpy.data.objects[label+' / axle '+str(i)]
        assert len(axle.children)==len(bpy.data.objects[label].children)
print('BLEND_INSPECTED',len(bpy.data.objects),'objects',len(bpy.data.meshes),'meshes',len(bpy.data.materials),'materials')
