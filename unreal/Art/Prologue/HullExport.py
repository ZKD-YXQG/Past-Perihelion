"""Bevel-free flight and impact hardware in their actual Unreal bases.
The thin details deliberately stay outside all playable pressure volumes."""
bpy.context.view_layer.update()
def trim7(damaged):
    Q=M.Rotation(rad(7.5),3,'Y')@M.Rotation(rad(10.5),3,'X')
    T=V((1221,-500,320))-Q@V((1221,-370,0))-Q@V((0,-4540,190))
    file=root/'Content/Geometry'/('SiteScars.meshbin' if damaged else 'SiteTrim.meshbin')
    with file.open('wb') as out:
        for item in ship.children_recursive:
            if item.type!='MESH' or not item.name.startswith(('Yawing','Instrument feed','Ka antenna','Ranging antenna','Magnetic compression','Rescue numbers','Bell • struts','K12 • ')):continue
            data=item.data;data.calc_loop_triangles()
            coords=[item.matrix_world@v.co*100. for v in data.vertices]
            if damaged:coords=[T+Q@p for p in coords]
            ids=[F.index(m) if m in F else (6 if damaged else 7) for m in data.materials]
            for triangle in data.loop_triangles:
                if triangle.area<.000011:continue
                k=ids[triangle.material_index]
                if damaged and k in (4,7,10):k=6 if k==7 or 'antenna' not in item.name else 4
                a,b,c=triangle.vertices
                out.write(struct.pack('<I9f',k,*coords[c],*coords[b],*coords[a]))
        print('OUTRIGGER',file.name,out.tell()//40,flush=True)
trim7(False);trim7(True)
