"""The sealed side of deck 07 after the impact. All measurements in cm.
The three surviving bays repeat the same 264.2 cm station. The camera
is a local optical feed. The isolation bulkheads stay down during triage.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
exec(compile(Path(__file__).with_name('Workshop.py').read_bytes(),'Workshop.py','exec'))
kit=(root/'Art/Prologue/CabinKit.py').read_text('utf-8-sig')
exec(compile(kit[kit.index('def pill8'):kit.index('def loops8')],'CabinKit.py','exec'))
def label8(g,p,dim,r,m,axis=0,k=5):
    pill8(g,p,dim,r,m,axis,k)

def sleeve8(g,y,z,sign):
    # Twin dry breaks in the utility chase, insulated jumper and strain relief.
    g.rod((88,y,z),(49,y,z),5.64,black,18)
    for n,r in enumerate((6.9,6.4,7.11,5.6,5.4)):
        g.ring((72-n*4,y,z),X,r,1.46,3.,amber if n==2 else inox if n<4 else fe,18)
    pts=[]
    for j in range(11):
        phi=1.57*j/10
        pts.append((49-14*sin(phi),y-sign*14*(1-cos(phi)),z))
    pts.append((35,y-sign*28,z))
    g.cable(pts,4.05,fe,12)

def oxygen(g,y,z):
    # Two independent bottles behind an open cage with retaining bands.
    for j in (-1,1):
        x=54
        u=y+12*j
        g.lathe((x,u,z),Z,[(-38,5.1),(-36,8.2),(-32,9.4),(25,9.4),(30,8.17),
                (33,6.74),(35,4.32),(39,3.8)],iv,24)
        for t in (-25,-23,16,18):
            g.ring((x,u,z+t),Z,10.,1.41,1.46,blue if t<0 else ox,18)
        g.rod((x,u,z+36),(x,u,z+45),3.46,inox,14)
        g.ring((x,u,z+41),Z,4.61,1.89,1.7,amber,12)
        g.cable([(x,u,z+44),(x,u,z+51),(65,u,z+57),(79,u,z+58)],1.76,black,9)
    for t in (-23.4,17.1):
        label8(g,(43,y,z+t),(6.,55.,7.75),3.,fe)
        for j in (-1,1):
            g.rod((40,y+23*j,z+t),(37,y+23*j,z+t),1.66,inox,6)

def wall(g):
    g.box((126,0,164),(37,1390,624),black)
    g.box((-239,0,-15.3),(845,1340,29.),black)
    g.box((-239,0,371),(845,1340,23.),black)
    for bay in range(-2,3):
        u=bay*264.2
        label8(g,(99,u,170),(22,262.8,344),26,blue)
        label8(g,(90,u,161),(11,228,312),39,iv)
        label8(g,(84,u,153),(16,221,282),36,fe)
        label8(g,(79,u,146),(19,209,248),34,black)
        for side in (-1,1):
            y=u+side*122.
            label8(g,(71,y,165),(42,18,339),7,iv)
            for z in (38,147,295):
                label8(g,(48,y,z),(5,17,37),4.2,blue)
                for loc in (-12,12):
                    g.rod((48,y,z+loc),(43.7,y,z+loc),1.825,inox,8)
            for j in range(11):
                label8(g,(47,y,211+4.46*j),(8,11,2.21),1.,fe)
        label8(g,(65,u,328),(51,222,26),12,iv)
        label8(g,(38,u,328),(9,168,11),5,fe)
        for j in range(-3,4):
            label8(g,(32,u+22.8*j,328),(4,22.31,4.2),2,lit if bay==0 else inox)
        for pitch in range(3):
            x=-54.-113.*pitch
            label8(g,(x,u,350),(110,262,22),25,iv,2)
            label8(g,(x,u,335),(39,219,11),13,blue,2)
            label8(g,(x,u,328),(11,191,5),3,warm if pitch==1 else inox,2)
        for lane in range(5):
            label8(g,(7.-127.*lane,u,-2.75),(126,263,5.6),7,fe,2)
            for side in (-1,1):
                g.box((7.-127.*lane,u+side*118,.379),(123,3.1,.6),inox)
        # Slip strips turn towards the dry-side service aisle.
        for x in (-105.,-236.):
            for t in range(7):
                label8(g,(x+t*5.,u,.449),(2.4,184,.75),1.,black,2)
        for k in (-1,1):
            label8(g,(-102.,u+100*k,.517),(67,8,.83),3,amber,2)
            for j in range(5):
                g.box((-128+12*j,u+100*k,1.02),(4.,7.,.43),fe,(0.,0.,-.44))
    # Evidence of the landing. A crushed hatch on the left, thermal blanket
    # bulging behind a bent restraint, and one disconnected branch line.
    g.box((18.,-231.,150),(51.,182.,308.),black,(.037,-.043,.0))
    for i in range(6):
        x=8+2*sin(i*.541)
        z=17.+52*i
        g.box((x,-231,z),(33,163,47),fe,(.011*i-.041,-.099+i*.034,.028))
        g.box((x-17,-231,z+14),(4,158,3),inox,(.011*i-.041,0,.028))
    for k in (-1,1):
        for z in (43,65,264,286):sleeve8(g,102*k,z,k)
        label8(g,(62,96*k,151),(17,29,136),13,iv)
        label8(g,(53,96*k,151),(8,22,123),11,blue)
        for n in range(12):
            label8(g,(47.,96*k,102+n*4.5),(8.,14.,2.42),1.,lit if n==8 else inox)
        for z in (172,199):
            g.rod((52,96*k,z),(44,96*k,z),9.4,fe,24)
            g.ring((43,96*k,z),X,8.21,1.41,1.81,inox,24)
            g.rod((46,96*k,z),(42,96*k,z),6.9,pv,24)
            g.rod((42,96*k,z),(40,96*k,z),3.1,lit if z==172 else amber,14)
    label8(g,(64,199,60),(82,127,115),22,iv)
    label8(g,(21,199,60),(8,115,104),20,blue)
    for i in range(13):
        label8(g,(17,199,21+6.*i),(8,94,2.42),1.14,black)
    for k in (-1,1):
        label8(g,(-41,176+58*k,6.),(119,11,12),4.,inox,2)
        label8(g,(-41,176+58*k,12.2),(64,3,1.),1.,lit,2)
    for k in (-1,1):
        g.rod((26,223+k*29,118),(26,223+k*29,263),5.3,black,18)
        for z in (129,155,238,248):
            g.ring((26,223+k*29,z),Z,6.24,2.3,4.46,amber if z==129 else inox,14)
    # Seat an impact beam in both trusses above the dropped fire curtain.
    for side in (-1,1):
        g.rod((23,side*264,312),(-295,side*264,312),8.,fe,14)
        g.rod((-151,side*264,-1),(-151,side*264,314),12.,blue,14)
        for z in (18,81,250,301):g.ring((-151,side*264,z),Z,13.1,3.9,8,iv,14)
        g.box((-132,side*279,172),(530,24,350),fe)
        for j in range(19):
            g.box((-142,side*264,10.+17.6*j),(516,9,14.5),black if j%6<2 else blue)
        for j in range(3):
            g.rod((61,side*246,156+j*22),(-154,side*246,156+j*22),2.1,amber if j==2 else fe,9)
    return g

def locker(g,station):
    # One repeated medical bay and three individual equipment lockers. Mounts
    # feed into the same rails, so a cut between sensors keeps scale intact.
    if station==65:
        oxygen(g,174,199)
        for i in range(3):
            g.cable([(70,-165+i*9,339),(14,-161+i*9,298),(-21,-150+i*6,221+i*24),
                     (-28,-145-i*3,133+i*27),(-32,-157+6*i,93+i*21)],2.21,[blue,black,ox][i],9)
            g.rod((-32,-157+6*i,93+i*21),(-32,-157+6*i,86+i*21),3.45,amber,8)
        for i in (-1,1):
            y=164.+i*24.
            g.cable([(44,y,272),(21,y,278),(2,y,288),(-20,y,319)],2.4,ox,8)
        return
    label8(g,(73,170,196),(59,90,147),11,iv)
    label8(g,(38,170,196),(21,79,137),8,blue)
    label8(g,(26,170,196),(12,70,129),7,black)
    for h in (141.,246.):
        for side in (-1,1):
            g.rod((36,170+side*39,h),(21,170+side*39,h),2.1,inox,8)
    if station==69:
        # Ye's secured sample rack: sealed ice bores over seed ampoules.
        for i in range(4):
            y=145.1+16.34*i
            g.lathe((14,y,219),Z,[(-24,5.6),(-22.5,6.6),(21,6.6),(24.4,5.)],pv,16)
            for sign in [-1,1]:
                z=219+22*sign
                g.ring((14,y,z),Z,7.1,2.1,4.41,frost,16)
                g.rod((14,y,z),(14,y,z+sign*6),4.8,blue,12)
                g.ring((14,y,z+sign*5.2),Z,5.7,2.1,1.7,inox,16)
            for j in range(6):
                g.ring((14,y,203+j*5.86),Z,6.84,.85,4.,(fe,iv,blue,ox)[(i+i*j+j)%4],16)
            g.box((6,y,233),(1.6,3.1,11),amber if i==1 else iv)
            for j in range(2):
                q=y+7.24*j-3.71
                g.lathe((13,q,164),Z,[(-15.,3.),(-4,3.),(.18,3.66),(14.7,3.66)],iv,14)
                g.ring((13,q,179),Z,4.13,1.61,5.,amber if i%2 else blue,14)
                g.ring((13,q,151),Z,3.7,1.,2.,lit if i==3 else inox,14)
        for z in [151,177,203,233]:
            label8(g,(4,170,z),(5,72,4),1.97,inox)
        for j in range(8):
            g.box((17,-151.,49+j*30),(21,103.,23),fe if j%2 else blue,(.07,.12,.17))
            g.box((4,-151.,45+j*30),(6.1,64.,1.81),amber if j==3 else black,(.07,.12,.17))
    else:
        # He keeps the sling drone's portable trim console here. Twin axes,
        # a recessed blank screen and an unpowered two-pole data lead.
        for x,y,z,v,w,h,r,mat in [(14,170,203,20,71,84,9,iv),(3,170,203,13,64,76,7,fe),
                                  (-4,170,213,4,52,32,5,black),(-6,170,213,3,48,28,4,pv)]:
            label8(g,(x,y,z),(v,w,h),r,mat)
        for i in (-1,1):
            y=170+i*16
            g.rod((1,y,181),(-6,y,181),10.3,black,28)
            g.ring((-7,y,181),X,9.6,1.7,2.,inox,24)
            g.lathe((-7,y,181),(-1,0,0),[(0,7.),(4.,3.),(12,2.),(13,4.),(16,4.)],fe,16)
            g.ring((-23,y,181),X,4.4,1.8,1.7,amber,16)
            label8(g,(-1,170+34*i,204),(14,7.3,61),3.5,blue)
            for j in range(6):
                label8(g,(-9.,170+33*i,177+9*j),(2,4,4),1.45,iv if j%2 else black,k=3)
        for j in range(5):
            label8(g,(-4.,150+j*10.,234),(4.,6.4,3.7),1.8,amber if j in (1,3) else iv)
        g.cable([(8,166,164),(-1,159,147),(-11,151,136),(-26,168,123),(-21,193,115),
                 (-8,211,96),(5,214,74)],2.36,black,10)
        for i in (-1,1):
            g.rod((17,-179+24*i,47),(-9,-196+24*i,287),4.12,inox,14)
            label8(g,(-12,-193+24*i,196),(7,17,81),6,iv)
            label8(g,(-16,-193+24*i,196),(4,11,68),5,blue)
            for j in range(9):
                label8(g,(-19,-193+24*i,174+j*5),(3,9,2),.94,black)
def number(g,station):
    locker(g,station)
    # UE's +Y is the operator's right. Positive bar thickness avoids flicker.
    glyphs=('abcdef','bc','abdeg','abcdg','bcfg','acdfg','acdefg','abc','abcdefg','abcdfg')
    for pos,char in enumerate(str(station).zfill(3)):
        for seg,y,z in (('a',0,5.9),('b',3.,3.),('c',3.,-3.),('d',0,-5.9),
                        ('e',-3.,-3.),('f',-3.,3.),('g',0,0)):
            horizontal=seg in 'adg'
            label8(g,(5.32,-12.+10.*(pos-1)+y,288.+z),(.54,5.53 if horizontal else .97,.97 if horizontal else 5.46),
                   .356,lit if seg in glyphs[int(char)] else fe,k=3)
    return g

write(wall(Parts()),'Cabin',0,at=(0,0,0))
for i,number8 in enumerate((65,69,73)):
    ob8=write(number(Parts(),number8),'Bay%03d'%number8,i+1,at=(0,0,0))
    ob8.hide_render=i!=0
    ob8.hide_set(i!=0)
scene.name='07   /   Isolation'
scene.frame_set(1)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Prism/Aftercare.blend'),compress=True)
