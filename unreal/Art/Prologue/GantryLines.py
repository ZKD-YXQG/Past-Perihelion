"""Crane spreaders carry deck five. Locking telescopes between decks
hold the lower cassettes in line while the stacks settle from below."""
# SPDX-License-Identifier: MIT
beam9=Parts()
for side9 in (-1,1):
    y9=10.96*side9
    truss((-227.,y9,107.),(254.,y9,107.),4.7,56,steel).put('Rail / longitudinal',dock)
    for j9,x9 in enumerate((-227.,-105.,14.,143.,254.),1):
        beam9.rod((x9,y9,107.),(x9,18.,CROWN8+7.*(j9%3)),.72,D)
        beam9.rod((x9+6.,y9,107.),(x9,18.,CROWN8+7.*(j9%3)),.32,steel)
beam9.put('Yard / roof truss pick-ups',dock)
for i9,(a9,b9) in enumerate(zip(STATIONS,STATIONS[1:])):
    c9=(a9+b9)*.5
    rails9=Parts();runner9=Parts();cable9=Parts()
    for side9 in (-1,1):
        y9=side9*10.96
        runner9.box((c9,y9,104.42),(6.34,5.78,2.118),D)
        runner9.rod((c9-1.82,y9,103.45),(c9+1.82,y9,103.45),1.225,ochre,22)
        for v9 in (-1,1):
            x9=c9+v9*1.226
            cable9.rod((x9,y9,0),(x9,y9,1),.085,steel,7)
            runner9.ring((x9,y9,103.45),X,1.277,.26,.375,steel,18)
        rails9.box((c9,y9,1.34),(4.72,3.55,1.92),ochre)
        rails9.box((c9,y9,2.361),(4.22,3.02,.19),D)
        for v9 in (-.84,0,.84):rails9.box((c9+v9,y9,2.487),(.249,2.971,.085),reveal)
        for v9 in (-1,1):
            x9=c9+(b9-a9)*.385*v9
            rails9.box((x9,y9,.302),(1.382,2.302,.604),steel)
            rails9.rod((c9,y9,1.721),(x9,y9,.582),.36,D,thick=.845)
    rails9.box((c9,0,.988),(1.856,23.46,.79),steel)
    runner9.put('Winch / %02d'%(i9+1),dock,.051)
    hook9=rails9.put('Spreader / %02d'%(i9+1),dock,.036)
    wire9=cable9.put('Hoist / %02d'%(i9+1),dock)
    top9=deck_roots[5,i9]
    # Read synchronized keys from each deck instead of fitting an independent curve.
    def track9(node):
        bag=node.animation_data.action.layers[0].strips[0].channelbags[0]
        return next(c for c in bag.fcurves if c.data_path=='location' and c.array_index==2)
    fc9=track9(top9)
    for f9,h9 in [(k.co.x,k.co.y+13.231) for k in fc9.keyframe_points]+[(1490,13.231),(1495,14.63),(1543,90.34),(1551,98.82)]:
        pos(hook9,(0,0,h9),f9)
        pos(wire9,(0,0,h9+2.19),f9)
        kv(wire9,'scale',(1.,1.,103.45-h9-2.19),f9)
    for d9 in range(6,11):
        low9=deck_roots[d9,i9];high9=deck_roots[d9-1,i9]
        aoff9,boff9=track9(low9),track9(high9)
        bars9=Parts()
        for x9 in (a9+.562,b9-.433):
            for y9 in (-15.315,15.315):
                if i9==12 and d9==9 and y9<0:continue
                bars9.rod((x9,y9,0),(x9,y9,1),.111,steel,8)
        rod9=bars9.put('Rail / telescopic guide',low9)
        rod9.location.z=(7-d9)*RISER+3.887
        for f9 in sorted(set(k.co.x for curve in (aoff9,boff9) for k in curve.keyframe_points)):
            kv(rod9,'scale',(1.,1.,RISER-3.887+boff9.evaluate(f9)-aoff9.evaluate(f9)),f9)
