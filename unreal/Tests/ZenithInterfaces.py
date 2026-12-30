"""Compare fitting sweeps against cooked neighbouring modules in Blender."""
# SPDX-License-Identifier: MIT
from pathlib import Path
exec(compile((Path(__file__).resolve().parent/'ZenithClearance.py').read_text('utf8').split('nozzle=parts')[0],'ZenithClearance.py','exec'))
trouble=set()
for i in range(4):
    basis=rz(0 if i%2 else math.pi)
    side=1 if i%2 else -1
    datum=np.array([98. if i>=2 else -115.,86*side,-13.6])
    pod=moving('Lifter')[0]
    bridge,pt=moving('ZBridge%d'%i)
    for j in [0.,.1,.25,.39,.5,.61,.73,.85,.94,.99,1.]:
        aft=moving('ZBridge%d'%i,delta=np.array([0.,-15.*(1.-j),0.]))[0]
        clash=aft.overlap(pod)
        gate('bridge v pod '+str(i),clash,j,pt)
    installed=moving('ZBridge%d'%i,basis,datum)[0]
    engine=moving('Lifter',basis,datum)[0]
    for k in range(12):
        u=k/11.
        over=1.-ramp((u-.02)/.651)
        move=over*121.+13.*(1.-ramp((u-.2679)/.4031))
        v=np.array([0.,side*move,138*(1.-ramp((u-.04)/.283))])
        rack,pts=moving('ZFeed'+str(i%2),delta=v)
        gate('feed v pod '+str(i),rack.overlap(engine),u,pts)
        gate('feed v bridge '+str(i),rack.overlap(installed),u,pts)
print('RIG_INTERFACES',len(bad),flush=True)
if bad:raise ValueError(sorted(bad))
