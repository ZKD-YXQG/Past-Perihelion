"""A few floating condensation nuclei near the ceiling intakes, metres."""
speck=material('Ice motes',(.53,.76,.97),.13,.3,.29)
fleck=material('Hatch scatter',(.79,.7,.55),.1,.44,.61)
for k in range(11):
    packet=Parts()
    x0,x1=(-19,7) if transit else (-2,22) if over else (r.location.x-1.58,r.location.x-.23)
    for _ in range(32 if over else 6):
        center=V((rng.uniform(x0,x1),rng.uniform(-1.17,1.17) if over else r.location.y+rng.uniform(-.83,.83),rng.uniform(.4,2.93)))
        size=rng.uniform(.00036,.0016) if over else rng.uniform(.00013,.00044)
        packet.rod(center,center+V((size*.43,size,.8*size)),size,speck if rng.random()<.86 else fleck,4)
    g=packet.put('Air return '+str(k))
    g.visible_shadow=False
    for j in range(9):
        t=j/8
        pos(g,(t*(.19+.04*k),sin(k+t*3.12)*.28,.11*cos(k+t*6.)-.25*t),1+t*(N-1))
