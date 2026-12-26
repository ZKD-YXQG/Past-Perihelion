"""Raster for the real recessed OLED in the forward console.
python Art/Prologue/Bootstrap.py  (run before the 60p bridge renders)
"""
import Telemetry as tty
from Telemetry import C,B,D,WHT,ICE,HOT,OFF,FG,step,dim,line,arc,ring,plot,text,polar,cross,focus,gauge
import cv2 as cv
import numpy as np
from math import pi,tau,cos,sin,exp
import os
from pathlib import Path

def draw(t,early):
    frame=np.empty((960,2400,3),dtype=np.uint8);tty.frame=frame;frame[:]=(2,9,17)
    g=step(t,.084,.264) if early else 1
    begin=.21 if early else 2.81
    done=3.14 if early else 9.84
    life=step(t,begin,done)
    shocks=() if early else (0.34,2.79,5.38,7.43,9.91)
    hits=sum(t>=v for v in shocks)
    heat=sum(exp(-((t-u)/.17)**2) for u in shocks)
    warn=not early and life<1
    for x in range(42,2370,41):
        line((x,24),(x,38 if x%3 else 45),D,2)
    for row in (100,857):line((40,row),(2359,row),B,2)
    for x in (40,672,1570,2358):line((x,124),(x,835),D,3)
    for i in range(4):
        plot([(63+20*i,55),(75+20*i,55),(70+20*i,82),(58+20*i,82)],HOT if warn else ICE,1,True)
    text(178,38,'A S T E R I A    /    0 7',36,WHT)
    text(760,45,'KEPLER YARD    /    GEO' if early else 'AEGIR    /    RING PLANE',29,FG)
    text(1620,42,'CURRENT LIMIT    /    027 A' if early else 'WATCHDOG     /     K - 12',30,HOT if warn else ICE)
    text(2326,42,'T + %05.2f'%t,29,C,1)
    text(78,149,'STARTUP' if early else 'INTERRUPT',57,WHT)
    text(80,231,'POWER ON SELF TEST' if early else 'SHIELD CONTACTS',30,HOT if warn else ICE)
    dark=(11,28,40)
    if early:
        for k in range(5):
            start=.22+.47*k;rate=step(t,start,start+.65)
            paint=ICE if rate==1 else HOT if rate else B
            y=336+96*k
            text(80,y,['01     DC LINK','02     MEMORY','03     NAV BUS','04     ACTUATORS','05     DEFLECTOR'][k],33,FG if rate==0 else WHT)
            text(616,y,'OK' if rate==1 else 'TEST' if rate else '---',34,paint,1)
            gauge(83,y+62,539,rate,paint)
    else:
        text(73,295,'%02d'%hits,127,OFF if heat>.1 else HOT)
        text(289,333,'/     02',48,FG)
        text(289,387,'LIMIT',26,HOT)
        for k in range(5):
            start=shocks[k];y=474+65*k
            text(81,y,'K%d'%(12+k),30,FG)
            gauge(182,y+20,344,step(t,start,start+.16)*(.47+k*.13),HOT if k<2 else OFF)
            text(620,y,'+%.1f'%start if t>=start else '--',27,FG,1)
    # A spherical core is loaded into the readout before it rises into space.
    o=(1117,462)
    for i in range(172):
        a=i/172*360-90
        c=ICE if i/172<life else D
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
    text(o[0],337,'SYS   /   01',30,FG,.5)
    text(o[0],389,'%03d'%round(life*100),111,WHT,.5)
    text(o[0],556,'PERCENT',21,ICE if life==1 else B,.5)
    text(o[0],785,'PRIMARY    /    ONLINE' if life>=1 else 'BOOTSTRAP' if early else ('PRIMARY    /    RESUME' if hits>=2 else 'PRIMARY    /    SLEEP'),31,ICE if life>=1 else HOT,.5)
    # Electrical loads plus a history of real impact ticks.
    text(1619,147,'FOREGROUND TASK',29,FG)
    mode='FLIGHT READY' if life>=1 and early else 'TAKING CONTROL' if life>=1 else 'LINK CHECK' if early else 'RESTORE CACHE' if hits>=2 else 'BASIC FLIGHT'
    text(1615,209,mode,54,ICE if life>=1 else HOT if warn else WHT)
    blocks=['01    PRECHARGE','02    CLOCK SYNC','03    CHECKSUM','04    SENSORS','05    HARDWARE','06    COMMAND']
    for k,b in enumerate(blocks):
        y=331+k*51
        active=life*6>=k+1
        text(1621,y,b,31,WHT if active else B)
        text(2310,y,'PASS' if active and early else 'LINKED' if active else 'WAIT',28,ICE if active else FG,1)
    for i in range(8):line((1622,667+17*i),(2318,667+17*i),D,2)
    plot([(1620+j*2.11,732.-17*life*sin(.092*j+t*6)-48*sum(exp(-((t-4.+j/82-v)*14)**2) for v in shocks)-5.*sin(t*12+j*.31)) for j in range(330)],C if not warn else HOT,4)
    text(73,885,'ACCESS    /    YARD POWER' if early else 'ACCESS    /    LOCAL RESERVE',26,FG)
    text(957,881,'PRIMARY CORE    /    ONLINE' if life==1 else 'LIFE SUPPORT    /    LOCAL',30,ICE if life==1 else C)
    text(2321,879,'BUS  A    /    %05.1f V'%(48*step(t,.121,.66) if early else 48.-heat*7.23),31,FG,1)
    if early and g<1:
        frame[int(960*g):]=0
        line((0,round(g*954)),(2399,round(g*954)),ICE,5)
    if heat>.3:
        for k in [1,2,3]:frame[132*k+23:132*k+49]=np.roll(frame[132*k+23:132*k+49],int(heat*k*7),axis=1)
    frame[::4]=(frame[::4].astype('uint16')*7//8).astype('B')
    return frame

if __name__=='__main__':
    cv.setNumThreads(1)
    for name,total in [('post',300),('interrupt',900)]:
        out=tty.cache/'altimeter60'/name;out.mkdir(parents=True,exist_ok=True)
        for i in range(total):
            dest=out/('%04d.jpg'%(i+1))
            tmp=dest.with_name('work_'+dest.name)
            assert cv.imwrite(str(tmp),draw(i/60,name=='post')[:,:,::-1],[cv.IMWRITE_JPEG_QUALITY,98])
            os.replace(tmp,dest)
            if i%120==0:print(name,i,flush=True)
    print('BRIDGE_DISPLAYS_OK')
