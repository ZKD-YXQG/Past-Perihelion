"""Raster for the real recessed OLED in the forward console.
python Art/Prologue/Bootstrap.py  (run before the 60p bridge renders)
"""
import Telemetry as tty
from Watchdog import CONTACTS,RESUME,ONLINE,AUTHORITY,observe,FIRST_SHOCK,stress
from Telemetry import C,B,D,WHT,ICE,HOT,OFF,FG,step,dim,line,arc,ring,plot,text,polar,cross,focus,gauge
import cv2 as cv
import numpy as np
from math import pi,tau,cos,sin,exp
import os
from pathlib import Path

from BootDisplay import board,mono,block,STAGES,WHITE,MINT,SOFT,BLUE,GOLD,SKY
from Edit import length

def powerup(t):
    # An independent service ROM is the only thing alive before the rack
    # controllers can draw their own raster. No random cut-to-black frames.
    live=board(t)
    if t>=1.46:return live
    image=np.zeros_like(live);tty.frame=image
    if t<.108:return image
    age=t-.108
    image[:]=(2,8,13)
    line((65,97),(2332,97),B,2)
    mono(68,32,'ASTERIA 07   /   OFFLINE SERVICE TERMINAL',35,ICE)
    mono(2325,36,'LC-07   //   REMOTE START',30,SKY,1)
    progress=step(age,.124,1.068)
    m=round(119*progress)
    for k in range(3):
        x=65+k*768
        title=['00  /  COLD BOOT','01  /  LINE TEST','02  /  CLOCK TREE'][k]
        mono(x,141,title,30,WHITE)
        for i in range(17):
            channel=(m//2)+i-17-4*k
            if channel<0:continue
            rack=channel//8
            msg=('POWER A','POWER B','ECC RAM','LOOP TX','LOOP RX','ACC / X','ACC / Y','CLOCK A')[channel%8]
            color=MINT if i>14 else FG
            mono(x,205+35*i,'B%02d  %02d / %02d    %s'%(k,rack,channel%8,msg),25,color)
            mono(x+549,205+35*i,'%04d K'%(8*(channel+1)),23,FG,1)
            mono(x+686,205+35*i,'SCAN' if i==16 else 'PASS',23,GOLD if i==16 else color,1)
        if k>0:line((x-39,128),(x-39,846),D,2)
        for i in range(43):
            block(x+i*16,846,12,14,MINT if i<43*progress else D)
    mono(64,893,'PRIMARY BUS   /   '+('DISPLAY ONLINE' if progress>=1. else 'PRE-CHARGE'),21,ICE)
    mono(2336,893,'DOCK 03    /    KEPLER OPERATIONS',21,SOFT,1)
    if age<.31:
        y=round(step(age,.0,.31)*958)
        image[y:]=0
        line((45,y),(2352,y),ICE,3)
    if t>1.068:
        y=round(960*step(t,1.068,1.46))
        image[:y]=live[:y]
        if y<958:line((38,y),(2350,y),ICE,4)
    tty.frame=image
    return image

def emergency(t):
    frame=np.empty((960,2400,3),dtype=np.uint8);tty.frame=frame;frame[:]=(2,9,17)
    life=step(t,RESUME,ONLINE)
    shocks=CONTACTS
    watch=observe(t)
    awake=t>=RESUME
    capacity=watch.power
    steer=watch.course
    hits=sum(t>=v for v in shocks)
    heat=sum(exp(-((t-u)/.17)**2) for u in shocks if t>=u)
    warn=(capacity or steer) and life<1
    for x in range(42,2370,41):
        line((x,24),(x,38 if x%3 else 45),D,2)
    for row in (100,857):line((40,row),(2359,row),B,2)
    for x in (40,672,1570,2358):line((x,124),(x,835),D,3)
    for i in range(4):
        plot([(63+20*i,55),(75+20*i,55),(70+20*i,82),(58+20*i,82)],HOT if warn else ICE,1,True)
    text(178,38,'A S T E R I A    /    0 7',36,WHT)
    text(760,45,'AEGIR    /    RING PLANE',29,FG)
    text(1620,42,'WATCHDOG     /     K - 12',30,HOT if warn else ICE)
    text(2326,42,'T + %05.2f'%t,29,C,1)
    text(78,149,'DEFLECTION',57,WHT)
    text(80,231,'COIL RECHARGE    /    WINDOW',30,HOT if warn else ICE)
    dark=(11,28,40)
    text(74,286,'%.1f s'%watch.recharge,84,HOT if capacity else WHT)
    text(621,315,'/   %.1f s'%watch.window,51,FG,1)
    gauge(84,416,530,watch.recharge/3.,HOT if capacity else ICE)
    target=84+530*watch.window/3.
    line((target,386),(target,454),WHT,5)
    text(80,478,'RESERVE TOO LOW' if capacity else 'INTERCEPT READY',41,HOT if capacity else ICE)
    text(80,576,'LOAD    %03d   /   100 %%'%round(watch.load*100),33,HOT if watch.shock else FG)
    line((83,662),(610,662),HOT,2)
    curve=[]
    for i in range(235):
        u=t-6.4+6.4*i/234
        magnitude=stress(u)
        strain=sum(.082*exp(-(u-hit)*6.)*sin(57*(u-hit)) for hit in shocks if u>hit)
        curve.append((84+2.24*i,756-94*(magnitude+strain)))
    plot(curve,OFF if watch.shock else C,4)
    text(79,780,'LOG  /  %02d IMPULSES'%hits,25,FG)
    # A spherical core is loaded into the readout before it rises into space.
    o=(1117,462)
    for i in range(172):
        a=i/172*360-90
        c=(ICE if awake else HOT if watch.shock else SKY) if i/172<(life if awake else watch.load) else D
        line(polar(o,273,a),polar(o,299 if i%6==0 else 287,a),c,5 if i%6==0 else 3)
    for k in (210,226,251):arc(o,k,-90,-90+max(.1,360*life),B,2)
    for k in range(6):
        a=k*60-t*46.
        arc(o,190,a,a+36,C if k/6<life else B,5)
        arc(o,194,a+19,a+28,ICE if k/6<life else D,2)
    for k in range(4):
        a=45+90*k
        line(polar(o,201,a),polar(o,327,a),B,2)
        cross(polar(o,330,a),9,C)
    text(o[0],337,'WAKE BUS' if awake else 'IMPACT LOAD',32,FG,.5)
    text(o[0],389,'%03d'%round((life if awake else watch.load)*100),111,HOT if watch.shock and not awake else WHT,.5)
    text(o[0],556,'PERCENT' if awake else 'LIMIT  100%',26,ICE if awake else HOT,.5)
    text(o[0],785,'UPLINK    /    READY' if life>=1 else ('WAKE REQUEST' if awake else 'LOAD EXCEEDED' if watch.shock else 'WATCHING'),31,ICE if life>=1 else HOT,.5)
    tone=HOT if steer else ICE
    text(1622,143,'AVOIDANCE    /    AUTO LIMIT',30,FG)
    text(1622,199,'%.1f°'%watch.turn,78,tone)
    text(2310,231,'/   %.1f°'%AUTHORITY,52,FG,1)
    # A steering corridor with the authorised envelope and the
    # independently propagated track. Contact count is only a log.
    for j in range(7):line((1620,359+j*36),(2310,359+j*36),D,2)
    for j in range(13):line((1620+j*57,359),(1620+j*57,575),D,2)
    line((1621,508),(2309,508),B,4)
    line((1621,409),(2309,409),B,3)
    route=[]
    for j in range(155):
        f=j/154
        route.append((1621+685*f,458-81.6*watch.turn*f*f))
    plot(route,tone,6)
    focus(route[-1],17,tone)
    text(1620,603,'TURN NOT AUTHORISED' if steer else 'INSIDE CORRIDOR',37,tone)
    text(1620,703,'REPLAN REQUIRED' if awake else 'CHECKING' if steer else 'MONITOR',36,HOT if awake else WHT)
    for k,flag in enumerate((capacity,steer,watch.shock)):
        x=2033+118*k
        base=HOT if flag else D
        focus((x,728),36,base,4)
        text(x,703,'1' if flag else '0',35,base,.5)
    text(1620,784,'WAKE LINK  /  OPEN' if life==1 else 'TRANSFER  /  AUTHORITY' if awake else 'BASIC  /  HOLD',26,ICE if life==1 else FG)
    # Separate the state of the watch program from the sleeping core.
    # A frame-synchronous incident buffer surrounds the recovery lens.
    for i,tm in enumerate(shocks):
        loc=(725,130+47*i)
        x,y=loc
        if t>=tm:
            block(x,y+3,7,20,HOT)
            mono(x+20,y,'I%02d  +%.2f'%(i+1,tm),19,HOT if t-tm<.7 else FG)
        else:mono(x+20,y,'I%02d  --.--'%(i+1),19,D)
    mono(1523,131,'GUARD / K-12',18,ICE,1)
    mono(1523,169,'HOLD  %03d ms'%round(1000*min(.70,max(0,t-FIRST_SHOCK))),18,FG,1)
    mono(1523,208,'%d OF 3'%sum([steer,capacity,watch.shock]),19,HOT if warn else ICE,1)
    for j in range(12):
        k=704+j*19
        for n in range(7):
            x=1516-15*n
            block(x,k-94,9,9,HOT if warn and n<1+(j%3) else dim(B,.39+.33*life+.17*sin(.6*j+t*2.+n)))
    for j,ang in enumerate((0,90,180,270)):
        a=t*79*(1. if j%2 else -.7)+ang
        arc(o,224+j*6,a,a+47,SKY if j%2 else ICE,3)
        ring(polar(o,224+j*6,a),5,WHITE,2)
    line((84,546),(614,546),D,1)
    for tm in shocks:
        x=84+530*tm/12.
        if t>=tm:line((x,535),(x,555),HOT,4)
    x=84+530*min(1.,t/12.)
    line((x,533),(x,559),WHT,3)
    mono(74,891,'ACCESS   /   LOCAL RESERVE',27,FG)
    mono(1196,884,'WAKE PACKET   /   SENT' if life==1 else 'IMPACT LIMIT EXCEEDED' if watch.shock else 'LIFE SUPPORT   /   LOCAL',28,ICE if life==1 else C,.5)
    mono(2325,885,'BUS A   /  %05.1f V'%(48.-heat*7.23),30,FG,1)
    return frame

def display(t,name):
    if name=='bootstrap':return powerup(t)
    if name=='post':return board(t,True)
    if name=='interrupt':return emergency(t)
    raise ValueError(name)

if __name__=='__main__':
    cv.setNumThreads(1)
    import sys
    requested=sys.argv[1:] or ['bootstrap','post','interrupt']
    for name in requested:
        assert name in ('bootstrap','post','interrupt')
        total=length[name]*60
        out=tty.cache/'kepler60'/name;out.mkdir(parents=True,exist_ok=True)
        for i in range(total):
            dest=out/('%04d.jpg'%(i+1))
            tmp=dest.with_name('work_'+dest.name)
            assert cv.imwrite(str(tmp),display(i/60,name)[:,:,::-1],[cv.IMWRITE_JPEG_QUALITY,98])
            os.replace(tmp,dest)
            if i%120==0:print(name,i,flush=True)
    print('BRIDGE_DISPLAYS_OK')
