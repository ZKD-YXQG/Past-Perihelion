"""A separate integrated impact load, recharge margin and steering envelope.
All three votes must be held continuously. An isolated high sample does not
wake the main computer. All quantities refer to the fictional K12 recorder.
"""
# SPDX-License-Identifier: MIT
from dataclasses import dataclass

CONTACTS=(.34,2.79,5.38,7.43,9.91)
IMPULSES=(.29,.38,.47,.09,.12)
AUTHORITY=.6
DWELL=.7
ONLINE=11.185
LOAD_LIMIT=1.0

@dataclass(frozen=True)
class Reading:
    recharge:float
    window:float
    turn:float
    load:float=0.
    @property
    def power(self):return self.recharge>self.window
    @property
    def course(self):return abs(self.turn)>AUTHORITY
    @property
    def shock(self):return self.load>LOAD_LIMIT
    @property
    def quorum(self):return self.power and self.course and self.shock

def stress(t):
    # Short time integral of deflection impulse, before the integrator clears.
    return round(sum(x for u,x in zip(CONTACTS,IMPULSES) if t-12.<=u<=t),2)
def observe(t):
    def ramp(a,b):return max(0.,min(1.,(t-a)/(b-a)))
    return Reading(round(.72+.61*ramp(.34,1.24)+1.47*ramp(2.79,3.15),1),
                   round(2.41-1.21*ramp(.87,2.93),1),
                   round(.23+.074*ramp(2.26,3.7)+1.496*ramp(4.29,4.9),1),stress(t))

def latch(sample=observe):
    crisis=None
    for tick in range(60*15):
        t=tick/60
        state=sample(t)
        if not state.quorum:crisis=None
        elif crisis is None:crisis=tick
        elif tick-crisis>=round(DWELL*60):return t
    return None
FIRST_LOW=next(j/60 for j in range(900) if observe(j/60).power)
FIRST_LIMIT=next(j/60 for j in range(900) if observe(j/60).course)
FIRST_SHOCK=next(j/60 for j in range(900) if observe(j/60).shock)
RESUME=latch()
assert RESUME is not None and abs(RESUME-FIRST_SHOCK-DWELL)<.0001 and RESUME not in CONTACTS
if __name__=='__main__' and '__file__' in globals() and __file__.endswith('Watchdog.py'):
    assert latch(lambda s:Reading(3.,.7,.6,2.1)) is None
    assert latch(lambda s:Reading(.73,1.,2.1,1.86)) is None
    assert latch(lambda s:Reading(3.,.72,1.9,1.)) is None
    assert latch(lambda s:Reading(3.,.72,1.9,1.1 if 5<s<5.31 else .19)) is None
    assert latch(lambda s:Reading(3.,.72,1.9,1.1 if s<.5 or s>=1. else .19))==1.7
    print('RELAY',FIRST_SHOCK,RESUME,observe(RESUME),ONLINE)
