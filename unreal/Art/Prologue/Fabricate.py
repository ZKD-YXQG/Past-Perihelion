"""Generate a packed seam/roughness/relief atlas for fabricated parts. No input images."""
import numpy as np,cv2,random
from pathlib import Path
out=Path(__file__).resolve().parents[2]/'Saved/Reel'
out.mkdir(exist_ok=True,parents=True)
np_rng=np.random.default_rng(514);r=random.Random(991)
w=4096
atlas=np.zeros((w,w,3),np.uint8)
atlas[:]=(49,84,34)
def line(p,q,c,n=1):cv2.line(atlas,p,q,c,n)
def box(a,b,x,y,c):cv2.rectangle(atlas,(a,b),(x,y),c,-1)
def stud(x,y,rad=5):
    cv2.circle(atlas,(x,y),rad,(84,118,86),-1)
    cv2.circle(atlas,(x,y),rad-2,(184,121,203),-1)
    line((x-1,y),(x+1,y),(64,99,117))
def panel(a,b,x,y,depth=0):
    d=x-a;h=y-b
    if depth<3 and (d>440 or h>550 or (max(d,h)>211 and r.random()<.35)):
        if d>h:
            q=a+r.randint(int(.25*d),int(.75*d));panel(a,b,q-1,y,depth+1);panel(q+2,b,x,y,depth+1)
        else:
            q=b+r.randint(int(.25*h),int(.75*h));panel(a,b,x,q-1,depth+1);panel(a,q+2,x,y,depth+1)
        return
    a+=1;b+=1;x-=1;y-=1
    v=r.choices([r.randint(169,222),r.randint(82,144)],[9,1])[0]
    height=r.randint(137,188)
    rough=r.randint(82,180)
    p=r.randint(1,9)
    corners=np.array([(a+p,b),(x,b),(x,y-p),(x-p,y),(a,y),(a,b+p)],np.int32)
    cv2.fillConvexPoly(atlas,corners,(v,rough,height))
    cv2.polylines(atlas,[corners],True,(132,128,107),2)
    if min(d,h)<62:return
    if r.random()<.78:
        for u in [a+11,x-11]:
            for k in np.linspace(b+11,y-11,2+h//106):
                stud(u,int(k),r.choice((4,4,4,5)))
    if r.random()<.48:
        q=r.randint(25,39)
        dx=r.randint(12,max(d//2,18))
        box(a+dx,b+12,a+dx+q,b+27,(81,130,83))
        box(a+dx+3,b+17,a+dx+q-3,b+24,(191,99,148))
    if min(d,h)>142:
        if r.random()<.34:
            u=r.randint(a+19,x-99);k=r.randint(b+27,y-82)
            box(u-3,k-4,u+76,k+56,(58,111,74))
            for t in range(0,55,6):box(u,k+t,u+73,k+t+3,(151,82,149))
        elif r.random()<.35:
            u=x-114;k=y-87
            box(u,k,u+89,k+63,(56,116,71))
            box(u+3,k+3,u+86,k+60,(142,119,151))
            for dx in (8,81):
                for dy in (10,53):stud(u+dx,k+dy,4)
        else:
            u=x-65;k=y-32
            for t in range(11):
                box(u+t*4,k,u+t*4+1,k+r.randint(4,13),(72,92,height))
            for t in (0,3,6):
                line((u,k-4-t),(u+r.randint(6,40),k-4-t),(91,77,height))
    if r.random()<.25:
        line((a+15,b+4),(x-3,b+4),(207,78,height),2)
for i in range(8):
    for j in range(8):panel(i*512+2,j*512+2,(i+1)*512-3,(j+1)*512-3)
for i in range(6300):
    x=r.randrange(w);y=r.randrange(w)
    line((x,y),(x+r.randrange(-14,16),y+r.randrange(-120,36)),(r.randint(117,191),r.randint(51,179),r.randint(117,165)))
for channel in [0,1,2]:
    v=atlas[:,:,channel].astype('f')
    for size,amp in [(64,6),(129,6),(890,3),(4096,7)]:
        v+=cv2.resize(np_rng.standard_normal((size,size),dtype='f'),(w,w),interpolation=cv2.INTER_CUBIC)*amp*(1.5 if channel==1 else .57 if channel==2 else 1.)
    if channel==2:v=cv2.GaussianBlur(v,(3,3),.71)
    atlas[:,:,channel]=np.clip(v,0,255)
cv2.imwrite(str(out/'Seam.png'),atlas[:,:,::-1])
print('Wrote Seam.png')
