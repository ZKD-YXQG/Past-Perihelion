"""Audit view clearance, optical path, moving cradles and tug travel in a shot master."""
# SPDX-License-Identifier: MIT
import bpy,math
from mathutils import Vector
from mathutils.bvhtree import BVHTree
scene=bpy.context.scene
assert scene.frame_end==1050 and scene.render.fps==60
root=bpy.data.objects['Kepler • induction slipway']
buds=[o for o in scene.objects if o.name.startswith('Rescue') and o.type=='EMPTY' and not o.parent]
assert len(buds)==2,[o.name for o in buds]
scene.frame_set(350)
def frameParts(ob,children,rotation=True):
    pts=[];tris=[]
    inv=ob.matrix_world.inverted() if ob else None
    for piece in children:
        if piece.type!='MESH' or piece.hide_render:continue
        m=inv@piece.matrix_world if ob else piece.matrix_world
        p=piece.data
        p.calc_loop_triangles()
        idx=len(pts)
        tris.extend([tuple(idx+v for v in t.vertices) for t in p.loop_triangles])
        pts.extend([m@v.co for v in p.vertices])
    return pts,tris
meshes=[a for a in root.children_recursive if a.type=='MESH' and not a.hide_render]
cloud,facets=frameParts(None,meshes)
limits=BVHTree.FromPolygons(cloud,facets,all_triangles=True)
print('YARD',len(meshes),len(cloud),len(facets),flush=True)
skiffs=[frameParts(b,b.children) for b in buds]
assert all(tris for pts,tris in skiffs)
dist=10000;bad=[]
for f in range(301,500):
    scene.frame_set(f)
    for j,b in enumerate(buds):
        pts,tris=skiffs[j]
        pos=b.matrix_world.translation
        hit=limits.find_nearest(pos)
        if hit and hit[0] is not None:
            dist=min(dist,hit[3])
            if hit[3]<24.:
                tug=BVHTree.FromPolygons([b.matrix_world@v for v in pts],tris,all_triangles=True)
                overlap=tug.overlap(limits)
                if overlap:bad.append((j,f,len(overlap)))
print('CART_CHECK',round(dist,4),'overlaps',len(bad),bad[:5],bad[-5:],flush=True)
# The camera must not cross a truss in the charge test or in the fly-by.
near=1.e4
for a,b in [(1,130),(141,289),(301,499),(511,1050)]:
    for f in range(a+1,b,13):
        scene.frame_set(f)
        graph=bpy.context.evaluated_depsgraph_get()
        camera=scene.camera
        pos=camera.matrix_world.translation
        for x in [-.35,0.,.35]:
            ray=camera.matrix_world.to_3x3()@Vector((x,0,-1))
            test=scene.ray_cast(graph,pos,ray.normalized(),distance=8.)
            if test[0]:near=min(near,(test[1]-pos).length)
print('LENS_CHECK nearest',round(near,3),flush=True)
assert near>1.35 and not bad
print('CAMERA_PASS',flush=True)
