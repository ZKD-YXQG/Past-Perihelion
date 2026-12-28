"""K-04 deck cleaner. Axle, rollers, brushes and lidar run on the actual
distance travelled. This same asset passes through the edit into the ward.
"""
def porter8():
    times=audit_passage()
    print('PASSAGE CUES',times,flush=True)
    root8=axis('K-04 / linen service')
    root8['purpose']='Wet cleaning, return via CRYO-07'
    root8['request_s']=REQUEST;root8['safe_s']=SAFE;root8['motor_s']=START
    status=lum8('K04 interlock',teal8,1.771)
    evolve8(status,[(0,teal8,1.3),(REQUEST-.14,teal8,1.3),(REQUEST+.1,gold8,2.36),
                    (VERIFY,gold8,2.1),(SAFE,teal8,3.1),(GO,teal8,1.91),(PARK,teal8,.8)])
    tyre=powder8('Non-marking tyre',(.019,.025,.029),281.,.771)
    # Replaceable wet cartridge. The bin tapers under the scanner pedestal.
    B=Parts();H=Parts();F0=Parts();R=Parts()
    for z,x,w,d,h,r,m in [
        (.163,0,.931,.541,.144,.126,seal),(.238,0,1.038,.725,.142,.173,cove),
        (.296,-.017,1.117,.788,.106,.211,tyre),(.302,-.014,1.12,.801,.031,.199,mango),
        (.366,-.018,1.093,.774,.126,.197,opal),(.446,-.039,1.019,.717,.097,.182,duck),
        (.49,-.041,1.024,.731,.043,.193,cove),(.546,-.032,1.,.721,.099,.198,bone),
        (.606,-.133,.736,.577,.036,.151,opal),(.629,-.142,.64,.481,.021,.121,bronze),
        (.643,-.142,.626,.466,.026,.122,cove),(.658,-.146,.557,.406,.031,.107,duck)]:
        pill8(B,(x,0,z),(w,d,h),r,m)
    # Camera sees the trailing face, the scrub berth ID and occupancy ribbon.
    for x,w,h,r,m in [(-.550,.527,.216,.066,duck),(-.563,.498,.194,.057,seal),
                      (-.569,.476,.172,.048,tint)]:
        pill8(H,(x,0,.463),(.016,w,h),r,m,0)
    lettering8((-.580,.088,.476),'K 04',.083,print8,root8)
    lettering8((-.581,.089,.416),'D E C K    C A R E',.017,print8,root8)
    pill8(H,(-.58,-.118,.482),(.007,.141,.037),.017,status,0)
    for i in range(6):
        H.box((-.583,-.058-.023*i,.43),(.011,.016,.019),status if i<4 else cove)
    # Rubber skirt and the thin transverse drying blade trail both drive wheels.
    for z,w,x,h,m in [(.109,.76,-.462,.037,cove),(.083,.728,-.478,.041,opal),
                      (.057,.71,-.461,.023,bronze),(.034,.689,-.464,.041,seal)]:
        pill8(B,(x,0,z),(.069,w,h),.023,m)
    for k in (-1,1):
        for j in (.114,.159):
            B.rod((-.384,k*.23,j+.036),(-.445,k*.228,.094),.012,bronze,12)
        for j in (0,1):
            v=k*(.242+.038*j)
            H.box((-.451,v,.132),(.091,.024,.048),mango)
        H.box((-.067,.375*k,.411),(.466,.037,.112),cove)
        H.box((-.044,.395*k,.429),(.389,.011,.028),status)
        H.box((-.176,.391*k,.543),(.091,.04,.093),spruce)
        H.box((-.176,.417*k,.536),(.039,.016,.077),bronze)
        for j in range(7):
            H.box((.105+j*.029,k*.358,.545),(.013,.033,.058),seal,(0,-.29,0))
        B.rod((-.379,k*.137,.655),(-.379,k*.137,.701),.018,bronze)
        B.rod((-.378,k*.157,.703),(-.378,-k*.001,.703),.02,cove,16)
        H.box((-.51,k*.27,.389),(.04,.061,.032),filament8)
        for sign in (-1,1):
            B.rod((-.269+.039*sign,.288*k,.342),(-.351+.031*sign,.379*k,.356),.01,mango)
        H.box((.146,k*.13,.612),(.174,.012,.04),bronze)
    # Upright lidar. Twin emitter baseline and physical pan unit.
    for z,r,w,m in [(.626,.143,.069,seal),(.676,.124,.039,opal),(.715,.082,.046,bronze),
                    (.743,.133,.041,seal),(.767,.131,.017,status)]:
        B.rod((.207,0,z-w/2),(.207,0,z+w/2),r,m,48)
    pod=axis('K-04 / line reader',(.207,0,.782),root8)
    for z,r,w,m in [(.015,.149,.081,tint),(.059,.147,.02,opal),(.074,.133,.011,bone)]:
        R.rod((0,0,z-w/2),(0,0,z+w/2),r,m,48)
    for i in range(3):
        u=(i-1)*.063
        R.rod((.083,u,.011),(.156,u,.011),.026,seal,26)
        R.rod((.154,u,.011),(.159,u,.011),.018,bright if i!=1 else status,24)
        R.rod((.159,u,.011),(.164,u,.011),.012,tint,24)
    for i in range(8):
        a=pi-.402+i*.115
        R.box((.149*cos(a),.149*sin(a),.014),(.009,.011,.012),status if i<5 else cove,(0,0,a))
    R.put('Optical bench / 80 mm',pod,.002)
    B.put('K04 / composite tank',root8,.008,3)
    H.put('K04 / local controls',root8,.0017,2)
    # Individual drive axles and rotating circular microfibre brushes.
    axles=[];brushes=[]
    for side in (-1,1):
        scrub=axis('K04 / floor spindle',(.345,side*.312,.014),root8)
        halo=Parts()
        halo.rod((0,0,.038),(0,0,.214),.054,cove,24)
        halo.rod((0,0,.032),(0,0,.061),.157,seal,40)
        halo.rod((0,0,.039),(0,0,.056),.16,mango,40)
        for i in range(42):
            a=tau*i/42
            halo.rod((.131*cos(a),.131*sin(a),.034),(.201*cos(a-.216),.201*sin(a-.216),.004),.011,
                     duck if i%6 else opal,6)
        halo.put('Polyamide / brush',scrub)
        brushes.append((scrub,side))
        for x in [-.24,.16]:
            wheel=axis('K04 / traction',(x,side*.31,.149),root8)
            A=Parts()
            A.lathe((0,0,0),Y,[(-.049,.123),(-.043,WHEEL),(.043,WHEEL),(.049,.123)],tyre,40)
            A.rod((0,0,0),(0,side*.052,0),.096,opal,32)
            A.rod((0,side*.052,0),(0,side*.058,0),.066,duck,32)
            A.rod((0,side*.057,0),(0,side*.06,0),.034,bronze,32)
            for k in range(6):
                a=k*pi/3
                A.box((.068*cos(a),.053*side,.068*sin(a)),(.046,.012,.016),mango if k==0 else seal,(0,-a,0))
            A.put('Traction • tread',wheel,.003,1)
            axles.append((wheel,side))
    F0.box((.476,0,.228),(.046,.377,.04),status)
    F0.box((.458,0,.166),(.067,.497,.012),filament8)
    F0.put('Scanner • downward',root8,.003)
    light('Surface inspection',(.44,0,.164),(.696,0,0),(.52,.85,.93),2.17,.14,'AREA',.454,root8)
    light('Squeegee light',(-.507,0,.178),(-.705,0,0),(.131,.893,.876),1.41,.43,'AREA',.067,root8)
    # Integrate centreline arc length for the tyres. Differential distance
    # adds the actual turning radius instead of spinning after a stop.
    old=cart(0.)
    length8=0.
    angle8=0.
    origin=13. if shot=='vault' else 0.
    for i in range(17*fps+1):
        time=i/fps
        x,y,theta=cart(time)
        length8+=hypot(x-old[0],y-old[1])
        angle8+=theta-old[2]
        old=x,y,theta
        if time<origin-.1 or time>origin+sec+.1:continue
        frame=1+fps*(time-origin)
        pos(root8,(x,y,0),frame)
        kv(root8,'rotation_euler',(0,0,theta),frame)
        for wheel,k in axles:kv(wheel,'rotation_euler',(0,(length8-k*.31*angle8)/WHEEL,0),frame)
        for brush,k in brushes:kv(brush,'rotation_euler',(0,0,k*(length8*6.46+min(time,HALT)*.24)),frame)
        angle=-.28*sin(2.5*time)*(1.-ease((time-4.5)/1.7))
        angle+=.316*ease((time-REQUEST+.35)/.53)-.316*ease((time-SAFE)/.66)
        kv(pod,'rotation_euler',(0,0,angle),frame)
    return root8
porter_root=porter8()
