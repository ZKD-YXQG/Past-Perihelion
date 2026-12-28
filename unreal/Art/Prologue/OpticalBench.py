"""The same collimator is present at commissioning and on emergency power."""
# SPDX-License-Identifier: MIT
from math import atan2
def projector8():
    # Dimensions in metres in the projector's frame. The optical shutters
    # move outside the rising beam and seat under the annular cover.
    p=Parts();lead=Parts();pins=Parts()
    for z,r,w,h,material8 in [(-.011,.249,.007,.023,copper),(.007,.237,.018,.009,bronze),
                            (.016,.222,.011,.012,black),(.032,.206,.006,.008,bright),
                            (.041,.193,.009,.004,porcelain),(.037,.157,.016,.012,bronze),
                            (.043,.144,.005,.007,bright),(.032,.094,.007,.004,black)]:
        p.ring((0,0,z),Z,r,w,h,material8,140)
    def phase(t):return smooth((t*sec-first+.088)/.714)
    def slotpos(a,r,z):return V((cos(a)*r,sin(a)*r,z))
    for i in range(72):
        a=tau*i/72.
        p.box(slotpos(a,.188,.044),(.007,.0011,.0018),black if i%3 else nickel8,(0.,0.,a))
        if i%6==0:
            q=slotpos(a,.181,.038)
            pins.ring(q,Z,.007,.0021,.005,bronze,18)
            pins.rod(q,q+V((0.,0.,.0048)),.0041,bright,14)
            pins.box(q+V((0.,0.,.0051)),(.0062,.001,.00051),black,(0,0,2.*a))
        p.box(slotpos(a,.128,.041),(.012,.003,.004),bronze if i%4 else bright,(0.,0.,a))
    p.put('Azimuth stage / 72 contacts',collar,.00052,1)
    pins.put('Captive fasteners',collar,.00025,1)
    for j in range(12):
        a=tau*j/12
        datum=axis('Flexure %02d'%j,parent=collar)
        datum.rotation_euler.z=a
        tab=axis('Aperture shutter',parent=datum)
        part=Parts()
        # Slice of an iris made from two tapered shells.
        pts=[]
        for z in (.0376,.0395):
            for x,y in ((.0032,.0002),(.008,.0021),(.071,.019),(.092,.014),
                        (.104,-.006),(.054,-.014),(.023,-.006)):
                pts.append((x,y,z))
        faces=[tuple(range(7)),tuple(reversed(range(7,14)))]
        faces.extend((k,(k+1)%7,(k+1)%7+7,k+7) for k in range(7))
        part.geo(pts,faces,graphite if j%2 else seal)
        part.box((.049,.007,.04),(.061,.0008,.0005),bright,(0,0,.193))
        part.box((.067,.001,.040),(.014,.0014,.0006),warm if j%3==0 else dim)
        part.put('Molybdenum shutter %02d'%(j+1),tab,.00031,1)
        kcurve(tab,'location',lambda t:(.049*phase(t),.003*phase(t),-.0026*phase(t)),90)
        kcurve(tab,'rotation_euler',lambda t:(0.,0.,-.287*phase(t)),90)
        # The launch wiring enters a real recess in the pedestal.
        for q in [-1.,1.]:
            pts=[slotpos(a+q*.034,.221,.002),slotpos(a+q*.038,.232,-.016),
                 slotpos(a+q*.038,.233,-.027),slotpos(a+q*.067,.184,-.051)]
            lead.cable(pts,.0022,bronze if q>0 else graphite,9)
    lead.put('Phase wiring',collar)
    if bench_only:return
    # One shaped pulse per fibre, over a continuous low-energy pilot cone.
    # The wavefront climbs the column to the same projected center as the core.
    for j in range(6):
        a=tau*j/6.
        q=Parts();az=axis('Optic %02d'%j,parent=collar);az.rotation_euler.z=a
        flare=lumen7('Structured beam %02d'%j,[(.04,.77,1.),(1.,.51,.173),(.314,.636,1.)][j%3],1.)
        for k in range(12):
            offset=(k-5.5)*.0193
            def strand(f):
                r=.115*(1-f)**2+.023+f*.023+.0032*sin(12*f+k)
                a0=offset+.496*f+.098*sin(f*6.)+offset*f*4.3
                return slotpos(a0,r,.044+.369*f)
            trace7(q,[strand(t) for t in np.linspace(.0,.934 if k%3 else .99,19)],.00065 if k%4 else .00105,flare)
        q.put('Converging bundle',az)
        kcurve(az,'scale',lambda t:(1.,1.,.0001+.97*gate7(t)),85)
        kcurve(az,'rotation_euler',lambda t:(0.,0.,a+.269*t),76)
        kcurve(emiss(flare),'default_value',lambda t:.0001+gate7(t)*(.51+7.31*exp(-((gate7(t)-.28-.096*j)/.153)**2)),123)
    beam=lumen7('Polar discharge',(.751,.881,1.),5.9)
    phase_ring=Parts()
    for i in range(46):
        a=tau*i/46
        segment7(phase_ring,.223,.228,a,a+.079,0,.003,beam if i%3 else APRICOT,5)
    for i in range(3):
        ring=phase_ring.put('Charge front',collar)
        def travel(t):
            return clamp((sec*t-first-.23-.53*i)/1.56)
        kcurve(ring,'location',lambda t:(0,0,.039+.511*travel(t)),88)
        kcurve(ring,'rotation_euler',lambda t:(0,0,2.9*t+i),60)
        kcurve(ring,'scale',lambda t:(.00002+sin(pi*travel(t))**1.07*(.541+.42*travel(t)),)*3,95)
    light8=light('Optical wake',(.0,0,.061),None,(.251,.661,1.),0,.077,'POINT',parent=collar)
    kcurve(light8.data,'energy',lambda t:gate7(t)*(.387+.92*sin(gate7(t)*pi)),83)
nickel8=bright
projector8()
