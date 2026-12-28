"""Asteria • cryogenic return pump. +Z faces the inspection port.
Coordinates are multiples of the pressure lip radius. Parts is provided by
Machinery. The same impeller master is instanced in both aft fairings.
"""
# SPDX-License-Identifier: MIT

def shroud8(F, mount, fine=True):
    shell, rotor, saddle, feed = Parts(), Parts(), Parts(), Parts()
    def pos8(r, angle, z):
        return V((r*cos(angle), r*sin(angle), z))
    def hoop(profile, slot, steps=112, obj=shell):
        obj.lathe((0,0,0), Z, profile, F[slot], steps, True)
    def shoe(obj,low,high,a,w,z,h,slot,shear=0.,segments=4,taper=1.):
        # Positive winding, including the floor of each recessed key.
        pts=[]; faces=[]
        for i in range(segments+1):
            t=i/segments-.5
            for r,p,top in [(low,t*w,0),(high,shear+t*w*taper,0),(high,shear+t*w*taper,h),(low,t*w,h)]:
                pts.append(pos8(r,a+p,z+top))
        for i in range(segments):
            for j in range(4):
                p=4*i+j; q=4*i+(j+1)%4
                faces.append((p,p+4,q+4,q))
        faces.extend(((0,1,2,3),(-4+len(pts),-1+len(pts),-2+len(pts),-3+len(pts))))
        obj.geo(pts,faces,F[slot])
    # Jacket, gasket, stand-off cup and the recurved rolled exit.
    hoop([(-.303,.813),(-.227,.992),(-.067,.998),(-.04,.975),(-.035,.76),(-.202,.682),(-.303,.651)],2)
    hoop([(-.14,.977),(-.123,1.),(-.063,1.),(-.052,.972),(-.052,.951),(-.14,.951)],8)
    hoop([(-.065,.927),(-.025,.937),(.02,.933),(.033,.894),(.033,.833),(-.035,.805),(-.065,.801)],6)
    hoop([(-.105,.827),(-.052,.828),(-.021,.817),(.021,.81),(.032,.797),(.032,.784),(.026,.766),(-.008,.732),(-.061,.711),(-.102,.707)],8)
    hoop([(-.193,.72),(-.085,.721),(-.06,.713),(-.056,.702),(-.166,.665),(-.197,.636)],6)
    hoop([(-.049,.742),(-.036,.756),(-.033,.723),(-.047,.717)],3)
    hoop([(-.048,.725),(-.045,.728),(-.04,.722),(-.042,.718)],10)
    hoop([(.022,.849),(.037,.849),(.037,.839),(.023,.839)],3)
    # A full spiral fan. Camber and decreasing pitch, radial tip gap.
    for k in range(27):
        base=tau*k/27
        pts=[]; faces=[]
        for j in range(10):
            t=j/9
            r=.171+.522*t
            a=base+.411*t**1.56-.062*t
            depth=-.11+.035*(1-t)**1.7
            wide=.19-.045*t
            for edge,dz in ((-.47,-.014),(.51,-.063),(.56,-.047),(.14,-.014),(-.28,.002),(-.52,0)):
                pts.append(pos8(r,a+edge*wide,depth+dz))
            if j:
                for l in range(6):
                    o=(j-1)*6+l;e=(j-1)*6+(l+1)%6
                    faces.append((o,e,e+6,o+6))
        faces.extend((tuple(reversed(range(6))),tuple(range(54,60))))
        rotor.geo(pts,faces,F[8 if k%9 else 3])
        if fine:
            for j in range(9):
                p=pts[6*j+5];q=pts[6*(j+1)+5]
                rotor.rod(p,q,.0032,F[0],5)
        # Nine polished witness tips coincide with the vane index sensors.
        if k%3==0:shoe(feed,.734,.767,base+.332,.088,-.011,.016,7,0,4)
    rotor.lathe((0,0,0),Z,[(-.298,.204),(-.147,.265),(-.087,.263),(-.036,.229),(-.024,.191)],F[2],80)
    for r,h,m in ((.247,-.047,8),(.233,-.034,3),(.211,-.022,6),(.168,-.011,8),(.142,-.004,0)):
        rotor.ring((0,0,h),Z,r,.019,.022,F[m],80)
    rotor.lathe((0,0,0),Z,[(-.027,.146),(.006,.134),(.029,.111),(.054,.076),(.066,.031)],F[8],80)
    for i in range(6):
        a=i*tau/6
        rotor.rod(pos8(.189,a,-.03),pos8(.189,a,-.005),.0107,F[1 if not i else 8],6)
        shoe(rotor,.041,.11,a+.29,.32,.004,.031,6,.14,5,.42)
    # Paired feed lines and radiused castings. Indicator slots are recessed
    # behind their outer guards. The cover can be removed as one object.
    for k in range(12):
        a=k*tau/12
        shoe(saddle,.85,.986,a,.455,-.071,.107,1 if k not in (1,7) else 3,.049,9,.965)
        shoe(saddle,.877,.984,a+.039,.412,.032,.013,2,.027,8,.943)
        shoe(saddle,.886,.966,a+.044,.391,.045,.011,8 if k%3==2 else 1,.019,8,.894)
        shoe(feed,.793,.854,a+.237,.063,.018,.037,0,.045,3)
        shoe(feed,.807,.831,a+.249,.028,.05,.012,10 if k%3==2 else 8,.026,2)
        for j in (-1,1):
            at=a+.05+.13*j
            saddle.rod(pos8(.92,at,.042),pos8(.92,at,.059),.024,F[0],12)
            saddle.rod(pos8(.92,at,.053),pos8(.92,at,.067),.017,F[8],6)
            if fine:saddle.rod(pos8(.92,at,.062),pos8(.92,at,.068),.008,F[6],6)
        shoe(feed,.901,.953,a+.044,.121,.05,.009,6,.014,3)
        for j in range(4):
            shoe(feed,.909,.951,a+.006+.025*j,.016,.058,.008,3 if k%3==1 and j==2 else 8,.015,1)
        if fine:
            for step in range(6):
                shoe(feed,.825,.834,a-.193+step*.066,.027,.028,.011,1 if not step else 8,0.,2)
        for j in (-1,1):
            at=a+.31+.017*j
            feed.rod(pos8(.974,at,-.192),pos8(.974,at,-.013),.011,F[3 if j==1 else 8],9)
    src=[]
    for obj,label,r in [(shell,'Diffuser lining',.003),(rotor,'Turbine · 27',.001),(saddle,'Retaining shoes',.003),(feed,'Thermal sensors',.0007)]:
        src.append(obj.put('K12 • '+label,mount,r if fine else 0,2))
    return src
