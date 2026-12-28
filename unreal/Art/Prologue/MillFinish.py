"""Service sheet for the ship only. R reflectance, G gloss loss, B relief.
One 24 m throw. All dimensions below are lithography-grid coordinates.
This pass draws the registered plate masks, without external image inputs.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import cv2
import random
import numpy as np

def make(destination):
    destination.parent.mkdir(parents=True, exist_ok=True)
    w=4096
    tile=np.full((w,w,3),(186,122,154),dtype=np.uint8)
    rr=random.Random(854532)
    graphite=(33,170,66)
    seal=(61,166,108)
    paint=(239,66,172)
    metal=(141,83,186)
    def trace(x,y,X,Y,col,r=2):
        cv2.line(tile,(x,y),(X,Y),col,r,cv2.LINE_AA)
    def box(x,y,X,Y,col):
        cv2.rectangle(tile,(x,y),(X,Y),col,-1)
    def peg(x,y,d=6):
        for r,c in ((d+2,seal),(d,metal),(d//2,graphite)):
            cv2.circle(tile,(x,y),r,c,-1,cv2.LINE_AA)
        trace(x-d+2,y-3,x+d-2,y-3,paint,1)
    def polygon(x,y,X,Y,c1,c2,col):
        c1=min(c1,(X-x)//2,(Y-y)//2)
        c2=min(c2,(X-x)//2,(Y-y)//2)
        pts=((x+c1,y),(X-c2,y),(X,y+c2),(X,Y-c1),(X-c1,Y),(x+c2,Y),(x,Y-c2),(x,y+c1))
        cv2.fillConvexPoly(tile,np.array(pts,'int32'),col,lineType=cv2.LINE_AA)
    def warning(x,y,index):
        box(x,y,x+136,y+45,seal)
        box(x+1,y+1,x+42,y+44,paint)
        cv2.putText(tile,'%02d'%index,(x+4,y+31),cv2.FONT_HERSHEY_SIMPLEX,.82,graphite,2,cv2.LINE_AA)
        for i in range(3):
            trace(x+53,y+11+i*9,x+rr.randint(78,126),y+11+i*9,paint,2)
        for j in range(13):
            q=x+52+j*6
            trace(q,y+37,q,y+rr.randint(37,42),metal,2)
    def panel(x,y,X,Y,ix,iy):
        box(x,y,X,Y,graphite)
        polygon(x+2,y+2,X-2,Y-2,3,3,metal)
        k=rr.randint(177,196)
        surface=(k,rr.randint(101,152),rr.randint(151,161))
        polygon(x+4,y+4,X-4,Y-4,8,4,surface)
        m=(ix+3*iy)%7
        # Sparse asymmetric service groupings leave large quiet areas intact.
        for p,q in ((x+21,y+21),(X-21,Y-21),(X-21,y+21),(x+21,Y-21)):peg(p,q)
        if m in (1,2,4,6):
            for p in range(x+68,X-48,86):
                peg(p,y+18,4)
        if m in (0,3,5):
            trace(x+47,Y-21,x+178,Y-21,(174,64,144),3)
            for p in range(9):trace(x+63+p*9,Y-28,x+63+p*9,Y-24,seal,1)
        if X-x>455 and Y-y>345:
            a=x+rr.randint(67,126);b=y+rr.randint(51,123)
            u=min(X-41,a+rr.randint(211,342));v=min(Y-47,b+rr.randint(174,252))
            polygon(a,b,u,v,22,38,graphite)
            polygon(a+5,b+5,u-5,v-5,20,36,paint)
            polygon(a+10,b+10,u-10,v-10,18,32,(k-12,112,142))
            for p,q in ((a+26,b+27),(u-33,v-27),(u-35,b+31),(a+32,v-33)):peg(p,q,8)
            if m in (1,5):
                for p in range(b+49,v-31,21):
                    polygon(a+52,p,u-51,p+12,3,4,seal)
                    trace(a+57,p+3,u-57,p+3,paint,3)
            else:
                offset=(a+u)//2
                box(offset-32,b+19,offset+31,b+36,graphite)
                box(offset-23,b+22,offset+23,b+34,metal)
                if m in (2,6):warning(a+37,v-82,(ix*3+iy*7)%100)
        if Y-y>418 and X-x>481 and m in (0,4):
            warning(X-203,Y-95,ix+iy)
            for j in range(8):
                q=X-153+11*j
                trace(q,Y-104,q+6,Y-113,seal,3)
        if m in (0,1,3,4):
            for p,q in [(x+37,y+37),(X-138,Y-41)]:
                for d in (0,11,22):
                    trace(p+d,q,p+d+7,q-11,metal,3)
        if Y-y>317 and m in (2,3,6):
            for p in range(y+61,min(y+367,Y-49),67):
                box(X-39,p,X-15,p+28,seal)
                box(X-36,p+5,X-18,p+25,metal)
                trace(X-32,p+12,X-22,p+12,graphite,2)

    levels=[0,514,832,1598,2174,2952,3303,3754,4096]
    for i,(y,Y) in enumerate(zip(levels,levels[1:])):
        x=0;j=0
        while x<w:
            X=x+rr.choice((392,511,638,914,1216))
            if X>w-376:X=w
            panel(x,y,X-1,Y-1,j,i)
            x=X;j+=1
    for y in (516,2175,3304):
        trace(0,y,w-1,y,graphite,4)
        trace(0,y+4,w-1,y+4,metal,2)
    tile[:,:,2]=cv2.GaussianBlur(tile[:,:,2],(5,5),1.08)
    # PNG RGB packing, read non-colour in Cycles.
    assert cv2.imwrite(str(destination),tile[:,:,::-1])
    print('CERAMIC_SERVICE_ATLAS',destination.name,w,'x',w)

if __name__=='__main__':
    make(Path(__file__).resolve().parents[2]/'Saved/Reel/KeplerMill.png')
