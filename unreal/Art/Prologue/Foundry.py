"""Construction, orbital service and hot firing at the departure limit."""
load('Drydock')
key=(.92,-.28,.479)
sun(key,(1.,.86,.69),6.45,.57)
sun((-.13,.57,-.31),(.247,.49,1.),1.67,12.9)
sun((-.62,-.69,.33),(.424,.603,1.),1.27,10.45)
if shot=='foundry':
    earth((.362,1.,-.31),key,-.39,-.21)
    modules=dock_vessel8()
    dock=yard(modules)
    for x in (-260.,-170.,-51.,56.,159.,268.):
        light('Spine uplight',(x,-22,-60),(x+18.,-21.,0.),(.654,.829,1.),24371,12.,height=3.)
    camera(dock_camera8)
elif shot=='weld':
    earth((.659,.77,-.31),key,.21,-.24)
    pods=jig8()
    dock=yard([ship]*3)
    load('Welder')
elif shot=='burn':
    earth((.926,.517,-.28),key,-.86,.1)
    refit(ship,F)
    load('Outrigger')
    if selection=='manifest':
        load('HullExport');selection='1'
    load('Nozzles')
