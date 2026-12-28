"""Prologue incident recorder. Sensors vote in seconds, not hit counts.
The basic controller can keep flying under either constraint alone. Only a
confirmed inability to do BOTH jobs transfers protected flight authority.
"""
from dataclasses import dataclass

CONTACTS=(.34,2.79,5.38,7.43,9.91)
AUTHORITY=.6
DWELL=.7
ONLINE=11.185

@dataclass(frozen=True)
class Reading:
    recharge:float
    window:float
    turn:float
    @property
    def power(self):return self.recharge>self.window
    @property
    def course(self):return abs(self.turn)>AUTHORITY

def observe(t):
    """Radar track, coulomb counter and navigator are independent sources."""
    def ramp(a,b):return max(0.,min(1.,(t-a)/(b-a)))
    # Both comparators and the cockpit use the same tenths, including
    # equality. Never show a red alarm with two equal values on the display.
    return Reading(round(.72+.61*ramp(.34,1.24)+1.47*ramp(2.79,3.15),1),
                   round(2.41-1.21*ramp(.87,2.93),1),
                   round(.23+.074*ramp(2.26,3.7)+1.496*ramp(4.29,4.9),1))

def latch(sample=observe):
    crisis=None
    for tick in range(60*15):
        t=tick/60
        state=sample(t)
        if not (state.power and state.course):crisis=None
        elif crisis is None:crisis=tick
        elif tick-crisis>=round(DWELL*60):return t
    return None
FIRST_LOW=next(j/60 for j in range(900) if observe(j/60).power)
FIRST_LIMIT=next(j/60 for j in range(900) if observe(j/60).course)
RESUME=latch()
assert RESUME is not None and 5.<RESUME<5.34 and RESUME not in CONTACTS

if __name__=='__main__' and '__file__' in globals() and __file__.endswith('Watchdog.py'):
    assert latch(lambda s:Reading(3.,.7,.6)) is None
    assert latch(lambda s:Reading(.73,1.,2.1)) is None
    assert latch(lambda s:Reading(3.,.72,1.9 if 5<s<5.31 else .19)) is None
    assert latch(lambda s:Reading(3.,.72,1.9 if s<.5 or s>=1. else .19))==1.7
    assert latch(lambda s:Reading(.5,.75,.2) if s<1. else Reading(2.1,1.,-1.3))==1.7
    print('DAWN',RESUME,observe(RESUME),ONLINE)
