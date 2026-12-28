"""Inside Asteria. Baked powder finish, quilted fabric, urethane and glass.
Lengths are metres. Fit the parts with their rounded sides facing the camera.
"""
def powder8(name,c,grain=115.,rough=.51,white=.0,metallic=.015):
    m=material(name,c,metallic,rough,coat=white)
    p=m.node_tree.nodes['Principled BSDF']
    p.inputs['Coat Roughness'].default_value=max(.251,rough-.033)
    n,link=graph(m)
    noise=n('TexNoise',{'Vector':n('TexCoord').outputs['Object'],'Scale':grain,'Detail':2.,'Roughness':.49})
    vector=n('Bump',{'Height':noise.outputs[0],'Distance':.000053,'Strength':.18})
    link(vector.outputs[0],p.inputs['Normal'])
    return m
def pill8(g,centre,size,r,m,axis=2,steps=9):
    # Parallel, filleted contours. No coplanar overlay on the visible face.
    z=axis;x=(z+1)%3;y=(z+2)%3
    w,h=[size[k]*.5 for k in (x,y)]
    r=min(r,w*.997,h*.997)
    pts=[]
    for dz in (-.5,.5):
        for j,(i,k) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
            for a in range(steps+1):
                phi=pi*.5*(j+a/steps)
                p=V(centre)
                p[x]+=(w-r)*i+r*cos(phi)
                p[y]+=(h-r)*k+r*sin(phi)
                p[z]+=dz*size[z]
                pts.append(p)
    n=len(pts)//2
    f=[tuple(reversed(range(n))),tuple(range(n,2*n))]
    f.extend((i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n))
    g.geo(pts,f,m)
def loops8(g,contours,mat,cap=True,reverse=False,open_sides=False):
    n=len(contours[0])
    m=len(contours)
    faces=[]
    for j in range(m-1):
        faces.extend((j*n+i,j*n+(i+1)%n,(j+1)*n+(i+1)%n,(j+1)*n+i) for i in range(n-1 if open_sides else n))
    if cap:faces.extend([tuple(reversed(range(n))),tuple(range(n*(m-1),m*n))])
    g.geo([p for contour in contours for p in contour],[q[::-1] if reverse else q for q in faces],mat)
def lum8(name,c,amount):
    m=material(name,c,.012,.457,amount)
    m.cycles.emission_sampling='NONE'
    return m
def evolve8(m,keys):
    p=m.node_tree.nodes['Principled BSDF']
    for t,rgb,value in keys:
        f=1.+(t-(13. if shot=='vault' else 0.))*fps
        for k in ('Emission Color','Base Color'):kv(p.inputs[k],'default_value',(*rgb,1),f)
        kv(p.inputs['Emission Strength'],'default_value',value,f)
def lettering8(p,text,height,m,parent):
    return font('Stencil '+text[:18],p,text,height,m,(pi/2,0,-pi/2),parent)
def radiused8(points,n=3):
    q=list(map(V,points))
    for _ in range(n):q=[q[0]]+[a.lerp(b,r) for a,b in zip(q,q[1:]) for r in (.25,.75)]+[q[-1]]
    return q

opal=powder8('Calcium composite',(.628,.666,.652),171.,.417,.091)
bone=powder8('Warm ivory / aramid',(.761,.745,.679),91.,.484,.061)
canvas=powder8('Woven PET seal',(.527,.503,.424),311.,.774)
duck=powder8('Carbon mesh / sea blue',(.019,.111,.128),176.,.594)
spruce=powder8('Signal / marine',(.046,.267,.251),130.,.461)
cove=powder8('Acoustic shield',(.048,.068,.081),119.,.624)
seal=material('Thermoplastic seal',(.014,.024,.029),.012,.697)
bronze=material('Anodised hinge',(.439,.289,.153),.551,.343)
mango=powder8('Escape latch',(.853,.247,.031),121.,.434,.08)
tint=material('Optical window',(.006,.019,.026),.124,.201,coat=.403)
teal8=(.092,.843,.679)
gold8=(1.,.369,.069)
linen8=(1.,.807,.589)
status8=lum8('Heartbeat / line',teal8,1.129)
filament8=lum8('Low colour temperature lamp',linen8,2.38)
print8=lum8('Viable',(.789,.926,.907),.325)
for muted in (lamp,thin,keylit,mint,cold,warm):muted.cycles.emission_sampling='NONE'
