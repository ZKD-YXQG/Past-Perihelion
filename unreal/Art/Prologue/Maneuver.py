"""Mechanical hardpoints and vector bells, built once for UE and Cycles.
The actual outlet plane (depth zero) is the locator used by the flight code.
"""
# SPDX-License-Identifier: MIT
if str(arts) not in sys.path:sys.path.insert(0,str(arts))
import Propulsion as drive10

def pod10(parent,materials,port,rich=False):
    tip=V(port['at']);axis10=V(port['axis'])
    u=V((1.,0.,0.));v=axis10.cross(u)
    radius=port['radius']
    along=-12.2 if axis10.y else -11.
    def at(t=0.,a=0.,b=0.):return tip+t*axis10+a*u+b*v
    def out(t,r,f):return at(t,r*radius*cos(f),r*radius*sin(f))
    graphite,white,teal,oxide,crimson,glass,carbon,fibre,silver,redcoating,amber,fin=materials
    p=Parts()
    def belt(t,r,wide,h,surface,n=32):
        p.ring(at(t),axis10,r*radius,wide,h,surface,n)
    def revolved(profile,surface,n=32):
        p.lathe(tip,axis10,[(t,r*radius) for t,r in profile],surface,n,True)
    # The annular boss is keyed into a tapered saddle below the skin.
    def form(depth,extent,width,chamfer):
        c=chamfer;a=extent;b=width
        return [at(depth,x,y) for x,y in [(a,-b+c),(a,b-c),(a-c,b),(-a+c,b),
                           (-a,b-c),(-a,-b+c),(-a+c,-b),(a-c,-b)]]
    def housing(t0,x,y,c,t1,s,f,mat):
        first=form(t0,x,y,c);last=form(t1,s,f,c*.79)
        sides=[(j,(j+1)%8,8+(j+1)%8,8+j) for j in range(8)]
        p.geo(first+last,sides+[tuple(reversed(range(8))),tuple(range(8,16))],mat)
    housing(along,8.25,5.84,2.43,-6.91,8.02,5.75,graphite)
    housing(-6.92,8.15,5.92,2.41,-5.8,7.7,5.44,white)
    housing(-5.82,7.531,5.412,2.1,-5.264,7.28,5.308,carbon)
    housing(-5.28,7.23,5.26,2.19,-4.072,6.575,4.852,teal)
    housing(-4.084,6.57,4.86,2.05,-3.85,6.48,4.75,silver)
    # Recessed gimbal, ceramic throat and rolled lip. The central bore is dark
    # when the valve is closed. Only the separate UE plume supplies light.
    belt(-3.76,1.269,.357,.48,carbon)
    belt(-3.541,1.206,.184,.156,oxide)
    revolved([(-3.854,.99),(-3.46,1.104),(-2.91,1.124),(-2.618,.983),
              (-2.49,.814),(-2.76,.69),(-3.51,.6),(-3.854,.6)],graphite)
    revolved([(-3.73,.683),(-2.112,.708),(-1.11,.848),(-.12,1.),(0.,1.),
              (0.,.928),(-1.09,.743),(-2.68,.482),(-3.73,.41)],carbon,40)
    belt(-.146,1.025,.136,.293,silver,40)
    belt(-2.81,.515,.182,.238,fin,28)
    belt(-3.264,.448,.052,.069,oxide,28)
    p.rod(at(-3.84),at(-3.713),radius*.50,carbon,24)
    # Four laminated jaws, a flex feed on each trunnion and longitudinal
    # ceramic scales. All link segments terminate on a physical part.
    for j in range(16):
        f=tau*j/16
        def row(t,r,w):
            return [out(t,r,f-w),out(t,r+.05,f-w),out(t,r+.05,f+w),out(t,r,f+w)]
        p.geo(row(-2.63,.69,.171)+row(-.293,.965,.172),
              [(0,3,2,1),(4,5,6,7)]+[(k,(k+1)%4,(k+1)%4+4,k+4) for k in range(4)],silver if j%4==1 else graphite)
        if not j%2:
            p.rod(out(-3.67,1.125,f),out(-2.628,1.096,f),.144,white,7)
        if rich:
            p.rod(out(-3.838,1.234,f),out(-3.37,1.234,f),.069,white,7)
            p.rod(out(-.249,1.011,f),out(-.003,1.011,f),.032,white,7)
    for side in (-1.,1.):
        for k in (-1,1):
            p.rod(at(-4.241,side*5.52,k*2.434),at(-3.581,side*5.52,k*2.434),.419,graphite,10)
            p.rod(at(-3.893,side*5.52,k*2.434),at(-2.84,side*radius*1.003,k*.824),.253,silver,8)
            p.rod(at(-3.93,side*5.902,k*1.164),at(-3.789,side*5.902,k*1.164),.143,amber,8)
        p.rod(at(-3.715,side*5.913,-1.13),at(-3.715,side*5.913,1.13),.133,oxide,thick=.283)
        p.cable([at(-3.88,side*4.87,1.95),at(-3.237,side*5.167,1.731),
                 at(-2.813,side*4.866,1.29),at(-2.856,side*radius,.268)],.128,oxide,8)
        p.rod(at(-4.153,side*5.212,-.359),at(-4.153,side*5.212,.359),.72,graphite,12)
        for k in (-1,1):
            p.rod(at(-6.6,side*7.966,k*2.252),at(-11.,side*8.212,k*2.252),.198,silver,8)
        # Outer hard stops are integral to the attachment plate.
        p.rod(at(-6.95,side*7.93,-2.23),at(-6.95,side*7.93,2.23),.253,oxide,thick=.314)
    result=p.put('RCS / '+port['id'],parent,.029 if rich else 0)
    result['Socket']=port['id'];result['Outlet']=port['at'];result['Exhaust']=port['axis']
    result['Feed']=drive10.inlet(port)
    result['Capacity MN']=port['force']/1.e6
    return result

def attitudes10(parent,materials,rich=False):
    return [pod10(parent,materials,port,rich) for port in drive10.PORTS]
