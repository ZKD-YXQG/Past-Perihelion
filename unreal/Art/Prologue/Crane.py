"""Captured hoists and hard stops. Lifting beams clear the pressure spine."""
# SPDX-License-Identifier: MIT
def putbridge10():
    for y in (-32.,-9.,9.,32.):
        truss((-227.,y,109.),(254.,y,109.),4.1,54,steel).put('Crown / beam',dock)
    bridge=Parts()
    for j,x in enumerate((-227.,-105.,14.,143.,254.),1):
        truss((x,-42.,109.),(x,38.,109.),4.52,10,D).put('Crown / bearer',dock)
        bridge.rod((x,-35.,109.),(x,21.,CROWN8+7*(j%3)),.982,steel)
        bridge.rod((x,11.,109.),(x,16.,CROWN8+7*(j%3)),1.21,D)
        bridge.rod((x,33.,109.),(x,36.,CROWN8+7*(j%3)),.942,steel)
    bridge.put('Gantry / block transfers',dock)
    def lift(node,cx,cy,height,span,spacing):
        a,b=node['Move in'],node['Seated']
        hook=Parts();trolley=Parts();ropes=Parts()
        for j in (-1,1):
            for k in (-1,1):
                x=cx+span*j;y=cy+k*spacing
                hanger=9.*k if not cy else math.copysign(32.,cy)
                trolley.box((x,y,104.),(3.219,2.78,2.33),F[0])
                trolley.rod((x,hanger,108.),(x,y,104.),.851,F[8],thick=1.531)
                trolley.rod((x-1.812,y,103.87),(x+1.812,y,103.87),1.05,ochre,16)
                for v in (-1.,1.):
                    ropes.rod((x+.687*v,y,0.),(x+.687*v,y,1.),.081,F[8],7)
                hook.box((x,y,1.783),(2.39,1.66,2.46),F[0])
                hook.box((x,y,.666),(3.73,1.849,1.273),ochre)
                hook.box((x,y,2.121),(2.475,1.699,.293),F[1])
                hook.box((x,y,1.712),(2.483,1.91,.134),reveal)
            hook.rod((cx+j*span,cy-spacing,1.42),(cx+j*span,cy+spacing,1.42),.683,F[2],thick=.63)
        for k in (-1,1):
            hook.rod((cx-span,cy+spacing*k,1.27),(cx+span,cy+spacing*k,1.27),.788,F[8],thick=.643)
            for v in (-1.,1.):
                hook.rod((cx,cy+spacing*k,2.419),(cx+v*span,cy+spacing*k,1.27),.324,F[0],thick=.348)
        trolley.put(node.name+' • drums',dock,.041)
        q=hook.put(node.name+' • cradle',dock,.043)
        wire=ropes.put(node.name+' • slings',dock)
        bag=node.animation_data.action.layers[0].strips[0].channelbags[0]
        curve=next(fc for fc in bag.fcurves if fc.data_path=='location' and fc.array_index==2)
        for frame,h in [(pt.co.x,pt.co.y+height) for pt in curve.keyframe_points]+[(1+60*(b+.43),height),
                (1+60*(b+.81),height+1.649),(1+60*(b+3.318),96.35),(1+60*(b+3.731),99.94)]:
            pos(q,(0,0,h),frame)
            pos(wire,(0,0,h+2.56),frame)
            kv(wire,'scale',(1.,1.,103.87-h-2.56),frame)
    for j,(i,end,tag,_) in enumerate(BLOCKS):
        length=STATIONS[end]-STATIONS[i]
        lift(mounts10[tag],(STATIONS[i]+STATIONS[end])*.5,0.,
             (21.41,17.78,21.47,21.963,18.938,24.226,19.58,17.14,21.34)[j],length*.24,7.49)
    for side in 'PS':
        q=sign(side)
        lift(mounts10['RX-'+side],-147.8,32*q,8.794,9.44,2.713)
        lift(mounts10['HX-'+side],-117.2,27.42*q,21.134,5.217,1.47)
        lift(mounts10['GROW-'+side],99.71,27.8*q,8.54,12.821,1.711)
        for j,cx in enumerate((-83.,-36.7),1):lift(mounts10['T%d-'%j+side],cx,28*q,8.269,11.,2.362)
    # Each drive rides four drawbars. Keep their forward tips captive while
    # the exposed length shortens by exactly the displacement of the engine.
    for m in drive10.MAIN:
        key=m['id']
        x,y,z=m['at'];face=x+52.8;radial=m['radius']*.682
        carriage=mounts10[key]
        bag=carriage.animation_data.action.layers[0].strips[0].channelbags[0]
        motion=next(fc for fc in bag.fcurves if fc.data_path=='location' and fc.array_index==0)
        tips=Parts()
        for j in range(4):
            t=tau*(j+.5)/4
            v,w=y+radial*cos(t),z+radial*sin(t)
            for phase,offset,size,color in [(1.,-6.8,.793,F[2]),(.515,-3.41,1.032,F[8]),(.256,-1.83,1.307,F[0])]:
                obj=Parts()
                obj.rod((-1.,0,0),(0.,0,0),size,color,14)
                obj.rod((-.947,.97*size,0.),(-.242,.97*size,0.),size*.089,F[3],7)
                rail=obj.put(key+' • retractable drawbar',dock)
                rail.location=(face+.146,v,w)
                for point in motion.keyframe_points:
                    frame,dx=point.co
                    kv(rail,'scale',(abs(offset)-phase*dx,1.,1.),frame)
            tips.rod((face-7.62,v,w),(face-5.88,v,w),1.334,F[2],12)
            tips.ring((face-6.22,v,w),X,1.422,.77,.39,ochre,16)
        tips.put(key+' • seating stops',carriage,.043)
putbridge10()
