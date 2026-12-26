"""Export an edited WatchSuit.blend in bind pose. Retain the custom joint and slot indices."""
import bpy,struct,pathlib
if 'root' not in globals():root=pathlib.Path(bpy.data.filepath).parents[1]
scene=bpy.context.scene
skeleton=bpy.data.armatures.get('Pressure rig')
mode=skeleton.pose_position;skeleton.pose_position='REST';bpy.context.view_layer.update()
which=globals().get('kit_id',0)
pieces=[o for o in scene.objects if o.type=='MESH' and 'joint' in o and o.get('kit',0)==which]
leaf='Watch.rig' if which==0 else f'Kit{which}.rig'
bones=[skeleton.bones[n] for n in ['Pelvis','Spine','Helmet','Thigh.L','Calf.L','Boot.L','Thigh.R','Calf.R','Boot.R','Upper.L','Lower.L','Hand.L','Upper.R','Lower.R','Hand.R']]
deps=bpy.context.evaluated_depsgraph_get()
count=0;total=0
with (root/'Content/Geometry'/leaf).open('wb') as f:
    f.write(b'WTC4')
    for bone in bones:f.write(struct.pack('<3f',*bone.head_local))
    for obj in pieces:
        j=obj['joint'];base=bones[j].head_local
        ob0=obj.evaluated_get(deps);me=ob0.to_mesh();me.calc_loop_triangles()
        pts=[ob0.matrix_world@v.co-base for v in me.vertices]
        index=[m['slot'] for m in me.materials];ls=me.corner_normals
        rot=ob0.matrix_world.to_3x3().inverted_safe().transposed()
        for tri in me.loop_triangles:
            if tri.area<.00001:continue
            data=[j,index[tri.material_index]]
            for v,l in zip(reversed(tri.vertices),reversed(tri.loops)):
                n=(rot@ls[l].vector).normalized()
                data.extend(pts[v]);data.extend(round(a*127) for a in n)
            f.write(struct.pack('<BB3f3b3f3b3f3b',*data));total+=1
        count+=1;ob0.to_mesh_clear()
    print('WATCH_EXPORT',len(bones),count,total,f.tell(),flush=True)
skeleton.pose_position=mode
