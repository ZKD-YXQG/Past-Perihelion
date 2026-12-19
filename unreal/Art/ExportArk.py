"""Run in Blender on Asteria.blend. Apply modifiers before export."""
import pathlib,bpy,struct
from mathutils import Matrix,Vector
path=pathlib.Path(bpy.data.filepath).parents[1]/'Content'/'Geometry'
basis=bpy.context.scene['hull_basis']
inv=Matrix([basis[0:3],basis[3:6],basis[6:9]]).inverted()
axis=Vector(bpy.context.scene['vessel_axis_cm'])
for output,kinds in [('ArkFlight',('common','deck','flight','whole')),('ArkGround',('common','deck','wreck','breach','rubble'))]:
    objects=[ob for k in kinds for ob in bpy.data.collections[k].objects if ob.type=='MESH' and not ob.name.startswith('04 outboard')]
    lo,hi=1e8,-1e8
    with (path/(output+'.meshbin')).open('wb') as h:
        for ob in objects:
            mesh=ob.data;mesh.calc_loop_triangles()
            pts=[ob.matrix_world@v.co for v in mesh.vertices]
            if output=='ArkFlight':pts=[inv@(p-axis) for p in pts]
            lo=min(lo,min(p.x for p in pts));hi=max(hi,max(p.x for p in pts))
            for tri in mesh.loop_triangles:
                slot=mesh.materials[tri.material_index]['slot']
                a,b,c=tri.vertices
                h.write(struct.pack('<I9f',slot,*pts[c],*pts[b],*pts[a]))
        print('ARK',output,len(objects),h.tell()//40,round((hi-lo)/100.,1),'m',axis)
