"""Flight deck 07 / protected control rack, floating headrests and windscreen mullions."""
def flightseat8():
    P=Parts();H=Parts();A=Parts()
    # The projector is fed through a four-point pressure bezel and a real
    # optical bench. Stay completely behind the LCD's active aperture.
    for k in (-1,1):
        y=k*.629
        pill8(P,(1.291,y,1.384),(.177,.154,.803),.069,opal,0)
        pill8(P,(1.198,y,1.388),(.042,.091,.693),.043,duck,0)
        pill8(P,(1.172,y,1.593),(.027,.039,.181),.018,seal,0)
        pill8(A,(1.154,y,1.595),(.017,.013,.137),.006,mint,0)
        for j in range(5):
            z=1.276+j*.051
            H.rod((1.14,y,z),(1.199,y,z),.019,bronze,16)
            H.rod((1.129,y,z),(1.146,y,z),.014,seal,16)
            A.box((1.127,y,z),(.009,.009,.009),warm if j in (1,2) else thin)
        for j in (-1,1):
            H.rod((1.184,y,1.389+j*.317),(1.125,y,1.389+j*.317),.017,bright,18)
            H.box((1.121,y,1.389+j*.317),(.011,.019,.004),black,(.28,0,0))
        # Flex harness and rotary controls have a lip to protect sleeves.
        for j in range(4):
            polyline('Fibre • primary',radiused8([(1.267,k*.682,1.362+j*.024),(1.279,k*.731,1.28+j*.022),
                         (1.264,k*.78,1.206+j*.019),(1.264,k*.869,1.054+j*.018)]),
                         .008,bronze if j==1 else cove)
        for j in range(4):
            q=1.034+.024*j
            for n in range(8):H.box((1.157,k*(.07+n*.053),q),(.034,.042,.013),duck)
        pill8(H,(1.172,k*.441,1.063),(.082,.091,.101),.034,seal,0)
        H.rod((1.093,k*.441,1.063),(1.194,k*.441,1.063),.038,bronze,36)
        H.rod((1.083,k*.441,1.063),(1.104,k*.441,1.063),.029,cove,36)
        A.box((1.08,k*.451,1.073),(.012,.004,.019),mint,(.761,0,0))
        # Adjustable fabric head pad and twin retracting shoulder belts.
        py=k*1.27
        pill8(P,(-1.557,py,1.056),(.217,.857,1.266),.248,bone,0)
        pill8(P,(-1.676,py,1.054),(.047,.763,1.152),.243,duck,0)
        pill8(P,(-1.707,py,1.286),(.046,.576,.419),.121,cove,0)
        pill8(H,(-1.736,py,1.294),(.022,.47,.18),.052,tint,0)
        label((-1.752,py,1.326),'P I L O T' if k==1 else 'S Y S T E M S',.034,print8)
        label((-1.752,py,1.252),'0 3    /    L O C K' if k==1 else '0 2    /    L O C K',.026,mint)
        for z in (.718,.886,1.589):
            pill8(H,(-1.706,py,z),(.037,.566,.081),.032,seal,0)
            for j in range(11):
                H.box((-1.731,py-.23+j*.046,z),(.026,.022,.063),bronze if j==0 and z<.84 else steel)
        for side in (-1,1):
            y=py+side*.323
            P.rod((-1.726,y,.638),(-1.726,y,1.379),.033,duck,20)
            H.rod((-1.732,y,.887),(-1.732,y,1.179),.037,bronze,20)
            pill8(H,(-1.718,y,1.468),(.076,.116,.154),.043,cove,0)
            H.box((-1.754,y,1.474),(.037,.086,.042),mango)
            strap8=radiused8([(-1.54,y,1.458),(-1.407,y,1.55),(-1.262,py+.268*side,1.381),
                         (-1.101,py+.154*side,.927),(-1.03,py+.057*side,.714)])
            for p,q in zip(strap8,strap8[1:]):H.rod(p,q,.057,duck,thick=.018)
        # Flight controls. Ribbed grips, guarded trim and a capacitive arc.
        for i in (-1,1):
            y=py+.529*i
            pill8(P,(.143,y,1.056),(.366,.143,.081),.059,duck)
            H.rod((.058,y,1.094),(-.021,y,1.247),.038,bronze,24)
            for j in range(8):
                u=j/8
                q=V((.035-.055*u,y,1.151+.111*u))
                H.ring(q,(-.05,0,.11),.046,.016,.012,cove,20)
            pill8(H,(-.034,y,1.265),(.098,.116,.086),.035,opal)
            H.rod((-.056,y,1.306),(-.061,y,1.325),.021,mango if i==1 else spruce,16)
        for j in range(3):
            y=py+(j-1)*.28
            pill8(H,(.254,y,1.029),(.227,.24,.041),.044,cove)
            for a in range(5):
                H.box((.246,y+(a-2)*.041,1.062),(.093,.031,.021),opal if j!=1 else seal)
                A.box((.272,y+(a-2)*.041,1.077),(.011,.018,.01),mint if a!=2 else warm)
    for k in range(-3,4):
        u=k*1.76
        pill8(P,(5.645,u,3.667),(.211,1.564,.32),.151,opal,0)
        pill8(P,(5.528,u,3.633),(.061,1.187,.15),.071,cove,0)
        pill8(A,(5.487,u,3.641),(.061,.969,.031),.014,cold,0)
        pill8(P,(5.541,u,.753),(.433,1.708,.382),.145,bone,0)
        for j in range(13):
            H.box((5.317,u+(j-6)*.099,.781),(.076,.047,.141),duck,(0,-.135,0))
        for j in (-1,1):
            for i in range(7):
                z=.952+.354*i
                x=6.061-.339*(z-.68)
                H.box((x,u+j*.829,z),(.23,.127,.184),duck if i%3 else bronze,(0,-.327,0))
                H.box((x-.122,u+j*.829,z),(.04,.079,.132),seal,(0,-.327,0))
                H.rod((x-.153,u+j*.829,z),(x-.119,u+j*.829,z),.016,bright,12)
    # The armillary projection mounts inside the feed ring with a separate
    # inspection cover. Its amber line is on the real protected power bus.
    for i in range(2):
        z=.961+.794*i
        for j in (-1,1):
            pill8(P,(1.252,j*.381,z),(.177,.401,.067),.031,opal,0)
            for k in range(12):
                y=j*(.226+k*.027)
                P.box((1.151,y,z),(.021,.011,.039),seal)
                if i==1 and k%5==1:A.box((1.137,y,z),(.012,.006,.023),warm)
    P.put('Flight • clean panels',None,.005,2)
    H.put('Flight • restraint and controls',None,.0014,2)
    A.put('Flight • indicators',None,.0007,1)
    light('Indirect wash',(1.976,.261,2.615),(1.27,0,1.08),(.955,.83,.697),14.,1.2,'AREA',.481)
    for k in (-1,1):
        light('Seat fill',(-3.422,.604*k,2.33),(-1.,1.161*k,1.261),(.824,.936,1.),11.2,1.38,'AREA',1.713)
        light('Bench',(.561,.771*k,2.31),(1.134,.462*k,1.27),(.97,.825,.674),6.37,.78,'AREA',.243)
flightseat8()
