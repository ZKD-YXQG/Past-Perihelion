"""Clean side of the ward. Lanterns, filter panels and authenticated handoff."""
def aircurtain():
    x=ENTRY_X
    qp=Parts();caps=Parts()
    # The K04 passes this sensor before stopping. Bars in the liquid crystal
    # panel equalise once, then chirality is confirmed by both jambs.
    led=lum8('K04 accepted',gold8,.1)
    evolve8(led,[(0,(.031,.074,.071),.1),(REQUEST-.14,(.031,.074,.071),.1),
                 (REQUEST+.071,gold8,2.6),(VERIFY,gold8,2.),(SAFE,teal8,2.92),
                 (GO,teal8,2.),(11.,teal8,.641)])
    for k in (-1,1):
        r=1.488*k
        pill8(qp,(PAD,r,.436),(.191,.104,.592),.077,duck,1)
        pill8(qp,(PAD,r-k*.062,.448),(.156,.034,.485),.044,seal,1)
        for j in range(3):
            qp.rod((PAD,r-k*.091,.323+j*.137),(PAD,r-k*.111,.323+j*.137),.0441,bronze,24)
            qp.rod((PAD,r-k*.111,.323+j*.137),(PAD,r-k*.117,.323+j*.137),.0315,led if j==1 else tint,24)
        pill8(qp,(x-.512,k*.935,1.296),(.091,.087,.602),.034,duck,0)
        pill8(qp,(x-.568,k*.935,1.296),(.022,.026,.421),.012,led,0)
        beamlight=light('Clean side / clear',(x-.584,k*.944,.74),(x-.819,k*.502,.011),
                        teal8,2.13,.173,'AREA',.384)
        for tm,power in [(0,0),(VERIFY,0),(SAFE,3.77),(CLEAR,2.31),(11.827,.136)]:
            kv(beamlight.data,'energy',power,1+tm*fps)
        for j in range(6):
            xt=PAD+.46+j*.208
            pill8(caps,(xt,k*.544,.0055),(.178,.051,.004),.023,cove)
            m=lum8('Signal track',teal8,.01)
            at=REQUEST+j*.121
            evolve8(m,[(0,gold8,.012),(at-.1,gold8,.01),(at+.05,gold8,1.43),(VERIFY,gold8,1.43),
                       (SAFE+.038*j,teal8,2.62),(10.76,teal8,2.24),(11.46,teal8,.032)])
            pill8(caps,(xt,k*.544,.0084),(.151,.026,.0023),.012,m)
    # Jamb placard and optical window on the pod-facing side of the reader.
    pill8(qp,(x-.41,1.365,.964),(.076,.479,.276),.056,duck,0)
    pill8(qp,(x-.462,1.365,.964),(.031,.448,.217),.032,seal,0)
    label((x-.486,1.36,1.021),'S E R V I C E',.038,dim)
    label((x-.486,1.36,.932),'K  04',.084,led)
    for j in range(4):
        qp.box((x-.48,1.535-.103*j,.879),(.015,.089,.005),led)
    qp.put('Access • paired break beams',None,.002,2)
    caps.put('Sterile side / guidance')
    # Ceiling raft with curved acoustic faces and recessed linear luminaires.
    # Broad, shielded emitters stay out of the camera's direct line of sight.
    A=Parts();H=Parts()
    for i in range(10):
        mid=ENTRY_X-.38-.901-i*1.802
        pill8(A,(mid,0,3.006),(1.741,1.712,.089),.233,bone)
        pill8(A,(mid,0,2.959),(1.636,.524,.047),.211,cove)
        pill8(A,(mid,0,2.926),(1.472,.292,.028),.141,filament8 if i%4==0 else print8)
        for k in [-1,1]:
            pill8(A,(mid,k*.59,2.951),(1.426,.377,.044),.147,opal)
            for h in range(4):
                v=k*(.46+h*.074)
                pill8(H,(mid,v,2.924),(1.134,.016,.021),.007,cove,steps=4)
            H.box((mid,k*1.525,.702),(1.631,.041,.031),bronze)
            for x0 in (-.626,.626):
                H.rod((mid+x0,k*1.664,.679),(mid+x0,k*1.511,.702),.019,bronze)
            # Non-slip integral floor chevrons at the transfer point.
            if i not in (0,1):
                for n in [-.782,.782]:
                    H.box((mid+n,k*.539,.005),(.032,.089,.003),spruce)
            if k==1 and i in (1,4,7) or k==-1 and i in (2,5,8):
                # Fill the empty wall bays with soft, replaceable sound pads.
                for j in range(3):
                    pt=(mid-.472+j*.472,k*1.662,1.619)
                    pill8(A,pt,(.449,.076,1.513),.153,canvas if j!=1 else bone,1)
                    H.box((pt[0],k*1.612,1.079),(.392,.034,.082),spruce if j==1 else cove)
                pill8(H,(mid,k*1.594,1.62),(.311,.058,.31),.097,duck,1)
                H.box((mid,k*1.554,1.62),(.213,.041,.051),print8)
                H.box((mid,k*1.552,1.62),(.051,.04,.213),print8)
        # Fixed floor drainage slots either side of the centreline.
        for k in (-1,1):
            for j in range(20):
                H.box((mid+(j-9.5)*.082,k*1.257,.015),(.032,.193,.006),seal,(0,0,.32*k))
    A.put('Gallery / acoustic inserts',None,.005,2)
    H.put('Gallery / flush channels',None,.0012,1)
aircurtain()
