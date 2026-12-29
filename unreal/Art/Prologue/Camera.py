"""Past Perihelion / Vigil. Blender 5.1 native optical pipeline.
blender -b --factory-startup -P Art/Prologue/Camera.py -- limb 1280 6 1,130,312
Use 'all' in place of a comma-separated frame list for a resumable shot.
Lengths are in metres in space and on the deck. No external footage.
"""
import bpy,sys,time,os,math,random,struct,warnings
from pathlib import Path
from mathutils import Vector as V, Matrix as M, Euler,Quaternion
import numpy as np
from math import cos,sin,pi,tau,radians as rad,exp,sqrt
warnings.filterwarnings('ignore',category=DeprecationWarning)
arts=Path(__file__).resolve().parent
if str(arts) not in sys.path:sys.path.insert(0,str(arts))
root=arts.parents[1]
cache=root/'Saved/Reel'
cache.mkdir(exist_ok=True,parents=True)
def load(n):exec(compile((arts/(n+'.py')).read_bytes(),str(arts/(n+'.py')),'exec'),globals())
load('Edit');load('Rail')
shot,width,samples,selection=sys.argv[sys.argv.index('--')+1:][:4]
width,samples=int(width),int(samples)
sec=length[shot];fps=int(os.getenv('PP_RATE','60'))
assert fps in (24,30,48,60)
frames=Path(os.environ.get('PP_FRAME_ROOT',root/'Saved'/'HFR')).resolve()/f'{width}_{fps}'

N=fps*sec
preview=selection!='all' and not selection.startswith('take')
rng=random.Random(31117)
def clamp(f):return min(1.,max(0.,f))
def smooth(f):
    t=clamp(f);return t*t*(3-2*t)
def tween(a,b,t):return a+(b-a)*t
def kv(o,k,v,f):
    setattr(o,k,v)
    o.keyframe_insert(data_path=k,frame=f)
def pos(o,p,f):kv(o,'location',p,f)
def kcurve(o,k,fn,n=8):
    for i in range(n+1):
        t=i/n;kv(o,k,fn(t),1+t*(N-1))
def fade(o,amp,k='energy',n=10):
    kcurve(o,k,amp,n)
def emiss(m):return m.node_tree.nodes.get('Principled BSDF').inputs['Emission Strength']
def orient(a,b,roll=0):
    return (V(b)-V(a)).normalized().to_track_quat('-Z','Y') @ Quaternion((0,0,1),rad(roll))
def scene():
    global s,cam
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.edit.keyframe_new_interpolation_type='LINEAR'
    s=bpy.context.scene;s.name='PP07 • '+shot
    s.world=bpy.data.worlds.new('Umbra')
    s.render.engine='CYCLES';s.render.resolution_x=width;s.render.resolution_y=round(width*804/1920/2)*2
    s.render.resolution_percentage=100;s.render.fps=fps;s.render.use_persistent_data=True
    s.render.image_settings.file_format='JPEG';s.render.image_settings.quality=99
    s.render.use_file_extension=True
    s.render.use_motion_blur=True;s.render.motion_blur_shutter=.49
    s.cycles.samples=samples;s.cycles.use_adaptive_sampling=True;s.cycles.adaptive_min_samples=min(4,samples)
    s.cycles.adaptive_threshold=.09 if samples<8 else .055
    s.cycles.use_denoising=True;s.cycles.max_bounces=5
    s.cycles.diffuse_bounces=2;s.cycles.glossy_bounces=3;s.cycles.transmission_bounces=4
    s.cycles.volume_bounces=0;s.cycles.sample_clamp_indirect=3
    s.cycles.caustics_reflective=False;s.cycles.caustics_refractive=False
    s.cycles.use_animated_seed=False;s.cycles.seed=349
    s.cycles.blur_glossy=.85
    s.cycles.use_light_tree=True
    pref=bpy.context.preferences.addons['cycles'].preferences
    for api in ([] if os.environ.get('PP_CPU')=='1' else ['OPTIX','CUDA']):
        try:
            pref.compute_device_type=api;pref.get_devices()
            if not any(d.type==api for d in pref.devices):continue
            for d in pref.devices:d.use=d.type==api
            s.cycles.device='GPU';s.cycles.denoising_use_gpu=True
            if api=='OPTIX':s.cycles.denoiser='OPTIX'
            print('DEVICE',api,flush=True);break
        except Exception as exc:print(exc)
    s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast'
    s.view_settings.exposure=0
    s.render.film_transparent=False;s.frame_start=1;s.frame_end=N
    cam=ob('Lens • Vista',bpy.data.cameras.new('Super 35'))
    cam.data.sensor_width=36;cam.data.clip_start=.025;cam.data.clip_end=1300000
    cam.rotation_mode='QUATERNION'
    s.camera=cam
def ob(label,data,parent=None):
    o=bpy.data.objects.new(label,data);s.collection.objects.link(o)
    if parent:o.parent=parent
    return o
def axis(label,p=(0,0,0),parent=None):
    o=ob(label,None,parent);o.location=p;return o
def camera(fn,steps=18,aperture=0.):
    prev=None
    if shot in ('puncture','plough','fall','flash','nova','sentience','crossing','vault','coast','stasis','interrupt','bootstrap','genesis','foundry','post','corehit','graze','bowshock','strikeice','shield'):
        clock=lambda t:t
    else:
        clock,spread=pacing(fn)
        print('RAIL',shot,'raw deviation',round(spread,4),flush=True)
    steps=N-1
    for i in range(steps+1):
        t=i/steps;f=1+i
        eye,focus,mm,roll=fn(clock(t))
        q=orient(eye,focus,roll)
        if prev and q.dot(prev)<0:q.negate()
        prev=q.copy()
        pos(cam,eye,f);kv(cam,'rotation_quaternion',q,f);kv(cam.data,'lens',mm,f)
        if aperture:
            cam.data.dof.use_dof=True;cam.data.dof.aperture_fstop=aperture
            cam.data.dof.aperture_ratio=1.35;cam.data.dof.aperture_blades=9
            kv(cam.data.dof,'focus_distance',(V(eye)-V(focus)).length,f)
def light(label,p,aim,color,energy,size,kind='AREA',height=0,parent=None):
    lamp=bpy.data.lights.new(label,kind)
    lamp.energy=energy;lamp.color=color;o=ob(label,lamp,parent);o.location=p
    if kind!='POINT':o.rotation_euler=orient(p,aim).to_euler()
    if kind=='AREA':
        lamp.shape='RECTANGLE' if height else 'DISK';lamp.size=size
        if height:lamp.size_y=height
    if kind=='SUN':lamp.angle=rad(size)
    if kind=='POINT':lamp.shadow_soft_size=size
    return o
def sun(direction,color,power,size=1.21):return light('Distant key',direction,(0,0,0),color,power,size,'SUN')
def material(name,color,metal=0,rough=.42,glow=0,coat=0):
    m=bpy.data.materials.new(name);m.use_nodes=True
    m.diffuse_color=(*color,1)
    p=m.node_tree.nodes.get('Principled BSDF')
    for key,value in [('Base Color',(*color,1)),('Metallic',metal),('Roughness',rough),('Coat Weight',coat),('Emission Color',(*color,1)),('Emission Strength',glow)]:
        p.inputs[key].default_value=value
    return m
def graph(m):
    tree=m.node_tree
    def create(kind,sets=None,**params):
        z=tree.nodes.new('ShaderNode'+kind)
        for key,value in params.items():setattr(z,key,value)
        if sets:
            for i,v in sets.items():
                if isinstance(v,bpy.types.NodeSocket):tree.links.new(v,z.inputs[i])
                else:z.inputs[i].default_value=v
        return z
    return create,tree.links.new
def loadtex(path,raw=False):
    im=bpy.data.images.load(str(path),check_existing=True)
    if raw:im.colorspace_settings.name='Non-Color'
    return im
def alloy(label,base,mt=.68,rgh=.38,period=28.,depth=.009,contrast=.94,shine=.16):
    m=material(label,base,mt,rgh,coat=shine)
    p=m.node_tree.nodes.get('Principled BSDF')
    n,wire=graph(m)
    co=n('TexCoord').outputs['Object']
    scale=n('VectorMath',{0:co,'Scale':1/period},operation='SCALE')
    sheet=n('TexImage',{0:scale.outputs[0]},image=loadtex(cache/'Seam.png',True),projection='BOX',projection_blend=.16)
    plate=n('SeparateColor',{0:sheet.outputs[0]})
    ao=n('Math',{0:plate.outputs[0],1:contrast,2:1-.71*contrast},operation='MULTIPLY_ADD')
    albedo=n('VectorMath',{0:base,'Scale':ao.outputs[0]},operation='SCALE')
    wire(albedo.outputs[0],p.inputs['Base Color'])
    rough=n('Math',{0:plate.outputs[1],1:.38,2:rgh-.165},operation='MULTIPLY_ADD')
    wire(rough.outputs[0],p.inputs['Roughness'])
    relief=n('Bump',{'Height':plate.outputs[2],'Strength':.61,'Distance':depth})
    wire(relief.outputs[0],p.inputs['Normal'])
    return m
def sky(power=1,spin=0,tilt=0):
    w=s.world;w.use_nodes=True
    n,wire=graph(w)
    b=w.node_tree.nodes.get('Background')
    b.inputs[1].default_value=power
    ray=n('TexCoord').outputs['Generated']
    v=n('Mapping',{'Vector':ray,'Rotation':(rad(tilt),0,rad(spin))})
    tex=n('TexEnvironment',{0:v.outputs[0]},image=loadtex(cache/'Belt.exr',True))
    wire(tex.outputs[0],b.inputs[0]);return b
def optics(threshold=1.2,amount=.34,squeeze=.13):
    t=s.compositing_node_group=bpy.data.node_groups.new('Photochemical halation','CompositorNodeTree')
    t.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
    a=t.nodes.new('CompositorNodeRLayers')
    old=a
    for typ,weight in [('Fog Glow',amount),('Streaks',squeeze)]:
        if not weight:continue
        z=t.nodes.new('CompositorNodeGlare');z.inputs['Type'].default_value=typ
        z.inputs['Quality'].default_value='Medium'
        z.inputs['Strength'].default_value=weight;z.inputs['Threshold'].default_value=threshold if typ=='Fog Glow' else 2.25*threshold
        z.inputs['Size'].default_value=.47;z.inputs['Saturation'].default_value=.89
        if typ=='Streaks':
            z.inputs['Streaks'].default_value=2;z.inputs['Iterations'].default_value=4
            z.inputs['Color Modulation'].default_value=.063;z.inputs['Fade'].default_value=.91
        t.links.new(old.outputs[0],z.inputs[0]);old=z
    t.links.new(old.outputs[0],t.nodes.new('NodeGroupOutput').inputs[0])
    s.render.compositor_device='CPU' if os.environ.get('PP_CPU')=='1' else 'GPU'
def save():
    global s
    if os.getenv('VIGIL_SAVE')=='1':
        bpy.context.preferences.filepaths.save_version=0
        bpy.ops.wm.save_as_mainfile(filepath=str(cache/(shot+'_hfr.blend')))
    sub=frames/shot;sub.mkdir(parents=True,exist_ok=True)
    if preview:
        targets=[int(i) for i in selection.split(',')]
    else:
        start,end=(1,N) if selection=='all' else tuple(map(int,selection[4:].split(':')))
        targets=[i for i in range(start,end+1) if not (sub/(str(i).zfill(4)+'.jpg')).is_file()]
    proof=Path(os.environ.get('PP_PREVIEW_ROOT',cache)).resolve()
    if preview:proof.mkdir(exist_ok=True,parents=True)
    for i in targets:
        assert 1<=i<=N
        dest=proof/(shot+'_'+str(i)+'.jpg') if preview else sub/(str(i).zfill(4)+'.jpg')
        print('VIGIL_BEGIN',shot,i,flush=True)
        s.frame_set(i)
        print('VIGIL_SYNC',shot,i,flush=True)
        s.render.filepath=str(dest.with_name('next_'+dest.name))
        ts=time.monotonic()
        bpy.ops.render.render(write_still=True)
        os.replace(s.render.filepath,dest)
        print('VIGIL_FRAME',shot,i,round(time.monotonic()-ts,3),flush=True)
        if (cache/('stop_'+shot)).is_file() or (frames/'PAUSE').is_file():break
    print('VIGIL_DONE',shot,flush=True)
scene()
load('Machinery')
load(module[shot])
if selection.startswith('draft='):load('DraftPass')
elif selection.startswith('native='):load('Production')
else:save()
