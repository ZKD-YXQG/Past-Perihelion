"""Export each named asset in Expedition.blend, ignoring its array location."""
import bpy,struct,pathlib
folder=pathlib.Path(bpy.data.filepath).parents[1]/'Content/Geometry'
for ob in bpy.context.scene.objects:
    if ob.type!='MESH' or not ob.name.startswith('Site'):continue
    me=ob.data;me.calc_loop_triangles()
    with (folder/(ob.name+'.meshbin')).open('wb') as h:
        pts=[v.co for v in me.vertices]
        for t in me.loop_triangles:
            a,b,c=t.vertices
            h.write(struct.pack('<I9f',me.materials[t.material_index]['slot'],*pts[c],*pts[b],*pts[a]))
        print(ob.name,h.tell()//40)
