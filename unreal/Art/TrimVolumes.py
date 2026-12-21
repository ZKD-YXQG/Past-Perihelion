"""Cut the pressurised transfer tube and the machinery hall out of existing
exterior chunks in Asteria local coordinates. The visible double hull remains.
Clipping is polygonal so the seam and collision agree. Called from Ark.py.
"""
def section(face,axis,height,side):
    inside=[];outside=[]
    for a,b in zip(face,face[1:]+face[:1]):
        u=(a[axis]-height)*side;v=(b[axis]-height)*side
        (inside if u>=0 else outside).append(a)
        if (u>0 and v<0) or (u<0 and v>0):
            p=a.lerp(b,u/(u-v));p[axis]=height
            inside.append(p);outside.append(p)
        elif u==0:outside.append(a)
    return inside,outside
def cut_face(poly,lo,hi):
    for i in range(3):
        if max(v[i] for v in poly)<=lo[i] or min(v[i] for v in poly)>=hi[i]:
            yield poly
            return
    for i in range(3):
        for ht,s in ((lo[i],1),(hi[i],-1)):
            poly,off=section(poly,i,ht,s)
            if len(off)>=3:yield off
            if len(poly)<3:return
def trim(st,group,lo,hi):
    vs,fs,ms=group
    shift=V() if st in ('deck','whole','breach') else deckOrigin
    lo,hi=V(lo)+shift,V(hi)+shift
    new=[];ids=[]
    for face,m in zip(fs,ms):
        poly=[vs[i] for i in face]
        for part in cut_face(poly,lo,hi):
            if poly is part:
                new.append(face);ids.append(m);continue
            # Reject degenerate slivers and retain the original face winding.
            if (part[1]-part[0]).cross(part[2]-part[0]).length<.025:continue
            start=len(vs)
            vs.extend(part)
            new.append(tuple(range(start,len(vs))));ids.append(m)
    group[1]=new;group[2]=ids
for (st,label),group in groups.items():
    if st=='rubble':continue
    trim(st,group,(648,332,-16),(948,1395,316))
    trim(st,group,(-2920,1199,-29),(1348,2596,547))
    # 07 service ward to starboard of the reunion chamber.
    trim(st,group,(1975,89,-46),(2315,1085,336))
    trim(st,group,(1383,949,-66),(4355,2972,542))
