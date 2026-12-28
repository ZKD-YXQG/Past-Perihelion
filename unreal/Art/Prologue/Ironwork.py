"""Machinery, controls and service lines. Geometry is common to the editable rig,
the HD optical pass, and the in-game engineering display.
"""
# SPDX-License-Identifier: MIT
from ServicePlan import Yard,LEGEND,rounded_route,block,station,sign,origin,jamb,BLOCKS
import Propulsion as drive10

def shop10():
    # Seven enamel families plus the existing flight palette. Flat IDs are also
    # retained for a matching, inexpensive PBR coating in the UE service view.
    swatches=[('Cobalt',(.031,.121,.156),.48,.364,2),('Sea glass',(.086,.386,.369),.39,.42,2),
              ('Saffron',(.82,.381,.038),.392,.348,3),('Brass',(.563,.37,.184),.802,.272,8),
              ('Insulation',(.829,.773,.612),.154,.67,1),('Turquoise',(.126,.518,.602),.431,.357,2),
              ('Corundum',(.518,.065,.033),.625,.396,9),('Amethyst',(.362,.178,.392),.592,.33,9),
              ('Nickel',(.512,.532,.526),.817,.245,8),('Ceramic',(.758,.738,.664),.137,.381,1)]
    palette={}
    for index,(title,pigment,me,rough,slot) in enumerate(swatches):
        if globals().get('FITTING_PREVIEW',False):mat=F[slot]
        else:
            mat=alloy('K.07 / '+title,pigment,me,rough,1.42+.036*index,.0028,.49,.181)
            mat.diffuse_color=(*pigment,1)
            mat['slot']=slot
        palette[title]=mat
    for i,m in enumerate(F):
        m['slot']=i
        if m.use_nodes:
            p=m.node_tree.nodes.get('Principled BSDF')
            if p: m.diffuse_color=p.inputs['Base Color'].default_value
    for name,color,n in [('Flow',(.072,.832,.97),7),('Arc',(1.,.549,.169),10),('Cold',(.756,.91,1.),7),('Fault',(.971,.135,.048),4)]:
        if globals().get('FITTING_PREVIEW',False):mat=F[n]
        else:
            mat=material('K.07 / '+name,color,.05,.2,3.81)
            mat.cycles.emission_sampling='NONE'
            mat.diffuse_color=(*color,1)
        mat['slot']=n
        palette[name]=mat
    return palette

class Ironwork:
    """Construction in ship-local metres. Never scale a child with a different pivot."""
    def __init__(self,plan,stages):
        self.plan=plan;self.stages=stages
        self.fast=bool(globals().get('FITTING_PREVIEW',False))
        self.tint=shop10()
        self.objects=[]
        self.ports=0
        self.centres={}
        self.paint={k:self.tint[v] for k,v in zip(LEGEND,('Amethyst','Saffron','Brass','Insulation','Corundum',
                        'Turquoise','Cobalt','Sea glass','Nickel','Turquoise','Ceramic'))}
    def attach(self,kit,name,part,system,bead=0,tag=None):
        if not kit.faces:return
        parent=self.stages[part] if isinstance(part,str) else part
        o=kit.put(name,parent,bead if not self.fast else 0,2)
        o['System']=system
        if tag:o['Address']=tag
        self.objects.append(o)
        return o
    def type(self,part,name,pos,word,size,mat,normal=(0,-1,0)):
        if self.fast:return
        parent=self.stages[part] if isinstance(part,str) else part
        rot=V(normal).to_track_quat('Z','Y').to_euler()
        return font('St / '+name,pos,word,size,mat,rot,parent)
    def pipe(self,g,pts,r,mat,n=12):
        # Parallel transport on a rounded centreline. The small bore pipes
        # have the same true circular elbows as the large insulated trunk.
        pts=[V(p) for p in pts]
        path=list(map(V,rounded_route(pts,r)))
        tangents=[];rings=[];faces=[]
        for j,p in enumerate(path):
            left=(p-path[j-1]).normalized() if j else V((0.,0.,0.))
            right=(path[j+1]-p).normalized() if j+1<len(path) else V((0.,0.,0.))
            a=left+right
            if a.length<.001:a=left
            a.normalize()
            if not j:u=a.orthogonal().normalized()
            else:
                u=tangents[-1].rotation_difference(a)@u
                u=(u-a*u.dot(a)).normalized()
            v=a.cross(u)
            tangents.append(a)
            points=[p+(u*cos(i*tau/n)+v*sin(i*tau/n))*r for i in range(n)]
            rings.extend(points)
            if j:
                base=n*(j-1)
                for i in range(n):
                    h=(i+1)%n
                    faces.append((base+i,base+h,base+h+n,base+i+n))
        faces.extend([tuple(reversed(range(n))),tuple(range(len(rings)-n,len(rings)))])
        g.geo(rings,faces,mat)
    def joint(self,g,p,t,r,mat,sealed=False,big=False):
        w=self.tint
        t=V(t).normalized();p=V(p);n=8 if r<.2 else 14 if not big else 28
        if self.fast:
            g.rod(p-.6*r*t,p+.6*r*t,r*1.258,mat,7)
            return
        # Retainer, double ferrule and a contrasting gasket.
        a=[(-.82,1.),(-.63,1.162),(-.51,1.162),(-.38,1.36),(.38,1.36),(.51,1.162),(.66,1.162),(.82,1.)]
        g.lathe(p,t,[(k*r,h*r) for k,h in a],w['Nickel'],n)
        if r>=.111:g.ring(p,t,r*1.391,.19*r,.29*r,mat,n)
        if sealed:
            for end in (-1.,1.):
                g.ring(p+p*0.+t*(r*end*.26),t,1.646*r,.69*r,.276*r,F[0],n)
            if r>.18 or big:
                a=t.orthogonal().normalized();b=t.cross(a)
                for j in range(6 if not big else 10):
                    angle=j*tau/(10 if big else 6)
                    m=p+(a*cos(angle)+b*sin(angle))*1.468*r
                    g.rod(m-.517*r*t,m+.517*r*t,r*.101,w['Brass'],6)
    def valve(self,g,at,tangent,r,mat):
        w=self.tint;p=V(at);t=V(tangent).normalized()
        a=V((0,-1 if p.y<0 else 1,0))
        if abs(t.dot(a))>.861:a=V((0,0,1))
        a=(a-t*a.dot(t)).normalized()
        b=a.cross(t).normalized()
        k=max(.103,r)
        g.rod(p-t*k,p+t*k,k*1.22,mat,12)
        if self.fast:return
        for sign0 in (-1.,1.):
            g.ring(p+t*(.891*sign0*k),t,k*1.37,k*.38,k*.188,F[0],14)
        g.rod(p,p+1.86*k*a,k*.469,F[8],8)
        g.rod(p+1.822*k*a,p+2.11*k*a,k*.709,mat,14)
        mid=p+k*2.462*a
        g.rod(p+k*1.62*a,mid,k*.251,w['Nickel'],8)
        g.ring(mid,a,1.32*k,.194*k,.198*k,w['Saffron'],18)
        for x in (t,b):g.rod(mid+x*(1.23*k),mid-x*(1.23*k),.092*k,F[3],6)
        g.rod(mid,mid+a*(.17*k),.234*k,w['Arc'],8)
    def services(self):
        w=self.tint
        for edge in self.plan.lines:
            # The equipment is located at the end. The tube continues through
            # the valve gland up to that datum inside its protective case.
            path=list(map(V,edge['path'])); net=edge['net'];r=edge['r']
            if edge['src']=='TAP1-P' and edge['dst']=='TURBO-P' and not self.fast:
                spool10(self,edge);continue
            g=Parts()
            mat=self.paint[net]
            pa,pb=[self.plan.nodes[edge[k]]['part'] for k in ('src','dst')]
            names=[i[2] for i in BLOCKS]
            if not self.fast and pa!=pb and pa in names and pb in names and len(path)==2:
                start,end=path
                gates=[STATIONS[l] for l,_,_,_ in BLOCKS if min(start.x,end.x)<STATIONS[l]<max(start.x,end.x)]
                pts=[start]+[start.lerp(end,(v-start.x)/(end.x-start.x)) for v in sorted(gates,reverse=start.x>end.x)]+[end]
                for j,(aa,bb) in enumerate(zip(pts,pts[1:])):
                    piece=Parts();axis1=(bb-aa).normalized()
                    piece.rod(aa,bb,r,mat,9)
                    self.joint(piece,bb-axis1*r,axis1,r,mat,True)
                    self.joint(piece,aa+axis1*r,axis1,r,mat,False)
                    obj=self.attach(piece,edge['id']+' / socket '+str(j+1),block(station((aa.x+bb.x)*.5)),net,tag=edge['id'])
                    obj['From']=edge['src'];obj['To']=edge['dst'];obj['OD m']=r*2
                continue
            self.pipe(g,path,r,mat,(6 if self.fast or r<.12 else 12 if r<.28 else 18))
            spans=[(p,(q-p).normalized(),(q-p).length) for p,q in zip(path,path[1:])]
            longest=max(range(len(spans)),key=lambda j:spans[j][2])
            for j,(p,n,span) in enumerate(spans):
                if self.fast and not edge['inspect']:continue
                if span>r*9:
                    for distance in ([r*2.647,span-r*2.646] if edge['inspect'] else [span*.5]):
                        self.joint(g,p+n*distance,n,r,mat,r>.305)
                if j==longest and edge['shutoff'] and span>=r*5.8:
                    self.valve(g,p+n*(span*.53),n,r,mat)
                # Spacer hoops and seam couplings on long runs. Install the
                # emergency shutters only on actual isolators.
                if span>8.4 and not self.fast:
                    for f in np.linspace(.12,.88,int(span/8.94)+2):
                        if edge['shutoff'] and abs(f-.53)*span<4*r:continue
                        if min(f,1.-f)*span<4.4*r:continue
                        middle=p+n*(span*f)
                        g.ring(middle,n,r*1.131,r*.187,min(.123,r*.69),F[6],9)
                        if r>=.22:g.ring(middle+n*.165,n,r*1.162,r*.214,.09,w['Nickel'],12)
                if span>5.3 and not self.fast and r>.174:
                    # Direction chevrons stamped around an insulated line.
                    mid=p+n*(span*.337)
                    for h in (-1.,1.):
                        g.ring(mid+n*(h*.136),n,r*1.077,r*.093,.096,w['Ceramic'],14)
            part=edge['group']
            obj=self.attach(g,edge['id']+'  '+edge['src']+'  /  '+edge['dst'],part,net,tag=edge['id'])
            obj['From']=edge['src'];obj['To']=edge['dst']
            obj['OD m']=r*2
            obj['Shutoff']=edge['shutoff']
            if not self.fast and (pa!=pb or edge['group']=='frame'):
                # Remote runs are installed during the cut *after* both
                # appliances have been fastened. No unmounted runs in space.
                t=max(self.stages[n].get('Seated',0.) for n in [pa,pb])
                if part=='frame' or pa!=pb:
                    if part in names and t==self.stages[part].get('Seated',0.):continue
                    if part=='tight' or part.startswith('line-'):continue
                    cue=(18.6 if t<=18.6 else 21.6 if t<=21.6 else 31.2)
                    if cue:
                        kv(obj,'hide_render',True,1)
                        kv(obj,'hide_render',False,1+round(60*cue))
        # Covers are level-specific. The service door opens on the aisle,
        # not onto a rack or an elevator shaft.
        batches={}
        for key,node in self.plan.nodes.items():
            x,y,z=node['pos'];s=1 if y>=0 else -1
            kind=node['kind'];part=node['part']
            if kind not in ('grille','duct','outlet','riser','tap','tee','valve','flange','network','union'):continue
            if kind in ('tee','valve','flange','union','network'):
                g=Parts()
            else:
                g=batches.setdefault((part,kind),Parts())
            if kind=='outlet':
                g.box((x,y,z),(.51,.44,1.276),F[0])
                if not self.fast:
                    g.box((x,y+.245*s,z),(.454,.06,.774),w['Insulation'])
                    g.box((x,y+.277*s,z+.41),(.357,.062,.157),w['Arc'])
            elif kind=='riser':
                g.box((x,y,z),(.338,.354,.429),F[0])
                if not self.fast:g.box((x,y+.201*s,z),(.241,.103,.166),w['Arc'])
            elif kind=='grille':
                top=key.startswith('AIR')
                g.box((x,y,z+.106),(.537,.523,.255),F[2])
                g.box((x,y,z-.055),(.498,.46,.054),F[6])
                if not self.fast:
                    for j in range(4):g.box((x-.18+j*.12,y,z-.09),(.084,.44,.067),w['Sea glass'] if top else w['Nickel'])
            elif kind=='duct':g.box((x,y,z),(.396,.358,.353),F[8])
            elif kind=='tap':g.box((x,y,z),(.702,.719,1.014),w['Cobalt'])
            elif kind=='union':
                self.joint(g,(x,y,z),X,.597,self.paint[key.split('-')[1]],True,True)
            elif kind=='network':
                g.box((x,y,z),(.702,.719,.774),w['Cobalt'])
                g.box((x,y+.379*s,z),(.54,.08,.116),w['Flow'])
            else:
                size=1.593 if kind=='flange' else .471 if kind=='valve' else 1.131
                g.box((x,y,z),(size,)*3,F[0])
                if not self.fast:g.box((x,y+s*.5*size,z),(size*.669,.122,size*.418),w['Nickel'])
            if kind in ('tee','valve','flange','union','network'):
                self.attach(g,key+' / field connector',part,'MASS' if kind=='flange' else 'WATER' if kind=='valve' else 'DATA' if kind=='network' else 'RCS' if kind=='tee' else key.split('-')[1],.034,tag=key)
        for (part,kind),g in batches.items():
            self.attach(g,part+' / '+kind,part,dict(outlet='ELEC',riser='ELEC',grille='AIR',duct='AIR',tap='WATER')[kind],.019)

    def plant(self):
        w=self.tint;nick=w['Nickel'];brass=w['Brass'];sand=w['Insulation'];white=w['Ceramic']
        for label,element in self.plan.nodes.items():
            x,y,z=element['pos'];o=V((x,y,z));s=1. if y>0 else -1.
            tag=element['kind'];part=element['part']
            def pt(a,b,c):return o+V((a,s*b,c))
            def roundpt(dx,r,theta):return pt(dx,r*cos(theta),r*sin(theta))
            g=Parts();b=Parts();h=Parts();system='ELEC'
            if tag=='reactor':
                # A radial bank of cooled power take-offs around the axial
                # chamber. Keep a clear split for fuel injection under the core.
                g.lathe(o,X,[(-18.46,4.09),(-17.62,6.36),(-14.4,7.46),(-11.,7.97),
                    (-8.,7.73),(-7.4,6.81),(7.4,6.81),(8.,7.73),(11.,7.97),(14.55,7.167),
                    (17.45,5.26),(19.44,3.01)],F[6],44)
                for end in (-1,1):
                    # Slotted armour and tungsten shadow shields.
                    g.rod(pt(18.*end,0,0),pt(19.536*end,0,0),9.682,F[2],24)
                    g.ring(pt(19.469*end,0,0),X,9.686,.69,.451,white,32)
                    for radius,off in [(9.764,17.993),(9.17,16.9),(8.92,15.89),(8.817,14.89)]:
                        g.ring(pt(off*end,0,0),X,radius,.911,.722,brass if off<16 else F[8],28)
                    for j in range(12):
                        a=tau*j/12
                        b.rod(roundpt(14.67*end,8.98,a),roundpt(18.68*end,10.,a),.254,F[0],7)
                    for j in range(3):
                        b.ring(pt((8.9+j*1.726)*end,0,0),X,8.944,.985,.91,white if j==2 else F[3],28)
                for k in range(7):
                    a=-6.48+k*2.16
                    g.ring(pt(a,0,0),X,7.72,1.1,1.58,brass,44)
                    b.ring(pt(a,0,0),X,7.857,.37,.46,w['Flow'],44)
                    for delta in (-.57,.57):
                        b.ring(pt(a+delta,0,0),X,7.93,.34,.296,F[8],30)
                for j in range(18):
                    if j in (9,13):continue
                    a=tau*j/18
                    g.rod(roundpt(-9.08,8.45,a),roundpt(9.08,8.45,a),.89,white if j%3 else w['Sea glass'],thick=.981)
                    b.rod(roundpt(-9.68,9.02,a),roundpt(9.68,9.02,a),.15,F[8],8)
                    if not self.fast:
                        for k in (-1,1):
                            b.rod(roundpt(11.84*k,8.31,a),roundpt(7.94*k,9.06,a),.128,brass,8)
                            b.rod(roundpt(16.77*k,9.46,a),roundpt(10.14*k,8.61,a),.099,F[0],8)
                for dx in (-12.41,12.41):
                    # Cradle, compression bearings and an inboard blast wall.
                    h.box(pt(dx,0,-10.134),(2.339,19.923,1.067),F[0])
                    for sy in (-1.,1.):
                        h.rod(pt(dx,sy*5.438,-6.942),pt(dx,sy*7.94,-10.119),1.054,w['Saffron'],thick=1.021)
                        h.rod(pt(dx,sy*6.02,-7.011),pt(dx,sy*4.062,-10.11),.63,F[8],thick=.693)
                h.box(pt(0,-10.5,.12),(36.964,1.414,19.14),F[6])
                for k in range(12):
                    h.box(pt(-16.92+3.073*k,-10.66,.1),(2.957,1.674,18.995),F[0] if k%2 else F[2])
                # Arc-shaped maintenance marker flush to the outside of the case.
                b.box(pt(0.,9.392,-.1),(14.77,.472,2.314),F[2])
                b.box(pt(0.,9.679,-.986),(13.62,.117,.099),w['Saffron'])
                self.type(part,label,pt(0.,9.68,.12),'RX   /   '+label[-1]+'     •     07',1.12,white,(0,s,0))
                # The cassette is removable downwards. Its paired rails run
                # to the two structural saddles, outboard of the feed spigot.
                for ay in (-3.671,1.26):
                    h.box(pt(-.47,ay,-15.92),(26.11,.582,.632),F[8])
                    for dx in (-12.41,12.41):
                        h.rod(pt(dx,ay,-15.93),pt(dx,ay,-10.14),.587,F[2],thick=.643)
                        h.rod(pt(dx*.341,ay,-15.93),pt(dx,ay,-10.22),.411,F[0],thick=.452)
                    for dx in (-3.45,2.44):
                        h.rod(pt(dx,ay,-16.1),pt(dx,ay,-14.82),.494,w['Saffron'],thick=.567)
            elif tag in ('tank','water'):
                # A spun endcap and a shadow-gap between the bright vacuum
                # shell and restrained low-conductance supports.
                system='MASS' if tag=='tank' else 'WATER'
                rad0=7.86 if tag=='tank' else 5.998
                L=element.get('span',17.73)*.5
                half=L-rad0*.71
                lobe=[(half+.71*rad0*sin(j*pi/18),rad0*cos(j*pi/18)) for j in range(9)]
                profile=[(-a,r) for a,r in reversed(lobe)]+lobe
                exposed=label.startswith('T1')
                g.lathe(o,X,profile,sand if not exposed else nick,42)
                for f in (-1,1):
                    ringmat=w['Cobalt'] if tag=='water' else F[2]
                    g.rod(pt((L-.29)*f,0.,0.),pt((L+.422)*f,0.,0.),rad0*.204,ringmat,24)
                    g.ring(pt(half*f,0,0),X,rad0+.48,.781,.746,ringmat,40)
                    b.ring(pt((half-.757)*f,0,0),X,rad0+.159,.306,.376,w['Saffron'] if tag=='tank' else w['Turquoise'],42)
                    h.box(pt(half*f,0,-rad0-1.43),(1.753,16.178,1.222),F[2])
                    for j in (-1,1):
                        h.rod(pt(half*f,j*rad0*.714,-rad0*.665),pt(half*f,j*rad0*.933,-rad0-1.638),1.019,F[8],thick=1.12)
                        h.rod(pt(half*f,j*rad0*.67,-rad0*.819),pt(half*f,j*rad0*.48,-rad0-1.68),.81,w['Brass'],thick=.87)
                    for j in range(10 if not self.fast else 5):
                        phi=tau*j/(10 if not self.fast else 5)
                        previous=roundpt(half*f,rad0+.03,phi)
                        for dd,rr in lobe[1:]:
                            p=roundpt(dd*f,rr+.05,phi)
                            b.rod(previous,p,.084,F[8],6);previous=p
                for dx in np.linspace(-half*.769,half*.769,5 if exposed else 3):
                    g.ring(pt(dx,0,0),X,rad0+.141,.32,.281,F[8],36)
                    if not self.fast:
                        b.ring(pt(dx+.24,0,0),X,rad0+.087,.21,.107,white,40)
                for j in (-1,1):
                    b.rod(pt(-half,j*rad0*.861,rad0*.605),pt(half,j*rad0*.861,rad0*.605),.201,brass,10)
                    for dx in (-half,0,half):b.box(pt(dx,j*rad0*.861,rad0*.591),(.87,.877,.922),ringmat)
                if exposed or tag=='water':
                    h.box(pt(0,rad0+.103,0),(min(L*1.15,13.33),.419,3.072),ringmat)
                    h.box(pt(0,rad0+.351,-1.01),(min(L*.988,11.75),.13,.184),w['Saffron'])
                    self.type(part,label,pt(0,rad0+.33,.237),label+'    /    07',1.11,white,(0,s,0))
            elif tag=='horticulture':
                system='WATER'
                # Cylindrical light galleries with a partial ceramic shadow hood.
                # Drain, supply and intake terminate at different header levels.
                g.lathe(o,X,[(-21.38,2.221),(-20.72,3.21),(-19.11,4.462),(-16.11,5.027),
                   (16.11,5.027),(18.381,4.789),(20.28,3.25),(21.21,1.67)],F[5],36)
                for j in range(12):
                    xx=-17.12+j*3.11
                    g.ring(pt(xx,0,0),X,5.612,1.331,.457 if j%3 else .844,white if j%2==0 else F[8],32)
                    b.ring(pt(xx+.347,0,0),X,5.181,.141,.136,w['Sea glass'] if j%3 else w['Flow'],36)
                for j in range(15):
                    angle=(j-5.4)*tau/18
                    p1,p2=[roundpt(t,5.264,angle) for t in (-17.12,17.12)]
                    g.rod(p1,p2,.211,nick,thick=.317)
                    if j in (1,5,9):
                        for k in range(22):
                            xx=-16.152+k*1.51
                            b.rod(roundpt(xx,5.147,angle+.087),roundpt(xx+1.401,5.147,angle+.087),.096,
                                  w['Cold'] if (k+j)%5 else w['Brass'],8)
                    if j>=8:
                        a=angle-.162;d=angle+.162
                        for k in range(6):
                            u=-17.+k*5.68
                            g.geo([roundpt(u,5.581,a),roundpt(u+5.54,5.581,a),
                              roundpt(u+5.54,5.581,d),roundpt(u,5.581,d)],[(0,1,2,3)],F[1] if k%3 else F[2])
                for i in (-1.,1.):
                    g.ring(pt(19.326*i,0,0),X,4.76,1.461,1.221,F[2],28)
                    g.ring(pt(19.897*i,0,0),X,4.863,1.36,.247,brass,28)
                    for sign0 in (-1,1):
                        h.rod(pt(12.184*i,sign0*3.11,-4.211),pt(12.184*i,sign0*5.306,-13.41),.712,F[8],thick=1.071)
                    h.rod(pt(12.184*i,-6.918,-13.41),pt(12.184*i,6.229,-13.41),1.336,F[2],thick=1.212)
                for sign0 in (-1,1):
                    h.rod(pt(-20.,sign0*5.306,-13.41),pt(22.881,sign0*5.306,-13.41),.731,F[8],thick=1.22)
                for y1,z1 in ((4.13,-4.79),(3.54,-5.32)):
                    g.rod(pt(-18.92,y1,z1),pt(18.92,y1,z1),.281,brass,10)
                self.type(part,label,pt(-1.,5.901,-.066),'LIFE     /     '+label[-1],.93,white,(0,s,0))
            elif tag=='heat':
                system='HOT'
                g.rod(pt(-7.56,0,0),pt(7.13,0,0),3.842,F[2],26)
                for i in range(12):
                    g.ring(pt(-6.57+1.16*i,0,0),X,4.19,.53,.582,F[8] if i%4 else brass,20)
                for i in range(14):
                    t=tau*i/14
                    a=roundpt(-7.2,4.24,t)
                    c=roundpt(7.11,4.24,t)
                    b.rod(a,c,.182,w['Corundum'] if i%2 else w['Turquoise'],8)
                for end in (-1.,1.):
                    g.ring(pt(6.97*end,0,0),X,4.46,.826,.648,white,23)
                    h.box(pt(5.37*end,0,-4.14),(1.9,9.59,1.093),F[0])
                    # The aft foot lands on the converter extension. A second
                    # shoe transfers the forward load to the outer beam.
                    foot=5.37*end
                    for slide in (-3.81,3.81):
                        h.rod(pt(foot,slide,-4.22),pt(foot,slide,-10.13),.621,F[8],thick=.876)
                        h.rod(pt(foot,slide,-4.22),pt(foot,0,-9.938),.337,w['Brass'],thick=.489)
                        b.box(pt(foot,slide,-8.68),(.853,1.12,.441),F[3])
                    h.box(pt(foot,0,-10.47),(1.62,9.211,.81),F[2])
                # Rigid trestle with an eccentric cutout for the turbo cabinet.
                for y0 in (-3.61,4.48):
                    h.box(pt(0.,y0,-10.884),(14.15,.77,.768),F[0])
                    h.rod(pt(6.52,y0,-11.),pt(6.52,y0,-28.7),.753,F[2],thick=1.016)
                    h.rod(pt(-5.65,y0,-11.),pt(6.52,y0,-23.81),.411,F[8],thick=.681)
                    h.rod(pt(6.52,y0,-22.),pt(3.13,y0,-28.7),.527,F[0],thick=.621)
                h.box(pt(4.788,0,-28.74),(4.97,10.09,1.14),F[0])
                for ya in (4.18,-3.52):
                    h.rod(pt(6.52,ya,-28.7),pt(6.52,ya,-35.44),.68,F[8],thick=.931)
                    h.box(pt(6.52,ya,-35.54),(2.12,1.86,.75),w['Saffron'])
            elif tag in ('pump','converter','regulator','atmos'):
                system='WATER' if label.startswith('H2O') else 'MASS' if tag=='pump' else 'ELEC' if tag=='converter' else 'RCS' if tag=='regulator' else 'AIR'
                R={'pump':2.449,'converter':4.651,'regulator':1.415,'atmos':5.82}[tag]
                # Scroll, bypass, keyed shaft, circumferential retaining bolts.
                def pt2(f,a):return pt(R*f*math.cos(a),R*.866,R*f*math.sin(a))
                g.lathe(o,Y,[(-R*.939,R*.65),(-R*.68,R*.972),(-R*.48,R*1.128),
                             (R*.48,R*1.128),(R*.68,R*.972),(R*.939,R*.65)],F[2],30)
                for f,rr,c in [(.588,1.147,nick),(.748,.98,w['Saffron']),(.89,.793,F[8]),(1.,.61,w['Brass'])]:
                    g.ring(pt(0,R*f,0),Y,rr*R,R*.172,R*.186,c,32)
                g.rod(pt(0,R*.8,0),pt(0,R*1.106,0),R*.312,F[0],19)
                for j in range(18):
                    t=j*tau/18.
                    b.rod(pt2(.339,t),pt2(.704,t+.28),R*.061,white,thick=R*.123)
                    b.rod(pt2(.912,t),pt2(.912,t)+V((0,s*R*.086,0)),R*.042,F[8],7)
                for end in (-1.,1.):
                    h.rod(pt(end*R*.568,0,-.75*R),pt(end*R*.927,0,-1.34*R),.238*R,F[0],thick=R*.428)
                h.box(pt(0,0,-1.387*R),(R*2.6,R*1.628,R*.2),F[8])
            elif tag in ('bottle','fuel','battery'):
                system={'bottle':'PRESS','fuel':'FUEL','battery':'ELEC'}[tag]
                for j in (-1,0,1):
                    at=pt(0,1.873*j,0)
                    g.lathe(at,X,[(-4.163,.359),(-3.688,.794),(-3.481,.856),(3.48,.856),
                                  (3.691,.794),(4.161,.359)],sand if tag=='bottle' else F[0],18)
                    for end in (-1.,1.):
                        for i in (1.342,2.96):
                            g.ring(at+V((end*i,0,0)),X,.91,.148,.168,self.paint[system],14)
                        b.rod(at+V((4.02*end,0,0)),at+V((4.66*end,0,0)),.216,brass,10)
                for u in (-1.,1.):
                    b.rod(pt(u*4.66,-2.008,0),pt(u*4.66,2.008,0),.176,F[8],10)
                    h.box(pt(u*2.96,0,-1.073),(.61,6.1,.421),F[8])
                    if tag=='bottle':
                        for b0,b1 in [(-2.4,-.56),(2.4,4.291)]:
                            h.rod(pt(u*2.96,b0,-1.),pt(u*2.96,b1,-5.38),.294,F[2],thick=.493)
                            h.rod(pt(u*2.96,b0,-1.),pt(u*2.96,1.361,-5.2),.208,F[8],thick=.322)
                        h.box(pt(u*2.96,1.886,-5.291),(1.2,5.688,.62),F[8])
                        b.rod(pt(u*2.96,-3.182,-.998),pt(u*2.96,-1.19,-4.221),.268,w['Saffron'],thick=.177)
            elif tag in ('bus','manifold','switch','computer'):
                system='DATA' if tag=='computer' else 'HOT' if label.startswith('DRHOT') else 'COLD' if label.startswith('DRCOLD') else 'MASS' if label.startswith('MAIN') else 'ELEC'
                size=1. if label.startswith('DB') else 2.04 if tag=='manifold' else 1.684
                g.box(o,(1.976*size,1.169*size,1.441*size),F[0])
                for j in range(3):
                    t=(j-1)*size*.598
                    g.box(pt(t,size*.618,0),(size*.52,.274*size,1.16*size),self.paint[system])
                    b.box(pt(t,size*.768,-.181*size),(.386*size,.072*size,.63*size),F[6])
                    if not self.fast:
                        for u in range(4):b.box(pt(t,size*.821,(-.383+.138*u)*size),(.324*size,.072*size,.056*size),nick)
                        b.box(pt(t,size*.789,.318*size),(.299*size,.062*size,.121*size),w['Flow'])
            else:continue
            self.attach(g,label+' / '+element['name'],part,system,.069,tag=label)
            self.attach(b,label+' / fittings',part,system)
            carrier=self.attach(h,label+' / load path',part,'FRAME',.041)
            if carrier:
                carrier['Supports']=label
                carrier['Load']=system

    def girders(self):
        # Main thrust crosses the carrier's forged sockets into two longerons.
        # Branch saddles pick up individual modules. The gap around the
        # centreline is kept free as a maintenance gutter.
        w=self.tint
        g=Parts();b=Parts();f=Parts()
        for side in (-1.,1.):
            for y,z in [(7.44,-24.58),(14.61,-20.17),(16.11,-17.559)]:
                g.box((13.,y*side,z),(396.,1.227,1.326),F[2])
                g.box((13.,y*side,z+.731),(396.,1.812,.241),F[8])
                g.box((13.,y*side,z-.731),(396.,1.812,.241),F[0])
            for j,v in enumerate(STATIONS):
                x=min(210.2,v+.22)
                def t(y,z,dx=0.):return (x+dx,y*side,z)
                g.rod(t(7.44,-24.58),t(14.61,-20.17),.934,F[8],thick=1.298)
                g.rod(t(14.61,-20.17),t(16.11,-17.559),.87,F[0],thick=1.104)
                g.rod(t(7.44,-24.58),t(7.44,-17.329),1.078,F[0],thick=1.269)
                g.box(t(7.44,-17.51),(2.72,3.449,.541),w['Saffron'])
                g.rod(t(14.61,-20.17),t(0,-20.17),.898,F[2],thick=1.044)
                if j<15:
                    a=STATIONS[j+1]-STATIONS[j]
                    b.rod(t(7.44,-24.58,.22),t(7.44,-17.39,a*.5),.516,F[8],thick=.764)
                    b.rod(t(7.44,-17.39,a*.5),t(7.44,-24.58,a-.4),.516,F[8],thick=.764)
                    b.box(t(7.44,-17.44,a*.5),(2.91,2.54,.54),F[2])
                    if not self.fast:
                        for dx in np.arange(3.,a-1.1,3.76):
                            b.rod(t(16.08,-19.2,dx),t(16.08,-17.19,dx),.233,F[0],thick=.34)
                            b.box(t(16.37,-18.973,dx),(1.752,.784,.387),w['Nickel'])
                            b.box(t(16.815,-18.973,dx),(.777,.179,.167),w['Arc'])
            # Outriggers sit *below* the lowest fitting on the incoming skid.
            # Height here is the upper surface of an installed bearing pad.
            for x,width,limit in [(-160.21,42.,-16.49),(-135.39,42.,-16.49),
                 (-124.51,34.,-18.75),(-117.2,32.,-22.24),(-110.68,33.,-22.24),
                 (-97.419,36.,-13.99),(-68.581,36.,-13.99),(-52.119,36.,-13.99),(-21.281,36.,-13.99),
                 (21.923,34.,-12.14),(31.137,34.,-12.14),(44.,33.,-12.14),(61.2,36.,-12.14),
                 (85.,34.,-10.78),(108.,32.,-10.78),(132.,32.,-10.78)]:
                def pp(y,h):return V((x,y*side,h))
                z=limit-1.36
                low=min(z-1.71,-23.96)
                g.rod(pp(14.61,low),pp(width-2.,low),1.016,F[0],thick=1.31)
                g.rod(pp(width-2.,low),pp(width,z),.888,F[0],thick=1.13)
                g.rod(pp(20.04,low),pp(20.04,z),.78,F[8],thick=.92)
                g.rod(pp(20.04,z),pp(width,z),.88,F[2],thick=1.09)
                for k in (0.,.5):
                    g.rod(pp(20.+k*(width-20.),low),pp(20.+(k+.5)*(width-20.),z),.426,F[8],thick=.611)
                g.rod(pp(7.44,-24.58),pp(width-2.,low),.561,F[8],thick=.92)
                b.box(pp(width,z),(2.131,1.834,1.524),w['Saffron'])
            # A galley and laboratory cargo truss projects from the core.
            for x in (74.,121.98,141.,185.):
                f.rod((x,side*15.,-20.),(x,side*26.,-10.),.93,F[2],thick=1.114)
                f.rod((x,side*26.,-10.),(x,side*26.,16.7),.671,F[8],thick=1.177)
                f.rod((x,side*26.,16.7),(x,side*15.68,10.7),.722,F[0],thick=.992)
                f.rod((x,side*26.,-10.),(x,side*15.77,1.),.547,F[3],thick=.719)
        self.attach(g,'Thrust rails / double keel','frame','FRAME',.063)
        self.attach(b,'Thrust rails / pins and saddles','frame','FRAME',.027)
        self.attach(f,'Habitation / external tie rods','tight','FRAME',.034)
        for j,r in enumerate(drive10.MAIN):
            x,y,z=r['at'];end=x+52.8;radius=r['radius']
            g=Parts();b=Parts()
            # Axial pair and wing pods have independent load pickups.
            g.ring((end+.843,y,z),X,radius*.836,1.46,1.623,F[0],56)
            g.ring((end+.235,y,z),X,radius*.692,1.71,.044,w['Brass'],56)
            g.ring((end+1.72,y,z),X,radius*.804,.815,.237,F[3],56)
            for k in range(8):
                t=tau*k/8.
                root=(end+(2.273 if j>=4 else 1.14),y+radius*.69*cos(t),z+radius*.69*sin(t))
                # Tangent struts attach to the two radial force collectors.
                if y:
                    seat=(max(end+2.49,-183.172),(1 if y>0 else -1)*(21.35+4.*abs(cos(t))),min(19.,z*.55+5.*sin(t)))
                else:
                    seat=(-182.63,(1 if cos(t)>=0 else -1)*(9.22+5.*abs(cos(t))),14.91 if z>0 else -17.89)
                g.rod(root,seat,.75,F[8],thick=.969)
                if not y:g.rod(seat,(-182.65,seat[1],-23.73),.91,F[2],thick=.87)
                g.rod(seat if y else (-182.65,seat[1],-23.73),(-177.86,(1 if seat[1]>0 else -1)*(21.04 if y else 12.2),-23.73),.61,F[0],thick=.8)
                g.rod((end+.47,root[1],root[2]),(end+1.411,root[1],root[2]),.657,w['Saffron'],10)
            for k in range(4):
                t=2*pi*k/4+pi*.25
                uy=radius*.646*cos(t);uz=radius*.646*sin(t)
                b.rod((end-.61,y,z),(end-.82,y+uy,z+uz),.536,w['Brass'],8)
                b.rod((end-.82,y+uy,z+uz),(end-13.,y+uy*1.613,z+uz*1.613),.429,F[2],10)
            for p0 in (.18,.63,.97):
                b.ring((end-4.716*p0,y,z),X,radius*(.74+p0*.18),.764,.631,F[8] if p0>.21 else w['Saffron'],34)
            self.attach(g,r['id']+' / radial force collector','frame','FRAME',.096)
            self.attach(b,r['id']+' / lines on engine head',r['id'],'MAIN',.076)
        # Stiffeners in the fin roots cover two separate inlet/return runs.
        for side in (-1.,1.):
            for row,x in enumerate(drive10.SHOES):
                name='P' if side<0 else 'S'
                g=Parts()
                g.rod((x,side*20.61,16.412),(x,side*42.6,22.7),1.486,F[2],thick=2.183)
                g.rod((x-4.,side*19.77,5.43),(x,side*42.6,22.7),.948,F[8],thick=1.255)
                g.rod((x,side*39.,21.8),(x,side*42.61,22.7),1.53,F[0],20)
                g.ring((x,side*42.6,22.7),Y,2.39,1.487,.757,w['Saffron'],24)
                self.attach(g,'Radiator / pivot '+name+str(row+1),'tight','FRAME',.06)
                # Closed secondary circuit for each eight-leaf bank.
                h=Parts()
                for lane in (-1.,1.):
                    points=[V(drive10.leaf_station(row,k,side))+V((lane*.389,0,.18)) for k in range(8)]
                    self.pipe(h,points,.172,w['Corundum' if lane<0 else 'Turquoise'],8)
                    for k,p in enumerate(points):
                        self.joint(h,p,points[1]-points[0],.18,F[8])
                        h.rod(p,p+V((lane*1.26,.01,.084)),.111,w['Nickel'],7)
                    if lane>0:
                        p=points[-1]
                        h.rod(p,p-V((.778,0.,0.)),.173,F[0],9)
                self.attach(h,'Radiator / hairpin '+name+str(row+1),f'wing-{name}{row}','COLD')

    def seals(self,frames):
        # Machined dogged doorways. A 2.9 m axial opening serves independently
        # isolatable pressure sections. No intact partition inside its aperture.
        w=self.tint
        for mode,label,(x,y,z),part in self.plan.doors:
            d=int(label[:2]) if mode!='BYPASS' else 7
            i=int(label[3:5])-1 if mode!='BYPASS' else int(label[-1])
            base=frames[d,i]
            g=Parts();m=Parts()
            if mode=='LADDER':
                for q in (-1.,1.):
                    g.box((x,y+q*1.8,z+.021),(3.793,.093,.129),w['Saffron'])
                    for j in range(5):
                        g.box((x+(j-2)*.594,y+q*1.8,z+.09),(.227,.119,.027),F[6])
                for x1 in (-1.93,1.93):
                    g.box((x+x1,y,z+.022),(.122,3.79,.13),w['Brass'])
                self.attach(g,label+' / ladder coaming',base,'HATCH',.015,tag=label)
                continue
            axial=mode!='ROOM'
            hall=mode=='SPINE'
            seat=V((x,y,z))
            norm=V((1.,0.,0.)) if axial else V((0.,1. if y<0 else -1.,0.))
            edge=V((0.,1.,0.)) if axial else V((1.,0.,0.))
            vert=V((0,0,1))
            hw=1.45 if hall else 1.145 if not axial else .663
            height=3.055 if hall else 2.768
            def pt(a,h,v):return seat+norm*a+edge*h+vert*v
            def thick(a,h,v):return (a,h,v) if axial else (h,a,v)
            def trim(t,wide,high,cut,foot):
                return [pt(t,h,v) for h,v in [(-wide+cut,foot),(wide-cut,foot),(wide,foot+cut),
                             (wide,high-cut),(wide-cut,high),(-wide+cut,high),(-wide,high-cut),(-wide,foot+cut)]]
            def border(t,wide,high,cut,foot,wall,depth,mat):
                blocks=[trim(t+delta,wide-shrink,high-shrink,cut-.38*shrink,foot+shrink*.23)
                        for delta,shrink in [(0,0),(depth,0),(depth,wall),(0,wall)]]
                faces=[]
                for j in range(4):
                    for k in range(8):
                        i0=j*8+k;i1=j*8+(k+1)%8
                        face=(i0,i1,(i1+8)%32,(i0+8)%32)
                        faces.append(face if (axial or y>0) else tuple(reversed(face)))
                g.geo(sum(blocks,[]),faces,mat)
            border(-.13,hw+.104,height+.124,.291,.017,.157,.275,F[8])
            if not self.fast:
                border(.127,hw+.12,height+.141,.314,.025,.063,.063,w['Ceramic'])
                border(-.152,hw-.032,height+.044,.26,.021,.051,.299,F[6])
                g.box(pt(.179,0,height+.016),thick(.06,hw*1.36,.114),F[2])
                g.box(pt(.219,0,height+.016),thick(.033,.53,.044),w['Flow'])
                for side in (-1.,1.):
                    for level in (.367,1.,2.,height-.311):
                        g.rod(pt(-.214,side*hw,level),pt(.206,side*hw,level),.073,w['Brass'],7)
                    g.box(pt(.184,side*(hw+.166),1.361),thick(.166,.232,.724),F[0])
                    g.box(pt(.272,side*(hw+.166),1.467),thick(.05,.176,.336),w['Cobalt'])
                    g.box(pt(.312,side*(hw+.166),1.564),thick(.044,.128,.056),w['Flow'])
                # The local isolator sits above the threshold, keeping the
                # service loop and its flexible gland outside the walking lane.
                self.pipe(g,[pt(.227,hw+.166,1.693),pt(.227,hw+.166,height+.28),
                             pt(.227,hw*.426,height+.28),pt(.092,hw*.426,height+.331)],.028,w['Brass'],6)
            closing=(mode=='ROOM') or (hall and d==7 and i==7)
            if axial and not closing and not self.fast:
                # Other vestibules are latched open. The paired telescoping
                # panels are visible in the pockets behind the reveal.
                for sig in (-1.,1.):
                    for j in range(2):
                        dx=.101*j-.06
                        h=(hw+.169+.318*hw*.5+.068*j)*sig
                        g.box(pt(dx,h,height*.489),thick(.083,.324*hw,height*.973),F[2])
                        g.box(pt(dx-.041,h,height*.62),thick(.028,.235*hw,height*.434),w['Ceramic'])
                    g.box(pt(-.134,(hw-.139)*sig,height*.518),thick(.072,.061,height*.772),w['Brass'])
                    g.rod(pt(-.046,(hw-.13)*sig,height+.266),pt(-.046,(hw+.386)*sig,height+.266),.068,F[8],7)
            if closing:
                for half in (-1.,1.):
                    panel=Parts()
                    panel.box(pt(0.,hw*(.489 if hall else .482)*half,height*.497),thick(.095,hw*.975,height*.986),F[2])
                    if not self.fast:
                        panel.box(pt(.053,hw*.485*half,height*.345),thick(.052,hw*.847,height*.58),w['Ceramic'])
                        panel.box(pt(.056,hw*.485*half,height*.73),thick(.075,hw*.79,height*.116),F[5])
                        panel.box(pt(.095,hw*.49*half,height*.595),thick(.015,hw*.715,.074),w['Saffron'])
                        for j in range(4):
                            panel.box(pt(.095,hw*(.17+.10*j)*half,height*.196),thick(.018,.056,.221),F[0])
                        for h in (.09,.874):
                            panel.box(pt(.091,hw*h*half,height*.487),thick(.078,.046,height*.848),F[8])
                    if hall:
                        # Keep the sliding cassette on the dry side of the
                        # pressure web. The panels clear the service rail by
                        # 17 mm. Only their lateral stroke is animated.
                        if label=='07-08-X':
                            panel.pts=[V(p)+V((.505,0,.06)) for p in panel.pts]
                        leaf=self.attach(panel,label+' / pressure leaf',base,'HATCH',.014)
                        if not self.fast:
                            for t,amp in [(22.63,0),(22.83,.045),(23.72,.942),(23.87,1.)]:
                                pos(leaf,edge*(amp*half*hw*1.061),1+60*t)
                    else:
                        offset=len(g.pts)
                        g.pts.extend(panel.pts)
                        materials=list(panel.mat)
                        for face,idx in zip(panel.faces,panel.ids):
                            g.faces.append(tuple(k+offset for k in face))
                            g.ids.append(g.mat.setdefault(materials[idx],len(g.mat)))
            obj=self.attach(g,label+' / isolation door',base,'HATCH',.012,tag=label)
            obj['Function']=mode;obj['Opening width']=hw*2-.112
            self.ports+=1
