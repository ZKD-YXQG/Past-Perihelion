"""Continuous centreline and penetration tests. The union clearances are
measured between surfaces, not just between sampled vertices."""
# SPDX-License-Identifier: MIT
from pathlib import Path
from collections import Counter,defaultdict
import json,math,sys
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Art/Prologue'))
from ServicePlan import Yard,LEGEND,rounded_route
from Propulsion import PORTS,MAIN,STATIONS_RCS,CG

def gap(x,y,p,q):
    u=y-x;v=q-p;w=x-p
    vv=v@v;uu=u@u;uv=u@v;uw=u@w;vw=v@w
    den=uu*vv-uv*uv
    a=(uv*vw-vv*uw)/den if den>1.e-12 else 0.
    a=min(1.,max(0.,a));b=(vw+a*uv)/vv
    if b<0. or b>1.:
        b=min(1.,max(0.,b));a=min(1.,max(0.,(uv*b-uw)/uu))
    s=x+u*a;t=p+v*b
    return np.linalg.norm(s-t),s,t

def inspect(plan,verbose=False,rounded=False):
    lines=plan.lines;nodes=plan.nodes
    # Exclusion solids at the valve station. Connections enter the same
    # manifold at a different port; overlaps beneath its case are intentional.
    allowance={'reactor':11.4,'converter':5.2,'battery':3.7,'pump':3.21,'tank':8.88,'regulator':2.37,
       'union':.96,'engine':2.71,'radiator':2.48,'manifold':3.32,'accumulator':1.62,'network':.56,
       'bus':1.4,'heat':4.536,'switch':2.89,'valve':.39,'rcs':2.,'duct':.43,'outlet':.28,'riser':.39,
       'atmos':5.4,'flange':1.31,'tee':.89,'tap':.54,'water':5.7}
    paths=[rounded_route(e['path'],e['r']) if rounded else e['path'] for e in lines]
    raw=[(i,p,q,e['r']) for i,e in enumerate(lines) for p,q in zip(paths[i],paths[i][1:])]
    assert all(math.dist(p,q)>.000001 for _,p,q,_ in raw)
    a,b=[np.array([s[j] for s in raw]) for j in (1,2)]
    r=np.array([s[3] for s in raw])
    lo=np.minimum(a,b)-r[:,None];hi=np.maximum(a,b)+r[:,None]
    hits=defaultdict(list);groups=Counter()
    for i,(k,p,q,r0) in enumerate(raw):
        m=lines[k]
        for j in np.flatnonzero(np.all((hi[:i]>=lo[i])&(lo[:i]<=hi[i]),axis=1)):
            idx=raw[j][0];n=lines[idx]
            if k==idx:continue
            distance,u,v=gap(a[i],b[i],a[j],b[j])
            space=float(distance-r0-r[j])
            if space>=-.001:continue
            common={m['src'],m['dst']}&{n['src'],n['dst']}
            def joint(ident):
                body=nodes[ident]
                return np.linalg.norm(u-body['pos'])<allowance.get(body['kind'],.46)+max(r0,r[j])
            if any(joint(ident) for ident in common):continue
            key=(m['src'],m['dst'],n['src'],n['dst'])
            hits[key].append((space,[round(float(t),2) for t in u]))
            groups[(m['net'],n['net'])]+=1
    print('PIPE_CROSSINGS',len(hits),'among',len(raw),'segments',groups)
    if verbose:
        for k,spots in hits.items():
            sep,pt=min(spots)
            print('%+.2f'%sep,*k,pt)
    return hits
if __name__=='__main__':
    plan=Yard().build()
    print('FLOW',plan.check())
    for curved in (False,True):
        hits=inspect(plan,'--list' in sys.argv,curved)
        if '--strict' in sys.argv:assert not hits
