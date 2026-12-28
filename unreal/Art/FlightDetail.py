"""External skin, radiator detail, sensors and exposed loom in Asteria's frame."""
# Damage-sheared cargo skins and compression bands on the port quarters.
stage='wreck'
name='14 peeled ceramic plates'
r=rng.getstate()
for center in (round(p*100) for p in WATER_BAYS):
    z0=rng.uniform(-613,255)
    for i in range(10):
        z=z0+rng.uniform(-124,124)
        p=V((center+rng.uniform(-631,734),-4741,z))
        q=p+V((-rng.uniform(118,534),-rng.uniform(63,290),rng.uniform(-197,190)))
        beam(p,q,rng.uniform(8,34),rng.uniform(19,78),rng.choice([6,0,9,8]),4)
        if i%2==0:
            hull([p,q,p+V((126,-33,-68)),p+V((-13,35,37))],[(0,1,2),(0,3,1),(0,2,3),(1,3,2)],rng.choice((8,1,6)))
    for j in range(4):
        a=V((center-592,-4754,z0+440+j*53))
        b=V((center+620,-4751,z0-130+29*j))
        path([a.lerp(b,t/14)+V((0,-247*sin(t*pi/14),-(974+67*j)*sin(t*pi/14))) for t in range(15)],14+j*2,6 if j!=1 else 9)
for j in range(65):
    x=-13730+j*61
    a=V((x,-3642,1892+sin(j*.48)*135))
    b=a+V((rng.uniform(-423,112),rng.uniform(-880,-111),rng.uniform(234,806)))
    beam(a,b,rng.uniform(44,108),rng.uniform(19,77),rng.choice((6,2,8,9)),7)
rng.setstate(r)
