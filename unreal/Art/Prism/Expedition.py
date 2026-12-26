"""Field tools for Watch IV. From the project root, use
blender -b --factory-startup -P Art/WatchSuit.py -- --expedition
Exports only the interchangeable overlays, in Watch.rig joint coordinates.
Rear is negative X. Nothing crosses an elbow, visor, life support port or
the path of a knee. The three kits fit the same flight pressure garment.
"""
def badge(x,y,z,t):
    # Reflective branch marks on the rear tabard and chest. Reversed on back.
    sign=1 if x>0 else -1
    plate((x,y,z),(.76,10.4,5.43),3)
    tab((x+.45*sign,y,z),(.16,9.36,4.35),2)
    for j in range(t):
        offset=1.69*(j-(t-1)/2)
        tab((x+.56*sign,y+offset,z),(.14,.83,3.52),10,(.344*sign,0,0))
    for j in [-1,1]:pipe((x,y+4.7*j,z+2.2),(x+.65*sign,y+4.7*j,z+2.2),.21,5,6)
def bottle(x,y,z,r,h,t):
    pipe((x,y,z),(x,y,z+h),r,8,22)
    pipe((x,y,z+h),(x,y,z+h+1.1),r*.79,5,22)
    pipe((x,y,z+h+1),(x,y,z+h+2.2),r*.63,3,18)
    for i,c in enumerate((2,t,2,5)):
        ring((x,y,z+(0,.72*h,.85*h,h)[i]),Z,r*1.069,r*.25,1.43,c,20)
    for i in range(6):tab((x-r-.027,y,z+2.34+i*1.32),(.12,1.34 if i%2 else 2.1,.32),10)
def housing(slot):
    # Both rear rails remain outside the cooling louvres; the central
    # frame lifts from four captive screws.
    for j in (-1,1):
        plate((-29.41,j*12.58,120.3),(2.69,2.87,37.46),2)
        for z in (105.,132.):
            tab((-30.68,j*12.59,z),(1.48,4.12,3.24),3)
            socket(-31.36,j*12.59,z,1.31,(-1,0,0))
        for z in (110.,111.3,112.6):tab((-30.99,j*12.59,z),(.64,1.79,.51),10)
        tab((-28.94,j*11.96,143.8),(.48,3.76,.92),7)
    badge(15.5,0,118.01,slot)
    badge(-29.16,0.,104.13,slot)
    for i in range(2):pipe((-15.,14.-28*i,146.),(-24.,14-28*i,146.),.95,5)
    for j in (-1,1):
        hose([(-18.,j*14.,146.),(-22.,j*15.,149.),(-29.,j*16.,146.),(-31.,j*13.,138.)],.57,9)
def helmet(t):
    # Compass rosette, wrist cue repeated in the helmet lamps.
    for z in (157.,166.):
        tab((-15.95,0,z),(1.61,11.88,.69),5)
    plate((-16.62,0.,161.51),(1.13,10.95,7.16),2)
    for i in range(5):
        tab((-17.34,(i-2)*1.84,162.),(.4,1.17,4.62),7 if i<t else 11,(.128,0,0))
    for j in (-1,1):
        for a in range(4):
            k=.251+a*.219
            tab((-.47+5.32*cos(k),20.13*j,161.12+5.32*sin(k)),(.91,.86,.61),10 if a<t else 2,(0,-k,0))
        lead=(-8.64,12.34*j,174.)
        hose([(-3.,16.8*j,164.),(-7.,16.12*j,168.),lead,(-7.,7.731*j,176.)],.411,2)
    if t==1:
        for side in (-1,1):
            plate((6.,11.54*side,174.),(8.,4.44,3.74),2,(0,.1,0))
            pipe((9.1,11.54*side,173.86),(10.39,11.54*side,173.73),1.93,11)
            ring((10.5,11.54*side,173.73),X,1.82,.32,.61,5,18)
            pipe((10.51,11.54*side,173.71),(10.74,11.54*side,173.71),1.33,7)
    elif t==2:
        plate((4.7,0,178.56),(8.3,8.44,3.39),2,(0,.11,0))
        for i in (-1,1):socket(8.67,i*1.93,178.,1.77)
        tab((9.91,1.93,178.),(.1,.9,.87),7)
    else:
        pipe((-5.,-17.11,166.),(-7.,-17.61,178.8),.733,2,12)
        pipe((-7.,-17.61,178.8),(-10.1,-17.79,187.),.31,5,8)
        pipe((-9.71,-17.76,185.72),(-10.1,-17.79,187.),.52,4,8)
def tools(t):
    # Precision welding reel, removable power bridges and a shielded cable.
    if t==1:
        pipe((-28.64,-.5,122.),(-36.21,-.5,122.),8.76,2,28)
        for i in range(6):
            ring((-29.1-i*1.131,-.5,122.),X,9.5,.67,.9,3 if i%2 else 12,32)
        ring((-36.94,-.5,122.),X,10.48,1.39,1.11,5,36)
        for i in range(6):
            a=tau*i/6
            tab((-36.84,-.5+6.21*cos(a),122.+6.21*sin(a)),(.61,6.28,1.44),11,(a,0,0))
        socket(-37.01,-.5,122.,4.1,(-1,0,0))
        hose([(-34.,-6.4,116.),(-34.7,-9.,110.),(-37.,-12.6,106.),(-34.,-17.,115.),(-28.,-18.8,126.)],.68,3)
        plate((-21.72,-18.66,142.64),(8.71,9.,7.1),2)
        pipe((-21.72,-18.66,143.),(-21.72,-18.66,158.),2.44,3,16)
        ring((-21.72,-18.66,154.),Z,3.21,.76,1.14,5,16)
        for side in (-1,1):tab((-21.72+side*2.24,-18.66,160.),(1.38,3.81,6.46),5,(0,.21*side,0))
        for i in range(3):tab((-22.58+i*1.89,22.4,108.),(1.23,1.76,8.4),12)
        plate((-21.,22.17,105.61),(7.23,2.11,5.7),2)
    elif t==2:
        # Sampling cassettes, thermal caps, rock drill and seed-case seal.
        plate((-32.1,0,118.61),(5.76,24.72,21.41),9)
        for i in range(3):
            y=(i-1)*7.74
            bottle(-34.87,y,111.,3.29,15.82,3 if i==0 else 12)
            tab((-34.2,y,110.),(8.62,7.7,1.81),2)
        for z in (113.,127.):tab((-38.27,0,z),(1.,22.34,1.22),5)
        for j in (-1,1):
            tab((-38.94,j*9.71,127.),(.41,3.24,2.62),3)
        # Helix at the top of the folded auger.
        x,y=-24.,18.
        plate((x,y,144.),(8.2,8.,8.3),11)
        pipe((x,y,144.),(x,y,170.),1.13,5,18)
        for i in range(29):
            a,b=i*.744,(i+1)*.744
            pipe((x+1.54*cos(a),y+1.54*sin(a),149.+i*.61),
                 (x+1.54*cos(b),y+1.54*sin(b),149.+(i+1)*.61),.68,2,6)
        for z in (145.,147.,149.):ring((x,y,z),Z,3.52,.82,1.37,3,16)
        tab((x,y,168.),(3.21,2.81,3.51),12)
    else:
        # Folded aerial drone, optical sight and two retractable antennae.
        plate((-32.,0.,120.42),(7.73,13.6,21.3),1,(0,.061,0))
        for j in (-1,1):
            for q in (-1,1):
                a=(-36.,j*9.37,121.+7.12*q)
                pipe((-32.,j*3.,121.+5.*q),a,1.07,2)
                ring(a,X,5.81,.91,2.82,2,24)
                pipe(a,(-38.,a[1],a[2]),1.39,5,16)
                for k in range(3):
                    b=k*tau/3.+q*.5
                    tab((-36.63,a[1]+2.51*cos(b),a[2]+2.51*sin(b)),(.61,4.7,1.34),11,(b,0,0))
                tab((-37.27,a[1]+j*5.2,a[2]),(.56,1.54,1.41),4 if j==1 else 7)
            x,y=-21.,j*17.7
            pipe((x,y,138.),(x,y,153.),1.42,11,14)
            ring((x,y,151.),Z,2.02,.51,2.1,3,18)
            end=181.+j*6.63
            pipe((x,y,153.),(x-2.,y+j*1.8,end),.45,5,10)
            pipe((x-1.92,y+j*1.76,end-2.9),(x-2.,y+j*1.8,end),.81,7,10)
        socket(-36.1,0,119.21,3.84,(-1,0,0))
        tab((-37.54,0.,119.21),(.47,2.38,2.46),6)
for branch,description in enumerate(('Bus maintenance','Xenogeology','Orbital pilot'),1):
    begin=len(groups)
    pick(1);housing(branch);tools(branch);finish()
    pick(2);helmet(branch);finish()
    # Sleeve-locked control slate. It follows the forearm and does not
    # swivel through the fingers during the repair and acknowledgement poses.
    pick(10)
    plate((7.65,-37.22,92.3),(10.62,1.67,12.34),2,(0,-.37,0))
    for i in range(5):
        z=96.3-i*1.79;x=5.81+i*.68
        tab((x,-38.17,z),(6.33-.43*i,.22,.69),7 if i<branch else 5,(0,-.37,0))
    for j in (-1,1):tab((7.72+j*3.41,-38.13,92.3+j*1.26),(1.12,.34,8.13),3,(0,-.37,0))
    finish()
    for part in groups[begin:]:
        part.name=description+' / '+part.name
        part['kit']=branch
