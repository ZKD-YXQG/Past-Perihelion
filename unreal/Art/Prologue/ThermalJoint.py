"""Relay / folding lamella radiators. The coolant swivel is concentric with
the load trunnion. The external bearings, shaft and root fork are independent
rigid bodies. An apron covers the hot and cold pipes from the exchanger."""
# SPDX-License-Identifier: MIT
def fin12(g,corner,mat,depth):
    # Skewed clipped parallelograms, including the thickness of each edge.
    pts=[V((x,y,z+h)) for h in (-depth*.5,depth*.5) for x,y,z in corner]
    n=len(corner)
    faces=[list(reversed(range(n))),list(range(n,2*n))]
    faces.extend((k,(k+1)%n,n+(k+1)%n,k+n) for k in range(n))
    g.geo(pts,faces,mat)

def trunnion12(shop,circuit,j,side,x):
    w=shop.tint
    a=drive10.LEAF_PITCH[j]
    label=('P' if side<0 else 'S')+str(j+1)
    base=V((x,side*42.6,22.7))
    slope=6.75/drive10.LEAF_STEP
    radial=V((-slope,side*cos(a),sin(a)))
    datum=base+radial*8.96
    case=Parts();axle=Parts();piping=Parts()
    rot=axis('Swivel / '+label,datum,circuit)
    rot['Survey']=label;rot['Bearing origin']=tuple(datum)
    # The outboard two banks accelerate first so their fans open away
    # from the inboard panels. Braking begins before the torque shoes set.
    out=31.241+.169*(2-j)+.032*(side==1)
    end=32.911+.217*(2-j)+.03*(side==1)
    lift=.378+.019*j
    for k in range(77):
        t=k/76.
        kv(rot,'rotation_euler',(side*(a+lift*(1-slide11(t))),0.,0.),1+60*tween(out,end,t))
    for fc in rot.animation_data.action.layers[0].strips[0].channelbags[0].fcurves:
        for key in fc.keyframe_points:key.interpolation='LINEAR'
    # Machined bearings sit on two permanent handed knees.
    def fix(g,p,q,rr,m,n=36):
        g.rod(datum+V((p,0,0)),datum+V((q,0,0)),rr,m,n)
    for sign in (-1,1):
        palm=datum+V((sign*5.64,0,0))
        yoke=V((palm.x,base.y+side*.478,base.z+.219))
        case.rod(yoke,V((x+sign*3.25,side*26.42,13.7)),1.54,F[2],thick=1.62)
        # The fork terminates at the outside of the cylindrical bearing.
        endpt=palm+(yoke-palm).normalized()*1.796
        case.rod(yoke,endpt,1.68,F[0],thick=1.34)
        case.rod(yoke+V((0,0,-1.71)),endpt+V((0,0,-.67)),.616,F[8],12)
        case.rod(yoke+V((.578*sign,0,.381)),endpt+V((.578*sign,0,.381)),.164,w['Brass'],10)
        case.ring(palm,X,2.091,.888,2.12,F[2],64)
        for c in (-.898,.898):
            location=palm+V((c,0,0))
            case.ring(location,X,2.184,.967,.228,w['Ceramic'],64)
            for k in range(18):
                angle=k*tau/18.
                p=location+V((c*.166,1.839*cos(angle),1.839*sin(angle)))
                case.rod(p,p+V((c*.162,0,0)),.103,F[8],6)
        case.ring(palm,X,2.152,.109,.318,w['Saffron'],64)
        # Coaxial transfer passages inside the rotating shaft. An annular
        # seal is modelled as two concentric metal faces with radial clearance.
        fix(case,sign*.021,sign*7.898,.504,w['Brass'],36)
        for d in (4.33,6.78):
            axle.ring((sign*d,0,0),X,1.139,.131,.231,F[8],64)
        for d,sz,rr,mat in [(7.11,.428,1.496,F[0]),(7.432,.227,1.354,w['Brass']),(7.69,.236,1.143,F[6])]:
            axle.ring((sign*d,0,0),X,rr,rr-.607,sz,mat,64)
        for k in range(12):
            ang=k*tau/12.
            ax=V((sign*7.573,1.131*cos(ang),1.131*sin(ang)))
            axle.rod(ax,ax+V((sign*.105,0,0)),.076,F[8],6)
        # A low-profile drive track on the inner drum, with witness marks.
        axle.ring((sign*3.74,0,0),X,1.877,.639,.396,w['Saffron'],64)
        axle.ring((sign*3.99,0,0),X,1.893,.805,.085,w['Nickel'],64)
        for k in range(36):
            t=tau*k/36
            axle.box((sign*3.73,1.889*cos(t),1.889*sin(t)),(.292,.108,.173),F[2] if k%6 else w['Ceramic'],(t,0,0))
        m=w['Turquoise'] if sign>0 else w['Corundum']
        # Flexible insulated returns climb from the fixed manifold along the struts.
        turned=V((sign*8.655,-side*3.187,-1.544))
        pts=[base,base+V((1.847*sign,side*.076,.309*sign)),yoke+V((.934*sign,0,0)),
             datum+V((sign*8.651,-side*4.713,-1.815)),datum+turned,datum+V((sign*8.655,0.,0.)),
             datum+V((sign*7.843,0.,0.))]
        shop.pipe(case,pts,.226,m,14)
        case.ring(palm+V((2.421*sign,0.,0.)),X,.376,.211,.217,w['Brass'],20)
    # Shaft faces have a 102 mm radial running gap to the fixed sleeves.
    axle.ring((0,0,0),X,1.101,.496,14.616,w['Nickel'],96)
    axle.ring((0,0,0),X,1.542,.471,7.93,F[2],96)
    for dx in (-3.41,-2.6,-2.147,0.,2.147,2.6,3.41):
        axle.ring((dx,0,0),X,1.634,.131,.122,F[8],64)
    for k in range(18):
        a0=tau*k/18.
        for sign in (-1,1):
            arc12(axle,min(.179*sign,2.091*sign),max(.179*sign,2.091*sign),1.531,1.59,
                  a0,.124,F[0] if k%6 else w['Brass'],5)
    # Wing-local basis. The inner face starts clear of both fixed housings.
    def pt(u,v,z=0.):return V((u-slope*v,side*v,z))
    for sign in (-1.,1.):
        bridge=V((sign*2.936,side*3.04,.0))
        axle.rod((sign*2.936,side*1.367,0),bridge,.699,F[0],thick=.768)
        axle.rod(bridge,pt(5.91*sign,4.381),.684,F[0],thick=.724)
        axle.rod((sign*1.263,side*1.281,.43),pt(3.291*sign,4.13,.331),.249,w['Nickel'],12)
        axle.rod((sign*2.736,side*1.535,-.18),pt(sign*1.326,4.614),.332,F[8],10)
        piping.rod(pt(sign*.344,1.359,.34),pt(sign*.344,4.205,.376),.182,w['Brass'],10)
    baseobj=shop.attach(case,'Rotary union / '+label,circuit,'FIN',.027)
    baseobj['Housing']=label
    def mount(g,name,category='FIN',rounding=.0):
        o=shop.attach(g,label+' / '+name,rot,category,rounding)
        o['Sweep']=label
        return o
    mount(axle,'drive fork',rounding=.012)
    # The new bays share the old sweep and span. The near bay is a short
    # feed cassette. Stiff continuous longerons bridge the expansion gaps.
    steel=w['Nickel'];blue=w['Cobalt'];graphite=F[6]
    ink=alloy('L'+label+' / pyrolytic tile',(.025,.049,.075),.46,.302,3.6,.002,.21,.203)
    ink['slot']=11
    def plate(g,l,r,d,e,z,t,mat,b=.22):
        b=min(b,(r-l)*.31,(e-d)*.31)
        poly=[(l+b,d),(r-b,d),(r,d+b),(r,e-b),(r-b,e),(l+b,e),(l,e-b),(l,d+b)]
        fin12(g,[pt(u,v,z) for u,v in (poly if side==1 else reversed(poly))],mat,t)
    # Leave the same break seams as KeplerWing at stations 2 through 7.
    split=1.5*drive10.LEAF_STEP-8.96
    stops=[3.64,7.03,split]+[split+k*drive10.LEAF_STEP for k in range(1,7)]
    for k,(lo,hi) in enumerate(zip(stops,stops[1:])):
        g=Parts()
        d,e=lo+.135,hi-.135
        plate(g,-7.887,7.887,d,e,0,.43,graphite,.579)
        for sign in (-1,1):
            u=sign*7.69
            g.rod(pt(u,d+.046),pt(u,e-.046),.24,F[0],thick=.43)
            g.rod(pt(u,d+.19,.242),pt(u,e-.19,.242),.075,steel,8)
            g.rod(pt(u,d+.79,-.229),pt(u,e-.791,-.229),.073,steel,8)
            for h in (d+.145,e-.145):
                g.rod(pt(0,h),pt(sign*7.45,h),.355,blue,thick=.638)
                g.box(pt(sign*6.61,h,.309),(.529,.242,.053),w['Saffron'])
            for v in (lo+.334,hi-.331):
                g.box(pt(7.409*sign,v),(.525,.535,.626),F[2])
                g.box(pt(7.409*sign,v,.345),(.391,.194,.081),w['Brass'] if k!=7 else w['Flow'])
            # Exchangeable graphite tiles, silver buses, copper branch lines.
            for z in (1,-1):
                for i in range(3):
                    u=.626+2.252*i
                    l,r=sorted((u*sign,(u+2.171)*sign))
                    plate(g,l,r,d+.442,e-.442,z*.273,.108,ink if (i+k)%4 else F[11])
                    for n in range(1,5):
                        u0=l+(r-l)*n/5
                        g.rod(pt(u0,d+.582,z*.327),pt(u0,e-.582,z*.327),.037,F[2],thick=.027)
                    g.rod(pt(l,d+.431,z*.313),pt(l,e-.431,z*.313),.057,steel if i==0 else blue,thick=.078)
                for h in np.linspace(d+.972,e-.972,5 if k else 3):
                    g.rod(pt(.516*sign,h,.332*z),pt(7.26*sign,h,.332*z),.046,w['Brass'] if h<d+1. else F[2],thick=.048)
                # The cleats are indexed on the central feed and cover the tile lip.
                for v in (d+.987,(d+e)*.5,e-.987):
                    g.box(pt(.346*sign,v,.368*z),(.577,.219,.306),blue)
                    g.rod(pt(.517*sign,v,z*.513),pt(.517*sign,v,z*.587),.067,steel,6)
            if k in (1,4,7):
                g.box(pt(sign*7.723,d+.924,.296),(.352,.962,.191),w['Ceramic'])
                g.box(pt(sign*7.723,d+.921,.392),(.227,.326,.02),w['Flow'] if k==7 else w['Saffron'])
        # Each bay owns its two pipe sections. A failed wing cannot leave
        # metres of unsupported cooling hose visible in the flight view.
        for sg in (-1.,1.):
            mat=w['Corundum' if sg<0 else 'Turquoise']
            g.rod(pt(.337*sg,lo,.341),pt(.337*sg,hi,.341),.157,mat,12)
            for u in (6.91*sg,.351*sg):
                g.rod(pt(u,lo,.046),pt(u,lo+.584,.046),.127,steel,12)
                g.rod(pt(u,hi-.584,.046),pt(u,hi,.046),.127,steel,12)
                if abs(u)<3:
                    g.rod(pt(u,lo,.341),pt(u,lo+.41,.341),.196,steel,12)
                    g.rod(pt(u,hi-.41,.341),pt(u,hi,.341),.196,steel,12)
        if k==7:
            g.rod(pt(-.337,hi-.164,.341),pt(.337,hi-.164,.341),.159,w['Brass'],14)
        segment=mount(g,'panel %02d'%(k+1))
        segment['Wing side']=side;segment['Lane']=j;segment['Bay']=k
    mount(piping,'supply and return','COLD')
