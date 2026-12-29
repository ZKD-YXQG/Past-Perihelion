"""Local forward optical port. None of the rocks is parented to the lens."""
# SPDX-License-Identifier: MIT
def forward12():
    rr=random.Random(4301)
    load('Vent')
    stoneFinish=material('Basalt / ground return',(.184,.127,.113),.198,.741,.043)
    for i,t in enumerate(CONTACTS):
        sign=1 if i%2 else -1
        # Grit stripped at the edge of the bow field. Fragments follow
        # straight tangential lines, never aimed at the centre of the glass.
        src=V((36.37+8.43*i,sign*(6.5+.81*i),5.2+1.92*i))
        vel=V((-9.2,sign*30.74,4.85))
        for k in range(24):
            p=src+V((rr.uniform(-3.,3.),rr.uniform(-2.,2.),rr.uniform(-1.,1.)))
            v=vel+V((rr.uniform(0.,6.),rr.uniform(-5.,5.),rr.uniform(-4.,7.)))
            block=stone('Tangent / %02d'%i,stoneFinish,410+k+30*i,2 if k else 4)
            block.scale=(.07+.257*rr.random()**2 if k else .84+.196*i,)*3
            for dt in (-1.23,1.07):
                pos(block,p+v*dt,1+fps*(t+dt))
                kv(block,'rotation_euler',(.851*dt+k,.042*k+1.32*dt,2.91*dt),1+fps*(t+dt))
            kv(block,'hide_render',True,1+fps*(t-1.25))
            kv(block,'hide_render',False,1+fps*(t-1.23))
            kv(block,'hide_render',True,1+fps*(t+1.064))
        # Local spill through the pressure windows also catches the flecks.
        li=light('Shock flash',src+V((-3.69,0.,-1.81)),None,(.497,.842,1.),0.,2.41,'POINT')
        for dt,pwr in ((-.04,0.),(.02,2739.),(.22,312.),(.48,0.)):
            kv(li.data,'energy',pwr,1+fps*(t+dt))
forward12()
