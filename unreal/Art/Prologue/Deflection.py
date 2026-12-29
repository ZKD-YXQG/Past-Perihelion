"""Conservation of incident direction in the two glancing fragment jets."""
# SPDX-License-Identifier: MIT
def shear12(point,when,index,radius,velocity,rock):
    r=random.Random(1207+index)
    front=V((0.,-1.,0.))
    axis=velocity.normalized()
    tangent=front.cross(axis).normalized()
    heat=material('Cooled iron / %d'%index,(1.,.494,.118),.12,.32,0.)
    heat.cycles.emission_sampling='NONE'
    for dt,power in [(-.03,.0),(.018,11.7),(.157,4.8),(.346,1.76),(.667,.0)]:
        kv(emiss(heat),'default_value',power,event7(when+dt))
    # Grit in the reflected stream. Larger pieces keep the most momentum.
    for k in range(33):
        size=radius*r.uniform(.035,.179)
        dart=stone('Shale / K12',rock if k%3 else heat,550+index*87+k,2 if k%6 else 3)
        start=point+front*1.27+tangent*r.uniform(-1.3,1.3)
        v=axis*r.uniform(19.,83.)+tangent*r.uniform(-27.,29.)+front*r.uniform(1.13,25.)
        w=V((r.uniform(.37,2.3),r.uniform(-5.,2.),r.uniform(-4.1,3.2)))
        at=when+r.random()*.064
        kv(dart,'hide_render',True,1)
        kv(dart,'hide_render',False,event7(at))
        dart.scale=(size,size*.723,size*.576)
        for dt in (0.,4.4):
            pos(dart,start+v*dt,event7(at+dt))
            kv(dart,'rotation_euler',w*dt,event7(at+dt))
    for lane in range(8):
        jet=Parts()
        root=point+front*1.2
        offset=(lane-3.5)*.211
        for k in range(23):
            v=axis*(.672+.49*r.random())+front*r.uniform(.03,.64)+tangent*(r.gauss(offset,.13))
            p=v*(1.9+r.random()**1.68*42.)
            jet.rod(p,p+v*r.uniform(.3,2.32),r.uniform(.018,.073),heat,4)
        stream=visible7(jet.put('Shell / ballistic spray'))
        for dt,scale in [(-.01,.0001),(.03,.044),(.58,1.),(.723,1.31)]:
            pos(stream,root+axis*max(dt,0.)*24.,event7(when+dt))
            kv(stream,'scale',(scale,)*3,event7(when+dt))
        kv(stream,'hide_render',False,1);kv(stream,'hide_render',True,event7(when+.718))
