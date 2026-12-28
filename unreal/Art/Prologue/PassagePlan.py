"""Deck 07. One deterministic clock and centreline through the 13 s / 14 s splice.
Metres here. The detector beam sits on the approach side of the moving leaf.
"""
from math import atan2, hypot, pi, cos, sin
ENTRY_X=-5.83
WHEEL=.142
STOP=ENTRY_X-1.57
SPEED=1.575
BRAKE=1.12
HALT=7.01
GO_SPEED=1.42
RAMP=.651
BERTH_PITCH=2.642
PASSAGE_END=13.
DOOR_HALF=.88
PAD=ENTRY_X-2.107
PARK=15.96

def ease(q):
    q=min(1.,max(0.,q))
    return q*q*q*(10.+q*(-15.+q*6.))

def approach(s):
    # Tangent entry and a constant-torque run down. Never coast past the scanner.
    before=max(0.,HALT-s)
    return STOP-SPEED*(max(before-BRAKE,0.)+.5*min(before,BRAKE)**2/BRAKE)

def detected():
    # Solve the *physical* break-beam position, then wait for wheel-stop
    # telemetry and the two pressure sensors. A missed request fails closed.
    lo,hi=0.,HALT
    if approach(hi)<PAD:raise ValueError('Service car stopped outside reader')
    for _ in range(42):
        t=(lo+hi)*.5
        if approach(t)<PAD:lo=t
        else:hi=t
    return hi

REQUEST=detected()
VERIFY=max(HALT+.57,REQUEST+1.295)
SAFE=VERIFY+.267
UNLOCK=SAFE+.114
START=UNLOCK+.529
CLEAR=START+1.982
GO=CLEAR-.846

def door(s):return DOOR_HALF*ease((s-START)/(CLEAR-START))
def cart_xy(s):
    # Offset narrows before the reader and returns to a parking spur only
    # after clearing the jamb. Smooth stopping, no lateral body translation.
    if s<=HALT:return approach(s),.013+.715*(1.-ease((s-.5)/5.67))
    delta=max(0.,min(s,PARK)-GO)
    advance=max(delta-RAMP,0.)+.5*min(delta,RAMP)**2/RAMP
    brake=max(0.,s-PARK+1.12)
    advance-=min(brake,1.12)**2/(2*1.12)
    return STOP+advance*GO_SPEED,.013+1.095*ease((advance-2.67)/2.31)

def cart(s):
    x,y=cart_xy(s)
    a,b=cart_xy(s-.001);c,d=cart_xy(s+.001)
    return x,y,atan2(d-b,c-a)

def passage(s):
    # The lens moves at a constant speed all the way from deck 07 into the
    # gallery. Smooth attitude changes are independent of translation.
    x=-21.53+1.276*s
    early=ease((s-.42)/6.02)
    rise=ease((s-7.65)/6.931)
    float_up=ease((s-13.55)/6.24)
    final=ease((s-19.4)/7.60)
    look=ease((s-11.3)/6.21)
    y=-.274+.451*sin(.226*s)-.23*early+.566*rise-.014*final
    z=.921-.179*early+.682*rise+.386*float_up-.328*final
    aim_y=.42-.576*early+.019*rise-.256*look-.893*final
    aim_z=.565+.138*early+.88*rise+.123*float_up+.053*final
    return (x,y,z),(x+4.93-.58*early+.957*rise,aim_y,aim_z),29.3-2.685*early-2.54*rise+3.11*final,-.75+.921*early-.457*rise+1.23*final

def audit_passage():
    assert REQUEST<HALT<VERIFY<SAFE<UNLOCK<START<GO<CLEAR
    for i in range(27*120+1):
        t=i/120
        x,y,theta=cart(t)
        p,_,_,_=passage(t)
        if abs(x-ENTRY_X)<.89:assert door(t)>.528+abs(y),(t,x,'door vs cart')
        if abs(p[0]-ENTRY_X)<.45:assert door(t)>abs(p[1])+.183 and .46<p[2]<2.24,(t,p,'lens jamb')
        if abs(x-p[0])<.853:assert abs(y-p[1])>.557 or p[2]>1.046,(t,'lens vs lidar')
        assert abs(theta)<.81,(t,theta)
        if i and i<27*120:
            prev=passage(t-1/120)[0]
            assert abs((p[0]-prev[0])*120-1.276)<1.e-9
    return [round(n,4) for n in (REQUEST,HALT,VERIFY,SAFE,UNLOCK,START,GO,CLEAR,PARK)]

if __name__=='__main__' and '__file__' in globals() and __file__.endswith('PassagePlan.py'):
    print(audit_passage())
