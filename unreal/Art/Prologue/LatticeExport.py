"""PPX7 · material and three pairs of float positions (cm) with signed 8-bit normals.
Use: blender --background --factory-startup --disable-autoexec -P Camera.py -- cathedral 960 4 manifest
The basis is +Z up. Windings are reversed at the Unreal boundary."""
def export7(master,path,swatches,detail=False):
    from struct import pack
    deps=bpy.context.evaluated_depsgraph_get()
    inv=master.matrix_world.inverted()
    count=0
    with path.open('wb') as dst:
        dst.write(pack('<4sI',b'PPX7',0))
        for item in master.children_recursive:
            if item.type!='MESH':continue
            local=inv@item.matrix_world
            norm=local.to_3x3().inverted_safe().transposed()
            if detail:
                obj=item.evaluated_get(deps)
                data=obj.to_mesh()
            else:data=item.data
            data.calc_loop_triangles()
            pts=[tuple(local@p.co*100.) for p in data.vertices]
            ns=data.corner_normals
            slots=[swatches.index(m) if m in swatches else 0 for m in data.materials]
            for tri in data.loop_triangles:
                if tri.area<1.e-11:continue
                triplet=[slots[tri.material_index]]
                for v,k in zip(reversed(tri.vertices),reversed(tri.loops)):
                    triplet.extend(pts[v])
                    triplet.extend(round(127*x) for x in (norm@ns[k].vector).normalized())
                dst.write(pack('<B3f3b3f3b3f3b',*triplet));count+=1
            if detail:obj.to_mesh_clear()
        dst.seek(4);dst.write(pack('<I',count))
    assert path.stat().st_size==8+46*count and count>0
    print('PPX7',path.name,count,flush=True)
s.frame_set(1);bpy.context.view_layer.update()
for anchor in [base,walk,door,heartbeat,monolith,who,avatar,chair,halo]:
    export7(anchor,root/'Content/Geometry'/('Prism'+anchor['PPiece']+'.pmesh'),PAL,False)
