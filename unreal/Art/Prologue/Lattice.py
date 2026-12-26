"""White prism, physical manifest shared between the movie and interactive memory space.
Every part has an anchor at ground level. Y is the corridor axis. No backplates."""
PEARL=material('Translucent ivory',(.79,.84,.897),.24,.194,.041,.4)
DARK=material('Moissanite',(.012,.017,.026),.738,.182,0,.65)
MIRROR=material('Palladium',(.762,.774,.839),.971,.138,0,.32)
GILT=material('Electrum',(.883,.423,.127),.89,.232,.014,.44)
OPAL=material('Opal',(.789,.893,.977),.46,.202,.087,.311)
INK=material('Fibre',(.028,.04,.078),.51,.23,0,.51)
PRISM=material('Diffraction laminate',(.48,.684,.783),.79,.105,.023,.63)
GLASS=material('Cold quartz',(.696,.914,.946),.098,.062,.016,.133)
SILK=material('Iris weave',(.129,.138,.207),.272,.321,0,.11)
# A view-dependent thin-film shift, repeated at each fracture angle.
for m,weight in [(PRISM,.981),(OPAL,.471),(GLASS,.48),(SILK,.32)]:
    n,wire=graph(m)
    frac=n('LayerWeight',{'Blend':.33}).outputs['Facing']
    coord=n('TexCoord').outputs['Object']
    wide=n('TexNoise',{'Vector':coord,'Scale':.186,'Detail':2.},noise_dimensions='3D')
    add=n('Math',{0:frac,1:wide.outputs[0]},operation='ADD')
    mix=n('Math',{0:add.outputs[0],1:.69},operation='MULTIPLY')
    ch=n('ValToRGB',{0:mix.outputs[0]})
    cr=ch.color_ramp;cr.interpolation='EASE';cr.elements.remove(cr.elements[1])
    for i,(t,c) in enumerate([(.05,(1.,.471,.162)),(.18,(1.,.56,.756)),(.26,(.657,.185,1.)),(.4,(.077,.648,.945)),(.543,(.043,.926,.616)),(.67,(1.,.847,.314)),(.771,(1.,.113,.519)),(.876,(.378,.229,1.)),(.973,(.19,.836,1.))]):
        e=cr.elements.new(t) if i else cr.elements[0];e.position=t;e.color=(*c,1)
    p=m.node_tree.nodes['Principled BSDF']
    wire(n('MixRGB',{0:weight,1:m.diffuse_color[:],2:ch.outputs[0]}).outputs[0],p.inputs['Base Color'])
    if m is GLASS:
        p.inputs['Transmission Weight'].default_value=.82;p.inputs['IOR'].default_value=1.392
def lumen7(name,c,a):
    m=material(name,c,.2,.214,a);m.cycles.emission_sampling='NONE'
    return m
PURPLE=lumen7('Perception',(.307,.079,1.),2.647)
AQUA=lumen7('Ledger',(.014,.671,1.),2.614)
APRICOT=lumen7('Watch',(1.,.396,.043),2.116)
BEAM=lumen7('Synchronous',(.841,.965,1.),3.75)
RED=lumen7('Error',(1.,.046,.009),4.2)
PAL=[PEARL,DARK,MIRROR,GILT,OPAL,PURPLE,AQUA,APRICOT,BEAM,RED,INK,GLASS,PRISM,SILK]
def part7(name,parent=None,p=(0,0,0)):
    v=axis(name,p,parent);v['PPiece']=name
    return v
def crest(g,p,span,mat,turn=0,lean=(0,0),facets=6):
    # Asymmetrical crystal with a diamond-cut foot and a long fractured crown.
    x,y,z=span;p=V(p);pts=[];fs=[]
    for k,(h,r) in enumerate([(0.,.32),(.107,1.),(.66,.921),(.843,.692),(1.,.047)]):
        for i in range(facets):
            u=i*tau/facets+turn
            tip=.181*sin(u) if k==3 else (.116*sin(u) if k==2 else .0)
            pts.append(p+V((cos(u)*r*x+h*lean[0],sin(u)*r*y+h*lean[1],(h+tip)*z)))
            if k:
                a=(k-1)*facets+i;b=(k-1)*facets+(i+1)%facets
                fs.append((a,b,b+facets,a+facets))
    fs.extend([tuple(reversed(range(facets))),tuple(range(4*facets,5*facets))])
    g.geo(pts,fs,mat)
def segment7(g,r0,r1,a,b,z,h,mat,count=6):
    p=[];f=[]
    for i in range(count+1):
        t=a+(b-a)*i/count
        for u,height in [(r0,z-h),(r1,z-h),(r1,z),(r0,z)]:
            p.append((u*cos(t),u*sin(t),height))
        if i:
            for j in range(4):
                i0=i*4-4+j;i1=i*4-4+(j+1)%4
                f.append((i0,i1,i1+4,i0+4))
    f.extend([(3,2,1,0),tuple(range(4*count,4*count+4))])
    g.geo(p,[tuple(reversed(face)) for face in f],mat)
def well7():
    home=part7('Dais');C=Parts();G=Parts()
    C.lathe((0,0,0),Z,[(-3.71,.013),(-2.081,2.),(-.76,3.838),(-.511,4.202),(-.172,4.202),(-.046,4.416)],PEARL,112)
    C.lathe((0,0,0),Z,[(-.046,1.826),(.001,1.882)],OPAL,116)
    for k,(r,mat,h) in enumerate([(4.399,MIRROR,.094),(4.413,AQUA,.031),(4.334,PRISM,.136),(4.12,INK,.061),(4.19,BEAM,.026),(4.097,MIRROR,.16)]):
        C.ring((0,0,-.112-k*.129),Z,r,.249,h,mat,112)
    for i in range(24):
        a=tau*i/24
        segment7(C,1.929,2.883,a+.003,a+tau/24-.003,-.001,.087,PEARL if i%3 else OPAL)
        segment7(C,3.216,4.384,a+.002,a+tau/24-.002,-.002,.071,PEARL)
        segment7(C,2.89,3.205,a+.003,a+tau/24-.003,-.006,.09,PRISM if i%2 else MIRROR)
        segment7(C,3.266,3.305,a+.011,a+tau/24-.011,.001,.093,GILT)
        segment7(C,4.23,4.248,a+.012,a+tau/24-.012,.001,.093,AQUA if i%3 else BEAM)
        crest(G,(3.15*cos(a),3.15*sin(a),-3.247-.461*abs(sin(i*3))),(.297,.291,3.026),PRISM,i,(-.711*cos(a),-.711*sin(a)))
    for i in range(144):
        a=tau*i/144.
        G.box((3.98*cos(a),3.98*sin(a),.002),(.146 if i%6 else .27,.013,.009),DARK if i%3 else GILT,(0,0,a))
    for i,r in enumerate([.897,1.227,1.336,1.373,1.615,1.85,1.905,3.46,3.51,3.54,4.35]):
        G.ring((0,0,.002),Z,r,.025 if i%3 else .012,.008,GILT if i%2 else MIRROR,128)
    C.put('Ceremony',home,.007,2);G.put('Reticle',home)
    return home
def path7():
    way=part7('Path');steps=Parts();lines=Parts()
    for j in range(19):
        y0=4.54+.459*j
        u=.98-.134*sin(j*.286)
        steps.box((0,y0,-.08),(u*2,.442,.137),OPAL if j%5==1 else PEARL)
        steps.box((0,y0,-.223),(u*1.61,.426,.172),PRISM if j%2 else MIRROR)
        for sig in (-1,1):
            steps.box((sig*u,y0,-.076),(.169,.419,.172),MIRROR if j%4 else GILT)
            lines.box((sig*(u-.163),y0,-.006),(.027,.446,.027),BEAM)
            lines.box((sig*.24,y0,-.011),(.007,.391,.019),INK)
            if j%5==0:
                lines.box((sig*u,y0,.18),(.067,.143,.35),INK)
                lines.box((sig*u,y0,.414),(.034,.12,.16),AQUA)
        lines.box((0,y0-.182,-.009),(.399,.073,.016),GILT if j%2 else PRISM)
    steps.put('Stitched bridge',way,.009,2);lines.put('Light path',way)
    return way
def door7():
    gate=part7('Portal')
    q=Parts();bars=Parts()
    for k,(d,w,h,m) in enumerate([(0.,4.79,.22,OPAL),(.56,4.281,.34,PRISM),(.18,5.3,.13,PEARL),(.12,4.2,.063,MIRROR)]):
        q.box((0,d,-.118-k*.179),(w,3.644,h),m)
    for sig in [-1.,1.]:
        x=sig*1.81
        for j in range(4):
            p=(x+sig*(.16*j),.4*j-.348,3.23-.109*j)
            q.box(p,(.24,.391,6.52-.22*j),[INK,OPAL,MIRROR,PEARL][j])
            bars.box((p[0]-.103*sig,p[1]-.2,p[2]),(.026,.022,6.43-.22*j),PURPLE if j==1 else BEAM)
        q.rod((x,-.348,6.38),(0,-.348,7.78),.25,INK,thick=.379)
        bars.rod((x-.074*sig,-.585,6.229),(0,-.585,7.624),.027,BEAM,7)
        q.box((x,-.561,3.67),(.288,.17,1.821),GILT)
        for i in range(26):
            bars.box((x,-.671,2.927+.058*i),(.21 if i%7 else .081,.055,.021),DARK)
        for j in range(4):
            h=5.15+sin(j*5)*1.251
            crest(q,(x+sig*(.65+j*.44),.211*j,-1.27),(.35,.411,h),[GLASS,OPAL,PRISM,MIRROR][j],j,(sig*.85,-.461))
            bars.rod((x+sig*(.72+j*.48),-.39,-.27),(x+sig*(.83+j*.54),-.399,h-.6),.026,AQUA if j%2 else GILT,6)
        for j in range(5):
            q.box((sig*1.711,.22+j*.732,2.837),(.117,.179,5.703),PRISM if j%2 else MIRROR)
            q.box((0,.22+j*.732,5.724),(3.616,.183,.132),MIRROR)
        for j in range(17):
            y=2.+.49*j
            bars.box((1.27*sig,y,-.084-j*.012),(.126, .442,.128),AQUA)
    q.box((0,3.036,-.153),(3.227,5.63,.222),OPAL)
    q.box((0,3.74,2.85),(3.57,.126,5.963),PRISM)
    q.put('Portal   /  cloister',gate,.026,1)
    bars.put('Lit fret',gate)
    return gate
def gateheart7():
    heart=part7('Gateheart')
    q=Parts()
    for j in range(4):
        x=1.468-.066*j
        for side in [-1,1]:
            q.box((side*x,.063*j,2.659),(.026,.019,5.133),[AQUA,BEAM,PURPLE,MIRROR][j])
            q.rod((side*x,.063*j,5.215),(0,.063*j,6.481-.054*j),.026,AQUA if j!=1 else INK,6)
            for k in range(4):
                q.box((side*(.518+.156*k),-.073*j,3.427),(.059,.021,1.632-.32*k),BEAM if j%2 else AQUA)
    crest(q,(0,0,1.965),(.512,.39,2.76),PRISM,pi/4,(.0,.0),6)
    for k in range(42):
        q.box((rng.uniform(-1.372,1.372),-.03,rng.uniform(.17,4.81)),(.017,.027,rng.uniform(.037,.58)),BEAM if k%3 else AQUA)
    q.put('Light gate',heart)
    return heart
def spire7():
    ob=part7('Pylon')
    v=Parts()
    for j in range(26):
        x=rng.uniform(-2.73,2.73);y=rng.uniform(-1.,3.71)
        h=rng.uniform(4.7,21.14)
        mat=rng.choice([OPAL,PEARL,PEARL,PRISM,GLASS,MIRROR,OPAL])
        w=rng.uniform(.113,.981)
        crest(v,(x,y,-7.83+h*.04),(w,w*.861,h),mat,j*.87,(.46*x,.13*y),rng.choice([4,5,7]))
        if j%2==0:v.rod((x,y-.491,-7.8),(x+x*.45,y-.491,h*.716),.024,BEAM if j%4 else PURPLE,5)
    v.put('Floating point',ob)
    return ob
