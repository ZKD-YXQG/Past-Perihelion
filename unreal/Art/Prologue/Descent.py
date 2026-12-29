"""Black box clock. Metres, radians, seconds relative to *first* frost contact.
The upper-atmosphere flight is condensed to screen time. This is an art-directed
approach with an analytic velocity, followed by a single passive ground slide.
"""
from math import sin,cos,exp,radians
import numpy as np
RANGE=177.
STOP_TIME=4.71
EXPONENT=2.36
ENTRY=14.32
GROUND_CUT=2.32
OVERHEAD=ENTRY-GROUND_CUT
PITCH=radians(7.5)
BANK=radians(10.5)
V0=RANGE*EXPONENT/STOP_TIME
def rotation8(a):
    x,y,z=a
    return np.array(((cos(y)*cos(z),sin(x)*sin(y)*cos(z)-cos(x)*sin(z),cos(x)*sin(y)*cos(z)+sin(x)*sin(z)),
                     (cos(y)*sin(z),sin(x)*sin(y)*sin(z)+cos(x)*cos(z),cos(x)*sin(y)*sin(z)-sin(x)*cos(z)),
                     (-sin(y),sin(x)*cos(y),cos(x)*cos(y))))
def attitude(s):
    if s<0:
        # Constant roll inherited from orbital coast. Air torque takes the
        # pitch out of the dive after interface with a damped angular rate.
        t=ENTRY+s
        start=radians(17.4);k=.628
        amplitude=(PITCH-start-start*.1*ENTRY)/(1.-exp(-k*ENTRY)-k*ENTRY)
        pitch=start+amplitude*(1.-exp(-k*t))+(start*.1-k*amplitude)*t
        return BANK*(10.+t)/(10.+ENTRY),pitch,0.
    # Damped torsion at the service spine, settling to the exact UE transform.
    torsion=sin(s*5.21)*exp(-1.834*s)*max(0.,1.-s/STOP_TIME)**2
    return BANK+.023*torsion,PITCH+.014*torsion,-.0017*torsion
AT_REST=np.array((12.21,-5.,3.2))-rotation8(attitude(STOP_TIME))@np.array((12.21,-49.1,1.9))
def distance_to_stop(s):
    if s>=0:return RANGE*max(0.,1.-s/STOP_TIME)**EXPONENT
    # Integrate a strictly decreasing entry speed. Do not re-time the
    # resulting curve or duplicate a sample on either side of the cut.
    return RANGE-V0*s+31017.*(-s/ENTRY)**3.82

def forward_speed(s):
    if s>=0:return V0*max(0.,1.-s/STOP_TIME)**(EXPONENT-1.)
    return V0+(31017.*3.82/ENTRY)*(-s/ENTRY)**2.82

def altitude(s,height):
    if s>=0:return height*max(0.,1.-s/STOP_TIME)**2.29
    return height-s*height*2.29/STOP_TIME+.693*s*s+11044.*(-s/ENTRY)**3.82

def origin8(s,height):
    return AT_REST+np.array((-distance_to_stop(s),min(0.,s)*.87,altitude(s,height)))

def clock8(t,shot_duration,fps=60):return t*(shot_duration-1./fps)

def coast_bank(seconds):
    end=attitude(-ENTRY)
    return tuple(u*seconds/10. for u in end)
def graze_eye(seconds):
    # A dolly on a single tangent. No ease-in, orbit or rack zoom.
    eye=(202.-27.4*seconds,-716.+29.3*seconds,123.-5.74*seconds)
    aim=(30.-9.67*seconds,-21.3-1.17*seconds,8.-.51*seconds)
    return eye,aim,32.3,6.41-.76*seconds
def breach_eye(seconds):
    # Authored in the pump's frame, clear of the folding port hinges.
    eye=(81.47-13.1*seconds,-114.+1.307*seconds,14.55-2.618*seconds)
    aim=(24.77-3.84*seconds,0.,1.37)
    return eye,aim,33.8,4.29-.81*seconds
def coast_eye(seconds):
    return ((-619.+27.8*seconds,-442.-6.9*seconds,93.-2.9*seconds),
            (-24.+.3*seconds,-13.+.5*seconds,-8.+.17*seconds),30.5,-3.42-.63*seconds)
def flight_eye(seconds):
    # Translate with the inertial centre. The same pass moves from a rear
    # three-quarter view to broadside. The vehicle sets the apparent speed.
    return ((-341.+37.5*seconds,-511.-3.114*seconds,64.+7.72*seconds),
            (-21.+4.12*seconds,-8.,-6.3-.929*seconds),30.5,-9.72+1.28*seconds)
def transfer_eye(seconds):
    """Fourteen-second unpowered approach with one tangent at entry.
    The tracking speed increases monotonically. There is no brake in orbit.
    """
    u=seconds/14.
    tangent=14.*(u**4-u)/3.
    packet=[]
    for a,b,c,d in zip(coast_eye(0.),coast_eye(10.),flight_eye(0.),flight_eye(1.)):
        assert np.allclose(b,c)
        mean=(np.array(b)-np.array(a))/14.
        offset=np.array(d)-np.array(c)-mean
        v=np.array(a)+mean*seconds+tangent*offset
        packet.append(float(v) if v.ndim==0 else tuple(v))
    return tuple(packet)
def drift_seconds(t):return t*(3./7.+t/49.)

def ground_eye(seconds):
    # Slow, ground-fixed lateral truck. No lens breathing or pan follow
    # at the moment of impact, so the skid reads on the stationary skyline.
    return ((154.-17.442*seconds,-233.+1.54*seconds,27.+.41*seconds),
            (-25.+10.143*seconds,48.,49.-2.71*seconds),22.81,-2.829+.48*seconds)
def audit_motion():
    ts=np.arange(-round(ENTRY*60),round(7.68*60),dtype='f8')/60.
    v=np.array([forward_speed(t) for t in ts])
    assert (v>=0).all() and np.max(np.diff(v))<=1.e-9
    assert abs(distance_to_stop(0)-177.)<1.e-8
    assert abs(forward_speed(-1.e-7)-forward_speed(1.e-7))<.0001
    assert np.allclose(coast_bank(10.),attitude(-ENTRY))
    assert np.allclose(np.array(coast_bank(9.999)),np.array(attitude(-ENTRY-.001)),atol=1.e-6)
    for a,b in zip(coast_eye(10.),flight_eye(0.)):assert np.allclose(a,b)
    assert np.allclose(origin8(STOP_TIME,64.),AT_REST)
    checks={}
    for fn,n in [(graze_eye,12),(breach_eye,10),(coast_eye,10),(flight_eye,12),(ground_eye,10)]:
        samples=[fn(i/60.) for i in range(n*60)]
        speed=np.linalg.norm(np.diff([p[0] for p in samples],axis=0),axis=1)*60.
        assert np.ptp(speed)<1.e-7 and len({p[2] for p in samples})==1
        checks[fn.__name__]=round(float(speed.mean()),5)
    path=[transfer_eye(i/60.) for i in range(841)]+[flight_eye(1./60.)]
    v=np.diff([o[0] for o in path],axis=0)*60.
    assert np.diff(np.linalg.norm(v,axis=1)).min()>-1.e-6
    assert np.linalg.norm(v[-1]-v[-2])<.057
    assert all(np.allclose(a,b) for a,b in zip(path[-2],flight_eye(0.)))
    assert np.allclose(coast_bank(drift_seconds(14)),attitude(-ENTRY))
    return checks
if __name__=='__main__' and '__file__' in globals() and __file__.endswith('Descent.py'):
    print('LINEAR DOLLIES m/s',audit_motion(), 'terminal m/s',V0)
