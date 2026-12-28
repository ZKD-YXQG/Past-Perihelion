"""Asteria survey datums. All distances in ship-local metres (+X forward).
Blender source, the dry dock, the running lights and the debris solver use these
same centres. Keep the missing berth at the survival lock, port amidships.
"""
WATER_BAYS = (-74.80, -50.90, -27.00, 44.70, 68.60)
RINGS = (-80.20, -43.80, 38.10, 99.70)
ENGINES = ((-250., 0., 15.90, 17.36), (-246.50, 0., -20.45, 12.14),
           (-241., -39.30, 9.70, 15.50), (-241., 39.30, 9.70, 15.50),
           (-233.30, -28.60, -19.10, 10.30), (-233.30, 28.60, -19.10, 10.30))
SHOES = (-149.20, -130.70, -112.20)
LEAF_PITCH = (.638, .428, .217)
LEAF_STEP = 13.559

def leaf_station(lane,index,side=-1):
    from math import cos,sin
    p=LEAF_PITCH[lane]
    return (SHOES[lane]-6.75*index,side*(42.6+LEAF_STEP*index*cos(p)),22.7+LEAF_STEP*index*sin(p))
# Station, half beam, crown, keel, proportion of crown occupied by flat deck.
# The stem's radar chin is below the bridge windows. A single pressure spine
# runs under the command saddle, through the water vault to the drive bulkhead.
STEM = ((98., 32., 28., -26., .41),
        (110., 35.4, 31.6, -28.4, .43),
        (128., 40.5, 33.1, -30.2, .48),
        (147., 42.1, 32.3, -31.2, .51),
        (164., 42.7, 30.7, -30.8, .52),
        (183.3, 41.9, 28.9, -29.8, .50),
        (202., 39.6, 25.5, -28.4, .49),
        (219., 35.8, 20.6, -26.5, .44),
        (234., 30.2, 14.8, -24., .37),
        (244., 24., 9., -21.8, .32),
        (249.8, 18., 3.1, -18.7, .30),
        (252., 11.8, -.73, -14.2, .38))
