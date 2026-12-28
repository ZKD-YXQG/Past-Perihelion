"""Re-use the flight paint and cut the *actual* exterior around the habitable volume.
Triangle clipping preserves the outside skin, even on the original long solid pods."""
# SPDX-License-Identifier: MIT
import numpy as np
from pathlib import Path
def divide(surface,axis,level):
    vertices,slots=surface
    t=vertices[:,:,axis]
    lo,hi=t.min(1),t.max(1)
    left=hi<=level
    right=(lo>=level)&~left
    mid=~(left|right)
    seam=t[mid]
    crossing=vertices[mid]
    ids=slots[mid]
    def half(sign,good):
        out=[vertices[good]]
        mats=[slots[good]]
        # Rotate each face, preserving the winding. k inside gives k triangles.
        keep=(seam-level)*sign>=0
        for k in [1,2]:
            valid=keep.sum(1)==k
            if not valid.any():continue
            rows=crossing[valid].astype(np.float64)
            i=(keep[valid] if k==1 else ~keep[valid]).argmax(1)
            a,b,c=rows[np.arange(len(rows))[:,None],(i[:,None]+[0,1,2])%3].transpose(1,0,2)
            def meet(v):
                p=a+(v-a)*((level-a[:,axis])/(v[:,axis]-a[:,axis]))[:,None]
                p[:,axis]=level
                return p
            u,v=meet(b),meet(c)
            for piece in ([(a,u,v)] if k==1 else [(u,b,c),(u,c,v)]):
                f=np.stack(piece,1).astype('f')
                mask=(np.cross(f[:,1]-f[:,0],f[:,2]-f[:,0])**2).sum(1)>1.e-17
                out.append(f[mask]);mats.append(ids[valid][mask])
        return np.concatenate(out),np.concatenate(mats)
    return half(-1,left),half(1,right)

def combine(parts):
    return tuple(np.concatenate(sequence) for sequence in zip(*parts))

def carve(body,bounds):
    cuts=[]
    for j,(low,high) in enumerate(bounds):
        tail,body=divide(body,j,low)
        body,nose=divide(body,j,high)
        cuts.extend([tail,nose])
    return combine(cuts)

def section_skin(assets):
    master=combine(assets)
    # Hollow the pressure spine and the two real plant wells. Keep the lower
    # shoe and abrasion rails on the launch keel.
    master=carve(master,((-182.05,212.05),(-19.24,19.24),(-24.88,23.41)))
    master=carve(master,((-171.4,-122.48),(-42.16,42.16),(-16.68,16.68)))
    master=carve(master,((-122.48,88.2),(-36.24,36.24),(-11.68,11.68)))
    master=carve(master,((10.11,14.31),(-62.,-14.),(-.176,3.96)))
    master=carve(master,((154.3,177.7),(-55.,-14.),(-8.64,-.31)))
    # Free the supporting keel before lifting the two side jackets. The
    # pedestals below this piece stay in contact throughout the haul.
    low,roof=divide(master,2,-25.12)
    lower_p,lower=divide(low,1,-11.51)
    keel,lower_s=divide(lower,1,11.51)
    a,main=divide(keel,0,-182)
    main,b=divide(main,0,212)
    yield 'Backbone',0,0,main
    # Remove cuttings inside the clear internal volume by construction.
    for side,portion in zip((-1,1),divide(combine([a,b,lower_p,lower_s,roof]),1,0)):
        for i,stop in enumerate((-182.,-120.,-88.,-43.8,-5.83,38.1,99.7,154.,178.,212.,270.)):
            unit,portion=divide(portion,0,stop)
            if len(unit[0]):yield 'Flight skin',side,i,unit

def launch_skin(root,bpy,drives=None):
    # ExportArk concatenates these objects in collection order. Omit the
    # thirty fixed radiators so all forty-eight can be fitted by their roots.
    with bpy.data.libraries.load(str(root/'Art/Asteria.blend')) as (src,dst):
        dst.collections=[k for k in ('common','deck','flight','whole') if k in src.collections]
    geo=root/'Content/Geometry'
    vertices,slots=datum8(geo/'ArkFlight.meshbin')
    cursor=0;keep=np.ones(len(slots),bool)
    for bucket in dst.collections:
        for item in bucket.objects:
            if item.type!='MESH' or item.name.startswith('04 outboard'):continue
            size=len(item.data.loop_triangles)
            if item.name.startswith(('04 radiator cassettes','04 port manifolds')):
                keep[cursor:cursor+size]=False
            if drives is not None and item.name.startswith(('08 thrust chamber','19 vector')):
                ix=int(item.name.split()[3 if item.name.startswith('08') else 2][:2])-(0 if item.name.startswith('08') else 1)
                drives[ix].append((vertices[cursor:cursor+size],slots[cursor:cursor+size]))
                keep[cursor:cursor+size]=False
            cursor+=size
    assert cursor==len(slots),(cursor,len(slots))
    removed=len(slots)-keep.sum()
    unit=len(datum8(geo/'SiteSail.meshbin')[0])
    print('REMOVED FLIGHT VANES',removed,'expect',30*unit,flush=True)
    assert removed==unit*30+sum(len(e[1]) for group in drives or [] for e in group)
    for c in dst.collections:bpy.data.collections.remove(c)
    trim,ids=datum8(geo/'SiteTrim.meshbin')
    if drives is not None:
        from Propulsion import MAIN
        centres=trim.mean(axis=1)
        aft=centres[:,0]<-217.3
        co=centres[aft]
        nearest=np.argmin(np.array([((co[:,1]-d['at'][1])**2+(co[:,2]-d['at'][2])**2)/d['radius']**2 for d in MAIN]),axis=0)
        for i in range(6):
            drives[i].append((trim[aft][nearest==i],ids[aft][nearest==i]))
        trim,ids=trim[~aft],ids[~aft]
    return [(vertices[keep],slots[keep]),(trim,ids),datum8(geo/'SitePumpFace.meshbin')]
