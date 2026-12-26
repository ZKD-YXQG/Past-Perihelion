"""ASTERIA / Watch suit Mk IV. Articulated pressure suit, centimetres, +X forward.
Generate in Blender 5.1. Rigid sealed pieces, separately bevelled and skinned,
with a preview action and a compact joint-space mesh for the UE runtime."""
import bpy,math,struct,random,os,warnings,sys
expedition='--expedition' in sys.argv
from mathutils import Vector as V, Matrix as M, Euler, Quaternion
from math import pi,tau,sin,cos,sqrt,exp,radians as rad
from pathlib import Path
warnings.filterwarnings('ignore',category=DeprecationWarning)
bpy.ops.wm.read_factory_settings(use_empty=True)
root=Path(__file__).resolve().parents[1]
s=bpy.context.scene
s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
def ob(label,data,parent=None):
    o=bpy.data.objects.new(label,data);s.collection.objects.link(o)
    o.parent=parent;return o
exec(compile((root/'Art/Prologue/Machinery.py').read_bytes(),'Machinery','exec'))
tones=[('Bellows',(.029,.036,.045),.21,.57),('Fibre ceramic',(.611,.598,.528),.26,.361),('Harness',(.073,.097,.123),.58,.371),
       ('Branch • amber',(.699,.183,.043),.28,.342),('Alert',(1.,.125,.005),.2,.24),
       ('Inox',(.458,.504,.546),.87,.26),('Gold dielectric',(.027,.043,.052),.88,.098),('Work light',(.472,.841,1.),.1,.126),
       ('Ripstop',(.292,.319,.343),.051,.718),('Polymer',(.014,.016,.021),.16,.69),('Ceramic label',(.763,.834,.842),.18,.239),
       ('Black chrome',(.053,.068,.079),.923,.196),('Marigold',(.752,.398,.048),.47,.371)]
Mats=[]
for i,(name,c,m,r) in enumerate(tones):
    mat=bpy.data.materials.new(name);mat.diffuse_color=(*c,1);mat.use_nodes=True
    p=mat.node_tree.nodes.get('Principled BSDF');p.inputs[0].default_value=(*c,1)
    p.inputs['Metallic'].default_value=m;p.inputs['Roughness'].default_value=r
    if i in (4,7):p.inputs['Emission Color'].default_value=(*c,1);p.inputs['Emission Strength'].default_value=2.77
    if i==6:p.inputs['Coat Weight'].default_value=.93
    mat['slot']=i;Mats.append(mat)
joints=[('Pelvis',(0,0,90),-1),('Spine',(0,0,101),0),('Helmet',(1,0,146),1)]
for j,tag in [(-1,'L'),(1,'R')]:
    k=len(joints);joints.extend([('Thigh.'+tag,(0,j*10.4,90),0),('Calf.'+tag,(1,j*11.5,49),k),('Boot.'+tag,(0,j*11.5,10),k+1)])
for j,tag in [(-1,'L'),(1,'R')]:
    k=len(joints);joints.extend([('Upper.'+tag,(0,j*23.5,135),1),('Lower.'+tag,(1,j*28.5,104),k),('Hand.'+tag,(12,j*28,79),k+1)])
groups=[]
def pick(n):
    global body,hard,bands,num
    body=Parts();hard=Parts();bands=Parts();num=n
def finish():
    for g,typ,w in [(body,'Fabric',0.),(hard,'Housing',.296),(bands,'Seals',.064)]:
        if not g.pts:continue
        o=g.put(joints[num][0]+' / '+typ)
        if w:bevel(o,w,2 if w>.1 else 1)
        else:
            for t in o.data.polygons:t.use_smooth=True
        o['joint']=num;groups.append(o)
def plate(p,d,m,turn=None):hard.box(p,d,Mats[m],turn)
def tab(p,d,m,turn=None):bands.box(p,d,Mats[m],turn)
def pipe(a,b,r,m,n=12):bands.rod(a,b,r,Mats[m],n)
def ring(p,axis,r,w,d,m,n=32):bands.ring(p,axis,r,w,d,Mats[m],n)
def oval(p,d,m,segments=22,loops=12):
    x,y,z=p;a,b,c=d
    pts=[];fs=[]
    for j in range(loops+1):
        v=pi*(j/loops-.5);w=max(.001,cos(v))
        for i in range(segments):
            t=i*tau/segments
            pts.append((x+a*cos(t)*w,y+b*sin(t)*w,z+c*sin(v)))
            if j:
                h=(j-1)*segments+i;k=(j-1)*segments+(i+1)%segments
                fs.append((h,k,k+segments,h+segments))
    body.geo(pts,fs,Mats[m])
def flex(p,q,profile,m,seed,corr=.39,sy=1.,n=24):
    # Stitched pressure folds over an elliptical loft. Seam crests follow the fabric.
    p=V(p);q=V(q);axis=(q-p).normalized()
    u=V((1,0,0));v=axis.cross(u).normalized();u=v.cross(axis)
    pts=[];fs=[]
    for j,(t,r) in enumerate(profile):
        for i in range(n):
            a=tau*i/n
            l=(.48*sin(3*a+seed+7*t)+.32*cos(7*a-4*t)+.56*sin(37*t+1.66*cos(2*a+t*6))+.56*cos(66*t+1.44*sin(3*a)))*corr
            pts.append(p.lerp(q,t)+(r+l)*(cos(a)*u+sin(a)*v*sy)+axis*sin(a*2.+seed+t*3)*corr*.99)
            if j:
                h=(j-1)*n+i;k=(j-1)*n+(i+1)%n;fs.append((h,k,k+n,h+n))
    fs.extend([tuple(reversed(range(n))),tuple(range(len(pts)-n,len(pts)))])
    body.geo(pts,fs,Mats[m])
def seal(p,r,z,m):ring((p[0],p[1],z),Z,r,.81,.53,m)
def socket(x,y,z,r,axis=X):
    p=V((x,y,z));n=V(axis)
    pipe(p,p+n*.72,r,11,24);ring(p+n*.93,n,r*.89,.39,.61,5,24)
    ring(p+n*1.1,n,r*.644,.21,.36,12,20);pipe(p+n,p+n*1.24,r*.36,9,16)
def hose(points,w,m):
    old=V(points[0])
    for j in range(len(points)-1):
        p0,p1,p2,p3=(V(points[max(0,min(len(points)-1,i))]) for i in (j-1,j,j+1,j+2))
        for k in range(1,6):
            t=k*.2
            p=.5*((2*p1)+(-p0+p2)*t+(2*p0-5*p1+4*p2-p3)*t*t+(-p0+3*p1-3*p2+p3)*t**3)
            pipe(old,p,w,m,10)
            if k in (1,3):ring(.5*(p+old),p-old,w*1.08,w*.28,.31,2,12)
            old=p
def digits(point,text,size,m):
    x,y,z=point
    for j,code in enumerate(text):
        for k,(u,v) in enumerate([(0,.5),(.29,.25),(.29,-.25),(0,-.5),(-.29,-.25),(-.29,.25),(0,0)]):
            if 'abcdefg'[k] not in {'0':'abcdef','7':'abc','4':'bcfg'}[code]:continue
            a=.51 if k in (0,3,6) else .082;b=.087 if k in (0,3,6) else .414
            tab((x,y+size*(u+.821*(j-(len(text)-1)/2)),z+size*v),(.111,a*size,b*size),m)
pick(0)
oval((0,0,91),(12.63,18.91,11.8),8)
plate((-9.7,0,91),(6.63,33.749,15.31),2)
for i in range(5):body.lathe((0,0,97+.911*i),Z,[(-.52,13.7),(.0,14.2),(.53,13.61)],Mats[0],36)
for j in [-1,1]:
    plate((1,j*18.71,92),(14.,4.3,11.67),9);plate((3,j*20.02,94),(9.9,3.12,8.21),2)
    socket(1,j*21.81,92,3.34,(0,j,0));plate((11,j*10.14,95),(6.5,11.27,8.676),0)
    tab((14.43,j*10.14,95),(.41,3.41,6.7),5);tab((15.01,j*10.14,95),(.52,1.23,5.4),3)
    for i in range(3):tab((11.1,j*(4.82+3.35*i),90.21),(.89,1.13,2.04),11)
plate((13.84,0,96.6),(2.43,13.194,5.36),11);tab((15.34,0,96.6),(.67,9.86,3.51),5)
tab((15.89,0,96.6),(.26,2.92,3.12),12)
finish()
pick(1)
flex((0,0,99),(0,0,146),[(0,11.),(.084,12.3),(.192,12.4),(.21,12.99),(.3,13.05),(.43,13.68),(.66,15.56),(.79,14.93),(.87,13.83),(.96,11.72),(1.,8.7)],8,701,.71,1.496,37)
plate((-8.,0,122),(14.32,36.44,32.41),2)
plate((-18.62,0,121),(14.,33.6,46.01),2)
plate((-25.86,0,123),(2.95,30.98,41.43),1)
plate((-27.411,0,121),(1.61,29.41,19.8),11)
for i in range(16):
    tab((-28.63,0,113.87+i*.91),(.59,25.71,.361),2,(0,-.36,0))
plate((-27.86,0,136.8),(1.13,27.,7.08),3)
for i in range(4):tab((-28.71,-8.1+i*1.5,137.),(.51,.666,2.71),7 if i<=2 else 9)
digits((-28.748,6.,137.),'07',4.7,10)
for j in [-1,1]:
    y=16.3*j
    plate((-20,y,121.3),(9.,4.61,42.),9)
    pipe((-21.3,y*1.137,105),(-21.3,y*1.137,137),4.08,1,28)
    for z,k in [(104,2),(111,5),(113,2),(128,3),(137,5)]:ring((-21.3,y*1.137,z),Z,4.481,.811,1.42,k)
    pipe((-21.3,y*1.137,137),(-21.3,y*1.137,140.7),2.02,0,18)
    tab((-26.11,12.1*j,144.7),(.7,3.35,.96),4)
    hose([(-20.,y*1.133,139.),(-13.,y*1.37,145.),(-4,y*1.42,142.3),(4.77,y*1.27,138.),(11.3,y*.755,139.38)],.922,0)
    hose([(-17,y*1.041,108.),(-7,y*1.246,102.97),(3.54,y*1.226,102.),(12.4,y*.86,111.1),(14.98,y*.7,113.62)],1.21,9)
    plate((8.3,j*15.24,126.1),(9.5,6.43,21.659),1,(.08*j,0,-.28*j))
    plate((6.872,j*16.29,138.8),(11.87,5.36,6.88),0,(0,-.27,0))
    tab((11.6,j*15.36,131.3),(2.,3.9,11.6),3,(0,-.022,-.28*j))
    for i in range(6):tab((12.83,j*15.16,127.1+1.59*i),(1.8,3.81,.39),11,(0,.061,-.28*j))
    socket(14.36,j*10.86,113.,3.287)
    tab((14.58,j*13.44,123.22),(3.13,2.4,5.63),0)
plate((11.27,0,126.),(7.92,26.33,28.),1)
plate((15.71,0,128.71),(3.61,24.96,15.92),11)
plate((17.82,0,128.41),(1.97,22.92,13.86),2)
plate((18.959,-2.6,129.8),(.91,14.87,6.),9)
for i in range(22):
    h=1.175+1.444*(.5+.5*sin(i*1.262))**5
    tab((19.45,-8.611+i*.573,129.61),(.134,.294,h),7 if i>5 else 5)
for i in range(6):tab((19.27,-8.04+i*2.235,125.33),(.89,1.68,.777),4 if not i else 5)
digits((18.96,7.881,129.9),'07',4.314,10)
socket(16.32,0,113.59,3.921)
for i,c in enumerate([2,5,0,1,3,11]):
    ring((.82,0,140.11+i*1.132),Z,16.843-.13*i,3.561,1.411,c,48)
finish()
pick(2)
oval((.77,0,161.25),(17.211,16.34,18.097),1,40,20)
# Wraparound face shield with a shallow crown. Metal latch, heated seal and a copper edge.
def shield(r,h,u,v,m):
    pts=[];fs=[];ct=42
    for j in range(19):
        t=j/18.;ang=(-.713+.013*cos(pi*t))*(1-t)+.766*t
        for i in range(ct+1):
            a=(i/ct*2.-1.)*u*(.83+.17*cos(ang*2.8))
            pts.append((2.94+r*cos(a)*cos(ang),v*sin(a)*cos(ang*.81),161.6+h*sin(ang)+1.421*(1.-cos(a))))
            if i and j:
                b=j*(ct+1)+i;fs.append((b-ct-2,b-ct-1,b,b-1))
    body.geo(pts,fs,Mats[m])
shield(17.4,18.7,1.46,17.7,9)
shield(17.78,18.89,1.354,17.871,12)
shield(18.11,18.996,1.311,18.021,6)
plate((14.37,0,148.471),(6.6,20.35,4.162),2)
tab((17.86,0,148.6),(.87,9.1,2.197),11)
for i in range(9):tab((18.34,-3.88+i*.966,148.59),(.34,.331,1.973),5)
for j in [-1,1]:
    axis=(0,j,0)
    plate((-.74,15.93*j,161.63),(11.14,4.94,14.34),2)
    pipe((-.47,16.7*j,161.127),(-.47,19.197*j,161.127),6.01,0,32)
    ring((-.47,19.125*j,161.127),axis,6.017,.54,1.14,5)
    pipe((-.47,19.49*j,161.127),(-.47,20.423*j,161.127),4.73,3,32)
    socket(-.47,20.45*j,161.127,2.9,axis)
    plate((10.26,12.9*j,172.2),(7.29,4.11,4.97),2,(0,.177,-.056*j))
    plate((13.92,12.9*j,171.6),(1.22,3.2,2.96),11,(0,.177,-.056*j))
    for k in [-1,1]:pipe((14.144,12.9*j,171.47+k*.681),(14.96,12.9*j,171.47+k*.681),.593,7,12)
    for k in [-1,1]:
        tab((-.77+4*k,18.45*j,167.033),(1.51,.171,1.18),10)
    hose([(-6.281,15.979*j,158.67),(-12.321,13.973*j,155.36),(-14.13,8.111*j,149.1),(-11.53,5.675*j,146.7)],1.126,11)
for i in range(5):plate((-.94-i*2.08,0,179.-i*.424),(1.522,8.641,1.21),2,(0,-.2,0))
plate((-16.1,0,160.2),(1.916,10.67,4.62),2)
tab((-17.611,0,160.22),(.317,7.456,1.84),4)
ring((1.,0,146),Z,15.12,2.,1.44,11,44)
finish()
for j,idx in [(-1,3),(1,6)]:
    y=j*11.5
    pick(idx)
    flex((1.,y,48),(0.,j*10.41,93.),[(i/26,8.71+2.447*sin(pi*i/33)+.374*cos(i*1.7)) for i in range(27)],8,13*j,.67,.898)
    plate((3.63,y*1.56,69.78),(14.41,6.1,17.6),2,(0,-.051,0))
    plate((2.433,y*1.78,69.),(13.863,4.132,14.186),8)
    plate((2.017,y*1.876,75.),(14.41,3.471,5.781),1)
    for k in [-1,1]:
        tab((2.017+4.04*k,y*1.996,70.),(1.86,.909,14.215),9)
        tab((2.017+4.04*k,y*2.072,72.),(1.961,.913,3.89),5)
    for z,r,c in [(80,11.047,0),(81.,11.174,3),(59.9,10.65,9),(61.458,10.496,2),(53.4,9.79,5)]:
        ring((.51,y,z),Z,r,1.346,1.43,c)
    plate((8.5,y,71.),(4.46,13.771,11.23),1)
    tab((10.99,y,71.7),(.67,11.14,2.28),3)
    for n in range(11):tab((11.313,y-4.71+.871*n,75.56),(.49,.32,.84+1.36*(n%2)),0)
    for u in [-1,1]:
        pipe((11.172,y+u*5.41,67.38),(11.442,y+u*5.41,67.38),.49,11,8)
    oval((1.,y,49),(9.4,9.41,9.7),0)
    finish()
    pick(idx+1)
    flex((0,y,9.),(1.,y,50.),[(i/28,7.47+1.118*sin(pi*i/28)+.377*cos(i*1.93)) for i in range(29)],8,j*11,.42,.962)
    plate((6.27,y,31.352),(6.546,13.5,20.877),1,(0,.058,0))
    plate((9.18,y,48.721),(6.42,14.166,14.5),2,(0,.073,0))
    plate((12.269,y,48.456),(1.95,10.967,9.081),1)
    for u in [-1,1]:
        pipe((1.,y+8.114*u,48.003),(1.,y+10.71*u,48.003),4.872,11,22)
        ring((1.,y+10.687*u,48.003),(0,u,0),3.702,.571,.617,5,24)
        tab((1.2,y+9.05*u,33.323),(2.871,1.44,15.119),2)
    for z,r,c in [(11,8.456,5),(13,8.54,0),(15,8.98,2),(16.8,9.236,3),(18.2,8.86,5),(37.61,9.23,9),(40.,9.81,2)]:
        ring((.42,y,z),Z,r,.966,1.69,c)
    for k in range(6):tab((9.677,y,26.771+k*1.26),(.51,8.107,.427),2)
    finish()
    pick(idx+2)
    oval((3.81,y,8.),(13.93,8.46,7.28),0,24)
    plate((4.53,y,3.78),(28.14,17.197,3.73),9)
    plate((11.678,y,7.27),(14.167,16.339,5.969),2,(0,.141,0))
    plate((-4.556,y,8.968),(8.31,16.845,9.242),2)
    for k in range(8):
        for u in [-1,1]:tab((-7.+k*3.38,y+u*4.03,1.03),(2.04,8.,1.916),9,(0,0,.204*u))
    for k in range(3):plate((6.+3.04*k,y,12.073-.73*k),(1.53,14.4,1.912),5 if k==1 else 2,(0,.21,0))
    finish()
for j,idx in [(-1,9),(1,12)]:
    y=28.5*j
    pick(idx)
    oval((0,j*23.3,134.69),(9.107,8.43,10.411),0)
    flex((1.,y,103.),(0.,23.45*j,136.),[(i/23,7.344+1.6*sin(pi*i/29)+.318*cos(i*1.921)) for i in range(24)],8,19*j,.48,.921)
    plate((-1.319,j*28.438,135.5),(15.46,8.12,11.23),1,(-.286*j,0,.062*j))
    oval((-.912,j*26.52,138.),(9.714,7.887,6.613),1)
    plate((0.,j*31.494,130.96),(14.043,5.174,10.9),3,(-.11*j,0,0))
    ring((0.,j*34.46,130.211),(0,j,0),3.742,1.24,.871,5)
    tab((0,j*34.97,130.114),(1.311,1.064,4.01),10)
    for k in (0,1,2):ring((.38,y*.966,110.6+1.084*k),Z,8.1,.819,.913,[2,3,5][k])
    oval((1.,y,104.),(8.056,7.648,7.881),0,22)
    finish()
    pick(idx+1)
    axis0=V((-11,.5*j,25)).normalized()
    flex((12.,j*28,79.),(1.,y,104.),[(i/20,6.401+1.021*sin(i*pi/22)+.24*cos(1.75*i)) for i in range(21)],8,18*j,.416,.918)
    plate((9.613,y,95.),(7.73,12.826,12.58),1,(0,-.385,0))
    for n in range(7):
        tab((13.556-n*.431,y,92.61+1.13*n),(.45,8.47,.381),2,(0,-.376,0))
    plate((7.31,y*1.189,92.),(11.496,5.03,13.127),2,(0,-.37,0))
    plate((8.11,y*1.27,92.59),(7.94,2.06,9.41),11,(0,-.37,0))
    for z in range(5):tab((5.881+.683*z,y*1.306,95.763-z*1.571),(4.1,.331,.716),7 if j==-1 and z<3 else 5,(0,-.369,0))
    for n,c in enumerate([5,0,2,3,5,0]):ring(V((12.,j*28,79.))+axis0*(n*1.17),axis0,7.47,.877,.991,c,26)
    finish()
    pick(idx+2)
    oval((13.47,j*28.,75.48),(6.026,4.137,7.117),9,22)
    plate((13.82,j*30.977,74.881),(9.48,2.46,7.237),2,(0,-.125,0))
    for n in range(4):
        pt=V((9.34+2.744*n,27.9*j,71.482))
        last=pt
        for l in range(3):
            nxt=last+V((.357-.129*n,-j*(.33+.59*l),-(3.23-.52*l)*(1-.059*abs(n-2))))
            pipe(last,nxt,1.36 if l==0 else 1.22,0 if l==0 else 9,12)
            oval(nxt,(1.235,1.147,1.382),2 if l==0 else 9,12,6)
            last=nxt
        tab((pt.x,31.44*j,72.41),(1.769,1.072,2.94),1)
    hose([(17.81,y*.983,76.01),(20.,y*.887,73.874),(19.32,y*.821,70.846),(18.07,y*.793,69.81)],1.89,9)
    finish()
if expedition:
    kit=root/'Art/Prism/Expedition.py'
    exec(compile(kit.read_bytes(),str(kit),'exec'))
# Joint origins, display bones and a non-destructive reference animation.
arm=bpy.data.armatures.new('Pressure rig')
rig=ob('Watch / control',arm);rig.show_in_front=False
bpy.context.view_layer.objects.active=rig;rig.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
bones=[]
for i,(name,origin,parent) in enumerate(joints):
    bone=arm.edit_bones.new(name);bone.head=origin
    child=next((pt for nm,pt,par in joints if par==i),None)
    bone.tail=child or V(origin)+V((13,0,0) if 'Boot' in name else (0,0,19 if i==2 else -12))
    if parent>=0:bone.parent=bones[parent]
    bones.append(bone)
bpy.ops.object.mode_set(mode='OBJECT')
for q in groups:
    i=q['joint'];q.parent=rig
    group=q.vertex_groups.new(name=joints[i][0]);group.add(list(range(len(q.data.vertices))),1.,'REPLACE')
    mod=q.modifiers.new('Sealed joint','ARMATURE');mod.object=rig
s.render.fps=24;s.frame_start=1;s.frame_end=97
for frame in range(1,98,2):
    t=(frame-1)*tau/24
    for index,(name,o,parent) in enumerate(joints):
        p=rig.pose.bones[name];p.rotation_mode='QUATERNION'
        q=arm.bones[name].matrix_local.to_quaternion()
        a=sin(t)*(-1 if name.endswith('R') else 1)
        pitch={'Thigh':a*.397,'Calf':.128+.51*max(0,cos(t)*(-1 if name.endswith('R') else 1)),
               'Upper':-.272*a,'Lower':-.088-.1*abs(a),'Boot':-.19}.get(name.split('.')[0],0)
        delta=Quaternion((0,1,0),pitch if frame<=49 else 0)
        if frame>49:
            f=sin((frame-49)*pi/48)
            val={'Upper.R':-1.342,'Lower.R':-.377,'Spine':.151,'Helmet':-.221}.get(name,0.)
            delta=Quaternion((0,1,0),val*f)
        p.rotation_quaternion=q.inverted()@delta@q;p.keyframe_insert('rotation_quaternion',frame=frame)
for t,f in [('WALK / 2 cycles',1),('CHECK / scan',49)]:s.timeline_markers.new(t,frame=f)
s.frame_set(1)
# Export with the rig in its exact rest pose, in joint-local centimetres.
arm.pose_position='REST'
bpy.context.view_layer.update()
export=root/'Art/ExportWatch.py'
bpy.data.texts.load(str(export))
if expedition:
    for kit_id in (1,2,3):
        exec(compile(export.read_bytes(),str(export),'exec'))
    for part in groups:
        if part.get('kit',1)!=1:
            part.hide_render=True;part.hide_set(True)
else:
    exec(compile(export.read_bytes(),str(export),'exec'))
arm.pose_position='POSE'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/('Art/ExpeditionKits.blend' if expedition else 'Art/WatchSuit.blend')))
