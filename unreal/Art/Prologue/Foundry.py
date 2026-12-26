"""Construction, orbital service and hot firing at the departure limit."""
load('Drydock')
key=(.92,-.28,.479)
sun(key,(1.,.86,.69),6.45,.57)
sun((-.13,.57,-.31),(.247,.49,1.),1.67,12.9)
sun((-.62,-.69,.33),(.424,.603,1.),1.27,10.45)
if shot=='foundry':
    earth((.149,1.,-.158),key,-.39,-.21)
    barrel,bow,drive,racks,bells,shield=assemble()
    dock=yard()
    for x in [-248.,-88.,36.,155.,276.]:
        light('Uplight',(x,-16,-61),(x+18.,-16.,0.),(.8,.932,1.),16700,11.,height=3.)
    for j,v in enumerate([-1,1]):
        for p,parent in [((243,0,25*v),bow),((-184,39*v,-42.),drive),((v*57.,18,41.),barrel)]:
            q=crawler(p,parent,3*j+int(abs(p[0])))
            q.rotation_euler=(.72*v,.14*v,pi if parent!=drive else 0)
    crawler((0,0,0),None,18,lambda t:(-548+688*t,-413+116*t,-124+195*t)).rotation_euler=(.1,-.31,.21)
    crawler((0,0,0),None,21,lambda t:(288-672*t,-69-60*t,201-179*t)).rotation_euler=(.36,-.29,3.26)
    camera(lambda t:((-837+441*t,-1798+784*t,265-124*t),(-25+18*t,0,21-14*t),43+2*t,-12+4*t))
elif shot=='weld':
    earth((.659,.77,-.31),key,.21,-.24)
    _,_,_,_,pods,_=assemble()
    dock=yard()
    load('Welder')
elif shot=='burn':
    earth((.926,.517,-.28),key,-.86,.1)
    refit(ship,F)
    load('Outrigger')
    if selection=='manifest':
        load('HullExport');selection='1'
    load('Nozzles')
