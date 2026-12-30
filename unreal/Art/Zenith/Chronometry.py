"""Asteria / portable clock and its service port. Metres in both masters.
The carrier is visible through Kepler's optical bench, survives in holdover
and sits on the truck that actually delivers the reference to the island.
"""
# SPDX-License-Identifier: MIT
from Fabric import *

case=Finish('Clock / sprayed basalt','152536',.316,.591,1)
lip=Finish('Clock / black chrome','364957',.183,.893,1)
metal=Finish('Clock / swept bevel','8fa5b0',.27,.841,1)
whisker=Finish('Clock / lavender ceramic','958d98',.46,.312)
foil=Finish('Clock / protected gold','eab573',.223,.773,1)
chest=Finish('Clock / baked enamel','c6c4b7',.321,.19)
primer=Finish('Clock / ultramarine','1d3848',.305,.471)
sapphire=Finish('Clock / optical filter','123953',.071,.29,3)
spots=Finish('Clock / cold references','4bcbe4',.239,.173,4)
atom=Finish('Clock / ion response','9bfeff',.197,.161,4)
radio=Finish('Clock / local cell','ff9315',.218,.219,4)
dye=Finish('Clock / varnish','15414a',.296,.491,1)
acrylic=Finish('Clock / black dial','081725',.381,.397)
bus=Finish('Clock / phase carrier','5cfef1',.207,.192,10)
caseSet='42  /  A07 optical frequency reference'
def peg(p,r,normal=Z):
    cyl(p,normal,r,.66*r,metal,12,r*.14)
    cyl(V(p)+normal*.352*r,normal,r*.491,r*.067,acrylic,6)
def kit(movie=False):
    count=192 if movie else 64
    # Unit is 1.16 metres wide. A black diaphragm on the central axis, the
    # serial address and control cables to the right. The couplers stand
    # clear of the fastener access line on both sides.
    part('ZChrono',group=caseSet)
    piece('Thermally isolated carrier')
    box((.082,0,-.018),(1.156,.924,.216),case,.087,I,4)
    box((.082,0,.017),(1.173,.901,.12),metal,.051,I,3)
    box((.082,0,.047),(1.165,.917,.031),primer,.014,I,3)
    box((.082,0,.094),(1.156,.907,.086),chest,.034,I,3)
    box((.074,0,.136),(1.074,.843,.027),case,.012,I,3)
    for s in [-1,1]:
        tube([(-.373,.446*s,.074),(-.406,.483*s,.034),(-.378,.498*s,-.031),
            (.411,.498*s,-.031),(.44,.483*s,.026),(.417,.446*s,.077)],.0194,lip,16)
        for j in range(10):
            x=-.31+.0628*j
            box((x,s*.454,.005),(.027,.056,.083),case,.007)
        for j in [-1,1]:
            a=V((.082+.484*j,s*.371,.144))
            box(a,(.064,.063,.031),primer,.012,rz(45))
            peg(a+Z*.019,.015)
            for dx in [-1.,1.]:
                box(a+X*.036*dx,(.0061,.021,.0061),foil)
        box((.554,.271*s,.165),(.121,.177,.042),lip,.009)
        for j in range(8):box((.553,(.211+.0164*j)*s,.188),(.094,.0063,.008),metal,.002)
        box((.424,.322*s,.159),(.058,.137,.028),paint,.009)
        for j in range(2):peg((.424,s*(.283+.061*j),.174),.0091)
    for x in [-.475,.637]:
        for y in [-.218,.218]:
            cyl((x,y,.03),X,.075,.059,lip,32,.009)
            cyl((x,y,.03),X,.062,.062,foil,28,.006)
    piece('Oven stack / radial collector')
    for z,r,w,d,m in [(.139,.453,.017,.043,lip),(.164,.441,.019,.041,metal),
            (.184,.422,.052,.063,case),(.212,.407,.041,.016,chest),
            (.224,.419,.023,.012,lip),(.231,.392,.016,.011,foil),
            (.235,.378,.008,.008,metal),(.247,.364,.018,.029,case),
            (.262,.358,.011,.0049,spots),(.25,.352,.008,.014,lip),
            (.212,.333,.052,.017,acrylic),(.239,.295,.014,.037,foil),
            (.247,.286,.009,.032,case),(.235,.269,.013,.044,metal),
            (.253,.256,.011,.041,lip)]:
        ring((0,0,z),Z,r,w,d,m,count,min(w,d)*.17)
    cyl((0,0,.166),Z,.391,.029,acrylic,count,.004)
    for j in range(20):
        a=rz(j*18)
        box(a@V((.419,0,.189)),(.042,.054,.051),primer if j%5 else paint,.006,a)
        peg(a@V((.42,0,.217)),.009)
        for k in [-1,1]:
            box(a@V((.394,k*.042,.224)),(.022,.0038,.007),metal,.001,a)
    for j in range(72 if movie else 36):
        a=rz(j*(5 if movie else 10))
        box(a@V((.366,0,.24)),(.029,.011,.0223),primer if j%4 else foil,.0018,a)
    for j in range(120 if movie else 60):
        a=rz(j*(3 if movie else 6))
        tall=j%(10 if movie else 5)==0
        box(a@V((.321,0,.222)),(.033 if tall else .017,.0047 if tall else .0021,.0042),
            radio if j==0 else chest if tall else metal,.00071,a)
    piece('Optical transfer and insulation')
    cyl((0,0,.184),Z,.224,.014,sapphire,count,.003)
    for j in range(12):
        a=rz(30*j+15)
        box(a@V((.203,0,.234)),(.071,.071,.104),dye,.008,a,2)
        box(a@V((.203,0,.289)),(.052,.032,.007),lip,.002,a)
        box(a@V((.212,0,.294)),(.021,.016,.004),spots if j%3 else radio,.001,a)
        cyl(a@V((.161,0,.248)),a@X,.022,.031,foil,24,.0027)
        cyl(a@V((.149,0,.248)),a@X,.015,.022,sapphire,24,.0037)
        if movie:
            for k in [-1,1]:
                tube([a@V((.228,k*.021,.276)),a@V((.243,k*.021,.295)),
                    a@V((.253,k*.033,.294)),a@V((.263,k*.037,.232))],.00241,copper,8)
                peg(a@V((.193,k*.026,.288)),.0042)
    for j in range(4):
        a=rz(j*90)
        box(a@V((.198,0,.218)),(.113,.027,.026),metal,.0042,a)
        for m in range(5):
            cyl(a@V((.155+m*.012,0,.244)),a@X,.021,.0072,foil if m%2==0 else lip,24,.0017)
    for i in range(5):
        ring((0,0,.201+i*.012),Z,.118+i*.003,.0041,.0087,
             [primer,foil,copper,lip,metal][i],count,.0011)
    cyl((0,0,.202),Z,.115,.023,acrylic,count,.003)
    for z,r,m in [(.217,.079,lip),(.228,.073,foil),(.235,.054,sapphire),(.246,.043,atom)]:
        cyl((0,0,z),Z,r,.012,m,64,.002)
    for i in range(4):
        a=rz(90*i+45)
        tube([a@V((.165,0,.197)),a@V((.154,0,.249)),a@V((.119,0,.269)),
            a@V((.077,0,.269)),a@V((.066,0,.246))],.0048,metal,12)
    for z,r,m in [(.259,.04,lip),(.272,.033,foil),(.281,.024,sapphire)]:
        ring((0,0,z),Z,r,.008,.01,m,48,.0011)
    sphere((0,0,.283),(.014,.014,.027),atom,28,16)
    piece('Manual holdover and umbilical')
    box((.541,0,.179),(.174,.328,.069),acrylic,.016)
    box((.541,0,.213),(.163,.312,.021),metal,.009)
    box((.541,0,.228),(.146,.304,.018),case,.007)
    for i in range(3):
        p=V((.543,.067-.067*i,.243))
        box(p,(.114,.051,.016),lip,.004)
        cyl(p+V((-.032,0,.014)),Z,.017,.012,metal,20,.003)
        cyl(p+V((-.032,0,.021)),Z,.013,.005,radio if i==2 else spots,20,.001)
        box(p+V((.019,0,.01)),(.053,.022,.012),acrylic,.004)
        for j in range(4):box(p+V((j*.0117+.002,0,.017)),(.0057,.014,.004),foil)
    for dy in [-1,1]:
        for x in [.488,.593]:peg((x,dy*.127,.239),.008)
    for j in range(5):
        a=rz(43.+j*3)
        tube([a@V((.407,0,.161)),a@V((.451,0,.182)),a@V((.497,0,.179)),
            V((.421,.237-.012*j,.161)),V((.478,.167-.009*j,.154))],.0049,foil if j<3 else paint,11)
    part('ZIndex',group=caseSet)
    piece('Holdover / phase bezel')
    ring((0,0,.261),Z,.318,.017,.014,lip,count,.003)
    for j in range(30):
        a=rz(j*12.)
        box(a@V((.318,0,.268)),(.012,.0229,.0073),bus if j%5 else spots,.0013,a)
    for s in [1,-1]:
        box((0,s*.312,.281),(.016,.066,.011),foil,.003)
        box((0,s*.332,.288),(.008,.032,.006),radio,.002)
    part('ZProbe',group=caseSet)
    piece('Synchronisation plug / spring jaws')
    for x,r,l,m in [(-.16,.151,.29,case),(-.038,.193,.089,metal),(.05,.166,.101,chest),
            (.113,.178,.034,paint),(.174,.134,.079,metal),(.239,.104,.069,bus)]:
        cyl((x,0,0),X,r,l,m,32,.012)
    for j in range(6):
        a=rx(60.*j)
        box(a@V((-.199,0,.144)),(.178,.059,.027),primer,.009,a)
    part('ZLine',group=caseSet)
    piece('Fibre / seven core')
    cyl((.5,0,0),X,.063,.999,primer,12)
    for i in range(4):
        a=rx(90*i)
        cyl(a@V((.5,0,.061)),X,.011,.999,paint if i%2 else foil,6)
    cyl((.045,0,0),X,.074,.057,metal,12)
    cyl((.077,0,0),X,.075,.016,bus,12)
    part('ZSyncDock',group=caseSet)
    piece('Distribution / slip contact')
    ring((0,0,5.746),Z,2.517,.314,.271,lip,52,.041)
    ring((0,0,5.746),Z,2.698,.193,.197,paint,52,.039)
    ring((0,0,5.746),Z,2.809,.093,.104,bus,52,.014)
    for i in range(32):
        a=rz(i*11.25)
        box(a@V((2.41,0,5.89)),(.199,.133,.057),metal,.012,a)
        peg(a@V((2.41,0,5.926)),.048)
