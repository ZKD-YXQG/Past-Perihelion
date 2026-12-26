"""Insulated evacuation sledge carrying the surviving mainframe.
Forward -Y, ground Z=0. Pull boss 110 cm forward of the centre of mass.
Run with Blender 5.1 from the project tree."""
from pathlib import Path
exec(compile(Path(__file__).with_name('Workshop.py').read_bytes(),'Workshop.py','exec'))
g=Parts()
for side in (-1,1):
    x=41*side
    # Each runner and its bronze shoe is formed from the same curve.
    rail=[(100,12),(86,4),(71,2),(-68,2),(-82,4),(-93,11),(-103,25),(-105,33)]
    for h,mat,w in [(0,inox,1.7),(2.4,blue,3),(5,amber,1.43)]:
        for (y,z),(y1,z1) in zip(rail,rail[1:]):
            v,d=y1-y,z1-z
            g.box((x,.5*(y+y1),h+.5*(z+z1)),(12,sqrt(v*v+d*d)+.71,w),mat,(math.atan2(d,v),0,0))
    for j in (-1,1):
        y=j*61.
        g.rod((x,y,6),(x-4*side,y,32),4.2,black,10)
        g.rod((x,y,9),(x-4*side,y,18),5.14,amber,10)
        g.rod((x,y,7),(x,y-j*23,31),1.67,inox,9)
        g.rod((x,y,13),(x,y+j*12,30),2.81,blue,12)
    g.rod((x,-89,27),(x,91,27),3.4,fe,14)
    for y in (-77,-43,-36,38,44,82):g.ring((x,y,27),Y,4.9,2,2,iv,14)
    # Pair of tank warmers and rocker mounts.
    g.rod((x,-63.,45),(x,63.,45),6.11,fe,18)
    for j in range(7):
        y=(j-3)*19.12
        g.ring((x,y,45),Y,7.07,1.98,2.6,amber if j!=4 else inox,19)
        g.rod((x,y,30),(x,y,37),2.46,black,10)
    for j in (-1,1):
        if j==1:g.rod((x,-80.,29),(0,-110.,33),2.3,amber)
        g.box((x,j*75,36),(12,11,16),blue)
        g.box((x,j*81.,37),(8.7,2.3,5.4),lit if j<0 else red)
for i in range(12):
    g.box((0,-77+14*i,29),(76,13.62,9.7),blue if i%4 else inox)
for j in range(3):
    y=(j-1)*41.
    g.box((0,y,54.),(68,39.2,41),iv if j!=1 else amber)
    g.box((0,y,75.),(69,39.4,4),black)
    g.box((0,y,79.),(65,37,6),blue)
    g.box((0,y,82.4),(56,28,1.8),iv)
    for k in range(12):
        g.box(((k-5.5)*4,y,83.6),(2.63,19,1.2),fe if j!=1 else inox)
    for side in (-1,1):
        g.box((side*34,y,60),(3,32,14),fe)
        for k in range(5):g.box((side*35.7,y+5.7*(k-2),60),(1.3,3.91,9.63),lit if k<2 else black)
        g.box((side*27.,y,84.6),(4.,40.,2.9),amber)
        for q in (-1,1):
            g.box((side*32.3,y+17*q,56),(6.,4.4,43.8),fe)
            g.rod((side*24,y+15*q,84),(side*24,y+15*q,86),1.68,inox,6)
            g.rod((side*37,y+17*q,47),(side*37,y+17*q,89),1.16,amber,9)
for j in (-1,1):
    g.box((0,j*62.,63),(57,3.4,18),black)
    for k in range(12):
        g.box(((k-5.5)*3.8,j*64.3,63),(1.9,1.1,9.9),lit if k<4 else inox)
g.rod((-31,64,46),(-31,64,148),1.16,fe,12)
g.ring((-31,64,109),Z,2.3,1.9,13,amber,14)
g.rod((-31,64,148),(-31,64,214),.51,inox,10)
g.rod((-31,64,206),(-31,64,214),.88,lit,12)
g.ring((0,-111,33),Z,6.2,3.1,5.14,fe,18)
write(g,'Sledge',0,.086,(0,0,0))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Prism/Traverse.blend'))
