"""Animated commissioning instrument for the recessed flight-deck panel.

All drawing is in display pixels. Timed transactions, the six bus controllers,
the voltage trace, the point lattice and the write head share one timebase.
The display is a light-emitting surface inside the 3D shot.
"""
# SPDX-License-Identifier: MIT
import math
import os
from pathlib import Path
from functools import lru_cache
from math import sin,cos,tau,pi
import numpy as np
import cv2 as cv
import Telemetry as tty
from Telemetry import text,line,ring,arc,plot,point,step,dim,polar,cross,focus
from PIL import ImageFont,ImageDraw,Image

W,H=2400,960
WHITE=(230,242,242); PALE=(143,187,197); ICE=(134,232,239)
MINT=(123,246,199); BLUE=(49,149,187); SKY=(63,198,249)
GOLD=(255,184,85); SOFT=(113,152,167); DEEP=(17,52,67)
GRID=(12,38,51);BLACK=(3,10,16); VIOLET=(171,154,251)
FACES=(ICE,GOLD,SKY,MINT,VIOLET,(255,210,122))
MONO=os.getenv('PP_PANEL_MONO','C:/Windows/Fonts/consola.ttf')
if not Path(MONO).is_file():MONO='DejaVuSansMono.ttf'

@lru_cache(20)
def cellfont(sz):
    return ImageFont.truetype(MONO,sz)

@lru_cache(320)
def stencil(sz,c):
    glyph=Image.new('L',(math.ceil(sz*.72),math.ceil(sz*1.42)))
    ImageDraw.Draw(glyph).text((0,0),c,font=cellfont(sz),fill=255)
    return np.asarray(glyph,dtype=np.float32)[:,:,None]/255

@lru_cache(480)
def run8(sz,value):
    step8=round(cellfont(sz).getlength('0'))
    row=np.zeros((math.ceil(sz*1.42),len(value)*step8+math.ceil(.26*sz),1),np.float32)
    for j,c in enumerate(value):
        if c==' ':continue
        tile=stencil(sz,c)
        area=row[:,step8*j:step8*j+tile.shape[1]]
        np.maximum(area,tile,out=area)
    return row

def mono(x,y,content,sz=21,c=PALE,align=0.):
    value=str(content)
    if not value:return
    mask=run8(sz,value)
    h,w=mask.shape[:2]
    x=round(x-align*w);y=int(y)
    assert x>=0 and y>=0 and x+w<=W and y+h<=H,(x,y,value,w)
    data=tty.frame[y:y+h,x:x+w]
    data[:]=data*(1.-mask)+mask*np.asarray(c,dtype='f')

def block(x,y,w,h,c):
    x=int(x);y=int(y);w=int(w);h=int(h)
    if w>0 and h>0:tty.frame[y:y+h,x:x+w]=c

def chamfer8(x,y,w,h,d,fill,edge):
    pts=[(x,y),(x+w-d,y),(x+w,y+d),(x+w,y+h),(x+d,y+h),(x,y+h-d)]
    plot(pts,fill,1,True);plot(pts+pts[:1],edge,2)

def section(x,y,letter,title,extra,right):
    block(x,y+2,41,32,ICE)
    mono(x+9,y+3,letter,22,BLACK)
    text(x+55,y-1,title,30,WHITE)
    mono(right,y+4,extra,22,PALE,1)
    line((x,y+48),(right,y+48),BLUE,2)
    block(x,y+47,147,4,ICE)

def rule8(x,y,w,n,active):
    dx=w/n
    for k in range(n):
        block(x+k*dx,y,dx-3,11,ICE if k<active*n else DEEP)
        if k%4==0:line((x+dx*k,y+16),(x+dx*k,y+20),BLUE,1)

# Each record corresponds to a state transition on a bus, not a random
# sequence of flashing hexadecimal digits. Entries stop scrolling after POST.
STAGES=(
 (.12,'00','ROM       COLD START'),(.28,'01','DC / CONTACT CLOSED'),(.42,'02','RAMP      48 VDC'),
 (.63,'03','RAIL A    NOMINAL'),(.81,'04','RAIL B    NOMINAL'),(1.04,'05','CLOCK     ACQUIRE'),
 (1.23,'06','TIMEBASE  HOLD'),(1.37,'07','XBAR      LOOPBACK'),(1.54,'08','CTRL 00   ONLINE'),
 (1.73,'09','BANK 0    SCRUB'),(1.87,'10','BANK 1    SCRUB'),(1.99,'11','BANK 2    SCRUB'),
 (2.18,'12','BANK 3    SCRUB'),(2.31,'13','ECC       CLEAN'),(2.49,'14','I/O       DISCOVER'),
 (2.65,'15','NAV       DATUM SET'),(2.81,'16','PWR       ISOLATED'),(2.97,'17','FIELD     IDLE'),
 (3.13,'18','RESERVE   ARMED'),(3.29,'19','LIFE      STABLE'),(3.47,'20','ECHO      RETURN'),
 (3.61,'21','PTP       SYNC'),(3.82,'22','FABRIC    6 LANES'),(4.01,'23','ROUTES    MAPPED'),
 (4.16,'24','PHOTON    ALIGN'),(4.33,'25','VECTOR    VALID'),(4.55,'26','IMAGE     VERIFIED'),
 (4.76,'27','WATCH     ARMED'),(4.95,'28','LOADER    TRANSFER'),(5.17,'29','COMMIT    CORE 01'),
 (5.43,'30','POWER ON  TEST OK'),(5.66,'31','HANDOFF   PRISM'),
 (7.05,'32','POWER     LINK'),(7.72,'33','LIFE      LINK'),(8.43,'34','NAV       LINK'),
 (9.18,'35','RESERVE   LINK'),(9.95,'36','ECHO      LINK'),(10.68,'37','SHIELD    LINK'),
 (11.5,'38','CLOCK     LOCKED'),(12.27,'39','CORE 01   RUN'),
 (13.24,'40','LENS      PREHEAT'),(13.77,'41','FRAME     QUEUED'),(14.42,'42','PILOT     HANDOFF'),
 (15.14,'43','EYES      ALIGNED'),(15.84,'44','DECK CAM  ONLINE'),(16.47,'45','VISUAL    EARTH'),
 (17.11,'46','NAV       READY'))
NAMES=('NAVIGATION','POWER','DEFLECTOR','RESERVE','LIFE SUPPORT','ECHO')
ARRIVE=(8.43,7.05,10.68,9.18,7.72,9.95)

def progress(t):
    return (.13*step(t,.19,.74)+.19*step(t,.74,1.64)+.22*step(t,1.64,2.41)
            +.17*step(t,2.41,3.61)+.13*step(t,3.61,4.29)+.16*step(t,4.29,5.43))

def ledger(t,online):
    notes=[q for q in STAGES if q[0]<=t]
    section(48,146,'01','EVENT TRACE','SYS / %03d'%len(notes),704)
    mono(57,218,'T+ SEC   PORT   SUBSYSTEM / RESPONSE',21,SOFT)
    for j in range(12):
        y=265+33*j
        if j%2==0:block(49,y-1,652,31,(7,24,31))
        if j>=len(notes):
            mono(59,y,'--.---   ..     ',22,DEEP)
            continue
        stamp,port,word=notes[-12:][j]
        latest=j==min(11,len(notes)-1)
        # Memory writes light before the terminal acknowledges the operation.
        if latest:
            block(49,y-1,652,31,(13,45,51));block(49,y-1,5,31,MINT)
        mono(62,y,'%06.3f'%stamp,23,GOLD if latest else SOFT)
        mono(201,y,'P'+port,23,ICE)
        mono(292,y,word,23,WHITE if latest else PALE)
        mono(697,y,'>>' if latest else 'OK',22,GOLD if latest else MINT,1)
    x=54
    mono(x,697,'ECC     /    MEMORY MAP',21,WHITE)
    p=step(t,1.42,2.42)
    mono(703,697,'%.1f / 64.0 TiB'%(64*p),22,MINT,1)
    for r in range(5):
        for c in range(47):
            pos=(r*47+c)/235.
            filled=p>pos
            duty=1 if (r*19+c*37)%17 in (3,7) else .67
            intensity=.75+.25*cos(17*pos-4*t)
            color=dim(ICE,duty*intensity) if filled else DEEP
            if filled and p<.999 and p-pos<.037:color=WHITE
            block(x+c*13.87,742+17*r,10,12,color)
    mono(x,835,'CORRECTED   00    /    UNC.   00',20,SOFT)
    mono(703,835,'64 BANKS',20,ICE,1)

def timing(t):
    # The measured phase error closes as the master clock synchronises.
    return .012+.927*(1-step(t,1.01,3.6))+.009*(1.+sin(2.1*t))
def clocks(t,online):
    section(1692,146,'03','BUS ARBITER','LINKS  %d/6'%sum(t>=x for x in ARRIVE),2350)
    for i,name in enumerate(NAMES):
        a=2.48+.164*i;value=step(t,a,a+.627)
        y=220+57*i
        tone=FACES[i]
        block(1695,y+4,7,33,tone if t>=a else DEEP)
        mono(1713,y+5,'%02d'%(i+1),24,tone)
        text(1770,y+2,name,27,WHITE if value else SOFT)
        for j in range(12):
            v=.34+.55*(.5+.5*sin(j*.83+3.1*t+i))
            h=7+int(27*v)
            block(2013+j*13,y+37-h,9,h,tone if value*12>j else DEEP)
        mono(2349,y,'LINKED' if online else 'READY' if value==1 else 'PROBE' if value else 'WAIT',25,
             MINT if value==1 else GOLD if value else SOFT,1)
        line((1695,y+48),(2352,y+48),GRID,1)
    mono(1692,589,'CLOCK   /   A : B',22,WHITE)
    mono(2352,589,'+%06.3f ms'%timing(t),22,ICE,1)
    for i in range(18):
        x=1696+38*i
        line((x,642),(x,770),DEEP if not i%4 else GRID,1)
    for i in range(5):line((1696,642+i*32),(2351,642+i*32),DEEP if i==2 else GRID,1)
    for j in range(2):
        q=np.linspace(0,1,450)
        phase=2*pi*(2.7*q-1.07*t)
        times=np.maximum(.01,t-(1.-q)*.735)
        error=np.array([timing(x) for x in times])
        amp=48*step(t,.58+.25*j,1.27+.2*j)
        waves=706.-amp*np.sin(phase+2.5*j*error)+2.*np.cos(phase*5)-2.18*j
        plot(np.stack([1696+654*q,waves],1),GOLD if not j else ICE,3)
    line((1696,791),(2350,791),BLUE,2)
    mono(1693,810,'PTP   /   EXTERNAL',23,PALE)
    mono(2348,806,'SYNC' if t>=3.6 else 'TRACKING' if t>=1.01 else 'WAIT',30,MINT if t>=3.6 else GOLD,1)
    rule8(1695,861,655,48,step(t,1.01,3.6))

@lru_cache(1)
def backdrop():
    yy,xx=np.mgrid[:H,:W]
    glow=np.exp(-((xx-1200.)/558.)**2-((yy-450.)/561.)**2)
    img=np.array([3.,10.,16.])+glow[:,:,None]*np.asarray([2.,10.,14.])
    return img.astype('uint8')

def heading(t,online):
    block(45,45,12,49,MINT)
    for j in range(4):
        x=74+j*21
        plot([(x,92),(x+16,46),(x+30,46),(x+14,92)],ICE if j%3 else SKY,1,True)
    text(193,38,'ASTERIA',51,WHITE)
    mono(426,53,'07',34,BLUE)
    line((501,39),(501,104),DEEP,3)
    mono(541,32,'KEPLER    /    GEO',23,PALE)
    mono(541,74,'DISTRIBUTION   48 V',21,ICE)
    text(1195,33,'PRIMARY   /   RUN' if online else 'PRIMARY   /   COLD START',44,WHITE,.5)
    mono(1195,88,'FC 01     ·     FLIGHT COMPUTER',18,BLUE,.5)
    mono(1702,34,'BUS A',21,PALE)
    text(1700,63,'%05.2f V'%(48*step(t,.192,.659)),35,MINT)
    mono(1904,34,'XBAR',21,PALE)
    text(1905,63,'%05.1f GB/s'%(step(t,1.35,3.4)*(92.+6*sin(t*3.12))),33,ICE)
    mono(2354,34,'YARD   T+',21,PALE,1)
    mono(2354,61,'%06.3f'%t,36,WHITE,1)
    line((43,120),(2358,120),BLUE,2)
    for x in (737,1656):
        line((x,148),(x,872),DEEP,2)
        for y in (148,405,845):block(x-1,y,4,27,SOFT)
    for i in range(81):
        x=47+28.86*i
        block(x,897,1,10 if i%5 else 17,SOFT)
    p=progress(t)
    line((49,896),(2352,896),DEEP,3)
    line((49,896),(49+2304*p,896),ICE,3)
    block(43+2303*p,889,9,14,WHITE)
    mono(48,916,'BUS / A    07.01    CORE / 01',20,ICE)
    mono(1194,916,'STATUS   /   '+('LOCAL AUTHORITY' if online else 'IMAGE VERIFIED' if t>4.55 else 'INTERLOCKED'),21,MINT if online else PALE,.5)
    mono(2355,916,'00 FAULTS     '+('ACTIVE' if t>=1.1 else 'STANDBY'),20,SOFT,1)

def globe(t,online):
    o=(1195,492);r=260
    mono(776,150,'02    /    PROCESS FABRIC',23,WHITE)
    mono(1614,147,'ACTIVE' if online else 'P O S T',25,ICE if online else GOLD,1)
    for y in (199,779):line((776,y),(1614,y),DEEP,1)
    for i in range(13):
        a=i*63+819
        for y in range(239,773,64):cross((a,y),2,DEEP,1)
    p=progress(t)
    # A real projected point grid. Depth, local clock and the address being
    # populated drive brightness independently. No unrelated random digits.
    for i in range(6):
        start=60*i-88
        arc(o,r+23,start,start+56,dim(FACES[i],.92 if p*6>i else .18),5)
        arc(o,r+28,start,start+13,dim(FACES[i],.68 if p*6>i else .23),1)
        for k in range(11):
            a=start+k*5.
            line(polar(o,r+8,a),polar(o,r+(19 if k==0 else 13),a),BLUE if i<p*6 else DEEP,2)
    rotation=t*.538
    axial=.56+.255*cos(.762*t)
    n=56
    radius=213*(.131+.869*step(t,.25,2.4))
    def position(a,b,s=1):
        x=s*radius*cos(a)*cos(b);v=s*radius*sin(a)*cos(b);z=radius*sin(b)
        return (1195+x,492+v*sin(axial)-z*cos(axial)),v*cos(axial)+z*sin(axial)
    for j in range(15):
        b=(j-7)*.191
        pts=[position(.0+tau*i/50.,b)[0] for i in range(51)]
        plot(pts,(23,74,94) if p*15>=j else DEEP,2 if j==7 else 1)
    for j in range(12):
        a=j*pi/6+rotation
        plot([position(a,k*.0435)[0] for k in range(-36,37)],(18,62,78),1)
    for j in range(15):
        if j>15*p:break
        b=(j-7)*.191
        for i in range(n):
            a=tau*(i+.21*(j%2))/n+rotation
            pt,z=position(a,b)
            active=((j*31+i*7)/701.-t*.317)%1.
            paint=GOLD if active<.034 else ICE if z>0 else BLUE
            c0=dim(paint,(1.09 if j+1>15*p else .83) if z>=0 else .516)
            cv.circle(tty.frame,point(pt),3 if active<.043 else 2,c0,-1,cv.LINE_AA)
            if active<.083 and i%2==1:
                line(pt,position(a+.173,b+.152)[0],paint,2)
    for j in range(3):
        a=-.26+j*1.04
        pts=[]
        for q in np.linspace(-.3,5.43,82):
            x=254*cos(q);y=68*sin(q)
            pts.append((1195+cos(a)*x-sin(a)*y,492+sin(a)*x+cos(a)*y))
        plot(pts,dim(FACES[j],.51),1)
        cross(pts[int(14*t+j*20)%len(pts)],7,FACES[j],2)
    chamfer8(1055,431,280,127,17,(4,20,29),BLUE)
    text(1186,426,'%03d'%round(p*100),99,WHITE,.5)
    text(1308,467,'%',36,ICE,.5)
    mono(1195,531,'BOOT IMAGE' if not online else 'LIVE',17,ICE,.5)
    for k in (-1,1):
        x=792 if k<0 else 1593
        for j in range(34):
            w=26 if j%5==0 else 13
            y=288+j*12
            line((x,y),(x-w*k,y),BLUE if p*34>j else DEEP,2)
        y=684-396*p
        plot([(x+w*k,y),(x+34*k,y-8),(x+34*k,y+8)],ICE,1,True)
    tag=('SENSOR REFERENCE' if online else 'LOAD ROM' if t<.63 else 'RAIL MEASUREMENT' if t<1.4 else
         'MEMORY SCRUB' if t<2.41 else 'ENUMERATING BUSES' if t<3.61 else 'CLOCK SYNCHRONIZED' if t<4.21 else
         'LOADING PRIMARY' if t<5.43 else 'ENTER PRISM')
    text(1195,803,tag,41,MINT if online or p==1 else WHITE,.5)
    mono(1195,857,'PAGES   %05d  /  16384'%round(16384*p),19,PALE,.5)

def board(elapsed,online=False):
    t=elapsed+13. if online else elapsed
    tty.frame=backdrop().copy()
    heading(t,online)
    ledger(t,online)
    clocks(t,online)
    globe(t,online)
    if not online and t<.594:
        raster=step(t,.072,.566)
        tty.frame[round(H*raster):]=0
        if .03<raster<.995:
            line((42,H*raster-1),(2358,H*raster-1),SKY,4)
    return tty.frame
