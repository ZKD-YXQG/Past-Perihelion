"""Stillwater. Same gallery, same numbered seats, same neutral camera
response before and after the door. Hibernation follows the last service run.
"""
dormant=shot=='pulse'
alarm=shot=='flash'
transit=shot=='crossing'
over=not dormant
s.view_settings.exposure=-.515 if not dormant else -.184
s.cycles.max_bounces=4
s.cycles.diffuse_bounces=1
s.cycles.sample_clamp_indirect=1.52
s.cycles.sample_clamp_direct=12.
s.cycles.transparent_max_bounces=8
load('Sleeper')
def copytree(src,where):
    # Query the child table once when the master is fabricated.
    dup=src.copy();s.collection.objects.link(dup);dup.parent=where
    for c in child_cache.get(src,()):copytree(c,dup)
    return dup
rack=isolate8()
child_cache={ob:tuple(ob.children) for ob in [rack,*rack.children_recursive]}
slots=[]
first=7 if dormant else 5 if shot=='stasis' else 0
last=8 if dormant else 11
for i in range(first,last):
    for j in (-2,-1,1,2) if not dormant else (-1,):
        slots.append((i*BERTH_PITCH,j*2.886,(1 if j>0 else -1)*1.067,36+4*i+(-2,-1,1,2).index(j)))
rootRack=axis('Vault • thermal stations')
all_racks=[]
for j,(x,y,u,num) in enumerate(slots):
    if j==0:q=rack;q.parent=rootRack
    else:q=copytree(rack,rootRack)
    q.location=(x,y,0);q.rotation_euler.z=u
    q['berth_id']=num
    all_racks.append(q)
    label((.057,.121,2.884),'07   /   %03d'%num,.098,print8,q)
    label((.057,-.268,2.927),'C R Y O',.032,status8,q)
    label((.057,-.27,2.841),'D E C K',.032,print8,q)
assert not dormant or all_racks[0]['berth_id']==65
if dormant:
    r=all_racks[0]
    cradle=next(obj for obj in r.children if obj.name.startswith('Isolation tub'))
    # One moving luminous marker above a real 3D trace on the same monitor.
    dot=sphere('Pulse • contact',(-.594,0,-.154),.0041,keylit,cradle,20)
    for j in range(1,N+1):
        t=((j-1)/fps*.439+.084)%1.
        v=(t*2.2)%1.
        amp=.281*exp(-((v-.53)/.027)**2)-.139*exp(-((v-.58)/.034)**2)+.053*exp(-((v-.37)/.055)**2)+.061*exp(-((v-.76)/.089)**2)
        pos(dot,(-.594,.480*(.45-.52*t),-.154+.191*amp),j)
        kv(dot,'scale',(.0041 if v<.43 or v>.61 else .0061,)*3,j)
    for m in (lamp,cold,filament8,status8,dim,thin,warm,print8):emiss(m).default_value*=.021
    for t,gain in [(0,.011),(1.412,.021),(2.146,.454),(2.82,1.12),(3.51,1.98),(5.17,1.13),(6.32,2.14),(7.612,1.231)]:
        kv(emiss(keylit),'default_value',gain,1+fps*t)
elif alarm:
    # A runaway bus pulse with one rise and one decay, then a steady escape
    # circuit. Luminaires do not generate repeated single-frame strobes.
    for m in (lamp,cold,filament8,status8,thin,keylit,mint):
        start=emiss(m).default_value
        for t,k in ((0,1.),(.417,1.),(.864,1.21),(1.218,.034),(1.52,.013),(2.45,.086)):
            kv(emiss(m),'default_value',start*k,1+fps*t)

def ward8():
    Q=Parts();M8=Parts();R=Parts();L=Parts()
    safety=lum8('Ward base lights',(.748,.923,.941),.013 if dormant else .693)
    # No secondary camera, reflection card or exposure adaptation across the cut.
    # The overhead lights switch off behind the trolley, from near bays to far.
    for i in range(-2,12):
        if dormant and i not in range(4,11):continue
        x=i*BERTH_PITCH
        Q.box((x,0,-.144),(2.641,15.,.212),seal)
        Q.box((x,0,3.733),(2.641,15.,.374),cove)
        for j in range(-4,5):
            Q.box((x,1.533*j,-.037),(2.638,1.528,.081),floor)
            pill8(Q,(x,1.533*j,3.51),(2.563,1.509,.175),.256,bone if j%2 else opal)
        for k in (-1,1):
            Q.box((x,k*7.116,1.763),(2.641,.379,3.674),duck)
            pill8(Q,(x,k*6.812,1.764),(2.521,.251,3.164),.315,opal,1)
            Q.box((x,k*1.563,.044),(2.621,.091,.08),cove)
            Q.box((x,k*1.563,.089),(2.617,.044,.029),bronze)
            R.box((x,k*.701,.009),(2.43,.019,.007),spruce)
            L.box((x,k*1.51,.036),(2.418,.016,.012),safety)
            for j in (-1,1):
                R.box((x+j*1.126,k*.661,.008),(.144,.018,.006),bronze)
            if i%2==0:
                for j in range(4):R.box((x+j*.064,k*.548,.008),(.025,.171,.005),canvas,(0,0,k*.341))
            # Lateral air exchangers are hidden behind arched pressure baffles.
            section=[(6.81,.14),(6.81,2.59),(6.784,2.846),(6.69,3.002),(6.47,3.21),
                     (6.24,3.285),(5.833,3.331),(2.76,3.331),(1.428,3.318),
                     (1.127,3.265),(.923,3.214),(.74,3.181),(0.,3.18)]
            profile=[(k*y,z) for y,z in section]+[(k*y,z+.152) for y,z in section[:5:-1]]
            profile+=[(k*(y+.145),z+.071) for y,z in section[5::-1]]
            shaped_plate(Q,x-1.241,.197,profile,cove if i%3 else spruce)
            for y in (1.212,4.26):
                pill8(M8,(x,k*y,3.358),(2.352,.511,.196),.247,duck)
                pill8(M8,(x,k*y,3.244),(2.183,.368,.057),.166,seal)
                pill8(L,(x,k*y,3.193),(1.941,.167,.048),.082,safety)
                for j in (-1,1):R.box((x,k*y+j*.154,3.206),(1.837,.019,.041),bronze)
            if i>=0:
                # Individual acoustic dividers with a soft radius above the head.
                pill8(Q,(x+.866,k*3.91,1.802),(1.166,.306,2.823),.44,bone,1)
                for j in range(5):
                    pill8(R,(x+.444+j*.174,k*3.739,1.989),(.081,.044,1.306),.039,canvas,1)
                pill8(Q,(x-.43,k*3.867,.851),(1.397,.442,1.331),.289,duck,1)
                pill8(R,(x-.424,k*3.612,.918),(1.146,.081,.818),.21,opal,1)
        pill8(Q,(x,0,3.243),(2.51,1.416,.248),.426,cove)
        pill8(Q,(x,0,3.114),(2.32,1.232,.058),.386,duck)
        # One contactor per bay, with a warm diffused light in the clean zone.
        zone=lum8('Ceiling cassette %02d'%i,linen8,1.83)
        hood=Parts()
        pill8(hood,(x,0,3.073),(2.12,.945,.043),.398,zone)
        hood.put('Opal diffuser %02d'%i,rootRack,.005)
        lamp8=light('Cassette %02d'%i,(x,0,2.991),(x+.033,0,.29),(.996,.906,.791) if i%3==1 else (.733,.878,1.),
                    68.,1.992,'AREA',4.221)
        power=67. if i>=0 else 45.
        if dormant:
            kv(lamp8.data,'energy',.566,1)
            emiss(zone).default_value=.029
        elif alarm:
            for t,v in [(0,.469),(.357,.47),(.923,3.2),(1.17,.012),(3.,.013)]:
                kv(lamp8.data,'energy',v*power,1+t*fps)
                kv(emiss(zone),'default_value',v*1.26,1+t*fps)
        else:
            t0=3.16+i*.823
            if shot=='stasis':t0-=14.
            if transit:t0+=13.
            for t,v in [(t0-36.,1.),(t0,1.),(t0+.827,.422),(t0+1.58,.195),(t0+33.,.195)]:
                kv(lamp8.data,'energy',power*v,1+t*fps)
                kv(emiss(zone),'default_value',v*2.43,1+t*fps)
        if i%2:
            for k in (-1,1):
                rec=light('Wash / cradle',(x-.41,k*1.194,1.635),(x+.762,k*2.424,1.311),
                    (.399,.767,.829) if i%3 else (.971,.632,.391),.282 if dormant else 8.67,.911,'AREA',1.68)
                if alarm:
                    for t,v in [(0,6.),(.832,8.),(1.24,.843),(3.,.41)]:kv(rec.data,'energy',v,1+t*fps)
    Q.box((29.837,0,1.723),(1.12,17.131,4.68),cove)
    if over:hatch(28.942,'08')
    if not transit:Q.box((-6.814,0,1.59),(1.,17.131,4.68),seal)
    for b,n,radius in [(Q,'Pressure ward',.006),(M8,'Intake',.002),(R,'Cuffs',.001),(L,'Guide lights',0)]:
        b.put(n,None,radius,2)
ward8()
if shot=='vault':
    load('Medical')
    camera(lambda t:passage(13.+t*(N-1)/fps),aperture=7.6)
elif alarm:
    # A short transient on the ceiling circuit, reflected by the opposing
    # pressure shells, followed by stable emergency illumination.
    flash=light('Surge',(12.433,.172,2.804),(.14,0,1.),(.679,.803,1.),0,3.12,'AREA',2.492)
    for t,gain in [(0,42),(.341,724),(.818,27184),(.966,39851),(1.109,11362),(1.249,81),(1.379,0)]:
        kv(flash.data,'energy',gain,1+t*fps)
    for k in range(5):
        emergency=light('Reserve',(3.29+k*4,.147,2.869),(6.+4*k,0,.681),(1.,.183,.039),0,1.14,'AREA',2.63)
        for t,gain in [(0,0),(1.279,0),(1.692,96),(2.481,68),(3.1,72)]:
            kv(emergency.data,'energy',gain,1+(t+k*.091)*fps)
    camera(lambda t:((4.16+1.47*t,.11-.17*t,1.465-.063*t),(14+1.6*t,0,1.321-.012*t),28.,1.1+1.6*t))
elif dormant:
    def wardlocal(p):return r.location+r.rotation_euler.to_matrix()@V(p)
    light('Backup cut-out',wardlocal((-1.622,.733,2.039)),wardlocal((-.432,0,1.341)),ice,4.1,.166,'AREA',1.136)
    low=light('Battery',wardlocal((-1.4,-.164,1.179)),wardlocal((-.712,0,1.422)),(.193,.796,.714),.112,.416,'AREA',.192)
    for t,gain in [(0,.096),(1.63,.096),(2.32,.86),(3.486,1.841),(6.83,2.399)]:
        kv(low.data,'energy',gain,1+t*fps)
    camera(lambda t:(wardlocal((-1.934+.318*t,.291-.343*t,1.662-.108*t)),
                     wardlocal((-.655,.023,1.496-.035*t)),38.7-3.6*t,-11.9+6.1*t),aperture=6.81)
