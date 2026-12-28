"""Check the evaluated dock, including bevels and parent transforms, without rendering."""
# SPDX-License-Identifier: MIT
import bpy
import numpy as np
from mathutils.bvhtree import BVHTree


def evaluated_faces(item, dg):
    obj = item.evaluated_get(dg)
    data = obj.data
    assert all(m.show_viewport==m.show_render for m in item.modifiers)
    xyz = np.empty((len(data.vertices), 3),'f')
    data.vertices.foreach_get('co', xyz.ravel())
    w = np.array(obj.matrix_world)
    xyz = xyz@w[:3,:3].T+w[:3, 3]
    ids = np.empty((len(data.loop_triangles), 3), np.int32)
    data.loop_triangles.foreach_get('vertices', ids.ravel())
    return xyz[ids]


def surface_tree(a):
    p = a.reshape(-1, 3)
    return BVHTree.FromPolygons(p, np.arange(len(p)).reshape(-1, 3), all_triangles=True)


def check_shoes(plate, body):
    # Move a shoe off and then into the keel. Eliminate coplanar tolerance
    # and check both the positive and the intentionally broken cases.
    top = plate[:,:, 2].max()
    low = plate.min(axis=(0, 1))
    high = plate.max(axis=(0, 1))
    delta = .001
    batch = []
    for tri in body:
        keep = ((tri.min(axis=1)<=high+delta)&(tri.max(axis=1)>=low-delta)).all(axis=1)
        if keep.any():
            batch.append(tri[keep])
    patch = surface_tree(np.concatenate(batch))
    for sign in (-1., 1.):
        points = plate[(plate[:,:, 1]*sign>0).all(axis=1)]
        near = points[abs(points[:,:, 2]-top).min(axis=1)<.05]
        assert len(near)
        a = len(surface_tree(points-[0., 0., delta]).overlap(patch))
        b = len(surface_tree(near+[0., 0., delta]).overlap(patch))
        assert a==0 and b>0, ('Contact at x, side, -1 and +1 mm', low[0], sign, a, b)


def check_clearance(scene, hardware, feet, stroke):
    # Every support moves rigidly with its module. Static geometry is
    # measured at the end stop in world coordinates including all parents.
    scene.frame_set(720)
    dg = bpy.context.evaluated_depsgraph_get()
    overall = []
    cars = []
    for group, shoes in zip(hardware, feet):
        parts = []
        pads = []
        for ob in group.children_recursive:
            assert ob.animation_data is None and not ob.constraints
            if ob.type != 'MESH':
                continue
            xyz = evaluated_faces(ob, dg)
            if ob.name.startswith('Keel restraint'):
                pads.append(xyz)
            else:
                parts.append(xyz)
                overall.extend([xyz.min(axis=(0, 1)), xyz.max(axis=(0, 1))])
        assert len(pads)==len(shoes)==2
        carriages = sorted(pads, key=lambda a:a[0, 0, 0])
        for pad, (x, z) in zip(carriages, shoes):
            assert abs(pad[:,:, 2].max()-z)<.00002 and abs(pad[:,:, 2].min()+58.5)<.00002
            assert abs((pad[:,:, 0].min()+pad[:,:, 0].max())*.5-x)<.00002
            assert abs(pad[:,:, 1]).max()<12.31
            assert abs(pad[:,:, 0]-x).max()<6.861
            check_shoes(pad, parts)
            cars.append(pad)
    # Translate the entire hull box through the maximum stroke in both
    # directions. Distances between this superset and per-triangle gantry
    # boxes bound the real clearance from below, even between film frames.
    lower = np.min(overall, axis=0)
    upper = np.max(overall, axis=0)
    lower[0]-=stroke[0]
    upper[0]+=stroke[1]
    distance = 1e9
    deck = []
    for item in bpy.data.collections['04  Slipway'].objects:
        assert item.animation_data is None and not item.constraints
        if item.type != 'MESH':
            continue
        xyz = evaluated_faces(item, dg)
        low, high = xyz.min(axis=1), xyz.max(axis=1)
        offset = np.maximum(np.maximum(low-upper, lower-high), 0.)
        distance = min(distance, np.linalg.norm(offset, axis=1).min())
        # Deck surface and traversing shoes can touch but cannot intersect.
        belt = xyz[(high[:, 2]>=-58.5001)&(low[:, 2]<-31.)&(low[:, 1]<12.31)&(high[:, 1]>-12.31)]
        assert not len(belt) or belt[:,:, 2].max()<=-58.49998
        tiles = xyz[(abs(xyz[:,:, 2]+58.5)<.00002).all(axis=1)]
        if len(tiles):
            deck.extend(tiles)
    assert distance>7.83 and len(deck)==4, (distance, len(deck))
    tracks = np.asarray(deck)
    for sign in (-1, 1):
        strip = tracks[(tracks[:,:, 1]*sign>0.).all(axis=1)][:,:,:2].copy()
        corners = np.unique(strip.reshape(-1, 2), axis=0)
        assert len(strip)==2 and len(corners)==4
        span = np.ptp(corners, axis=0)
        assert np.allclose(span, (726., 3.97))
        # The two triangles must meet on a diagonal across both axes.
        shared = np.array([v for v in strip[0] if (v==strip[1]).all(axis=1).any()])
        assert len(shared)==2 and np.allclose(np.ptp(shared, axis=0), span)
        for i, pad in enumerate(cars):
            bed = pad[(abs(pad[:,:, 2]+58.5)<.00002).all(axis=1)&(pad[:,:, 1]*sign>0.).all(axis=1)]
            a, b = bed.min(axis=(0, 1)), bed.max(axis=(0, 1))
            if i < 2:
                a[0] -= stroke[0]
            if i >= 4:
                b[0] += stroke[1]
            assert a[0]>strip[:,:, 0].min() and b[0]<strip[:,:, 0].max()
            assert a[1]<strip[:,:, 1].min() and b[1]>strip[:,:, 1].max()
    assert len(cars)==6
    print('CARRIAGES_OK', len(cars), 'bogies, 12 contacts, 2 tracks, gantry clearance >= %.3f m'
          % (np.floor(distance*1000)/1000))
