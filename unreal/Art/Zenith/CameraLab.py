"""Offline cinematography helpers shared by the forensic optics and drive coverage.
No operator depends on a running Blender session. All distances are in metres.
"""
# SPDX-License-Identifier: MIT
import os,sys,math,json,random
from pathlib import Path
from math import pi,cos,sin,exp,radians,tau
import bpy
from mathutils import Vector,Matrix,Quaternion
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here.parent/'Meridian'),str(here)]
sys.dont_write_bytecode=True
from Fabric import *
B=bpy.data
def fresh(title,n):
    if bpy.data.filepath or '--factory-startup' not in sys.argv:raise RuntimeError('Use an isolated factory seat')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene;s.name=title
    s.world=B.worlds.new('Beyond the shadow')
    s.world.use_nodes=True
    s.world.node_tree.nodes.get('Background').inputs['Color'].default_value=(.00028,.00049,.00124,1.)
    s.frame_start=1;s.frame_end=n;s.render.fps=60;s.render.fps_base=1.
    s.render.resolution_x=1920;s.render.resolution_y=804;s.render.resolution_percentage=100
    s.render.engine='CYCLES'
    s.cycles.samples=18
    s.cycles.max_bounces=5;s.cycles.glossy_bounces=3;s.cycles.diffuse_bounces=2
    s.cycles.transmission_bounces=4;s.cycles.transparent_max_bounces=8
    s.cycles.sample_clamp_indirect=2.61
    s.cycles.use_denoising=True
    s.render.use_persistent_data=True
    s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast'
    s.view_settings.exposure=.36
    s.render.use_motion_blur=True
    s.render.motion_blur_shutter=.38
    return s
def link(ob,parent=None,collection=None):
    (collection or bpy.context.scene.collection).objects.link(ob);ob.parent=parent
    return ob
def group(name,loc=O,parent=None,collection=None):
    ob=link(B.objects.new(name,None),parent,collection)
    ob.location=loc;ob.empty_display_size=.036
    return ob
def kv(obj,attr,value,f):
    setattr(obj,attr,value);obj.keyframe_insert(data_path=attr,frame=f)
def linear():
    for act in B.actions:
        for layer in act.layers:
            for clip in layer.strips:
                for slot in act.slots:
                    bag=clip.channelbag(slot)
                    if not bag:continue
                    for f in bag.fcurves:
                        for p in f.keyframe_points:p.interpolation='LINEAR'
def ease(a,b,f):
    u=min(1.,max(0.,(f-a)/(b-a)))
    return u*u*(3.-2.*u)
def smooth(a,b,f):
    u=min(1.,max(0.,(f-a)/(b-a)))
    return u*u*u*(10.+u*(-15.+6.*u))
def aim(ob,target,tilt=0):
    ob.rotation_euler=((V(target)-ob.location).to_track_quat('-Z','Y')@Quaternion(Z,radians(tilt))).to_euler()
def camera(s,lens=36.,fstop=2.8,squeeze=1.):
    c=B.cameras.new('Solstice / scope 2.39')
    c.clip_start=.006;c.clip_end=200000
    c.lens=lens;c.sensor_width=36.;c.sensor_fit='HORIZONTAL'
    c.dof.use_dof=True;c.dof.aperture_fstop=fstop;c.dof.aperture_blades=9
    c.dof.aperture_ratio=squeeze
    ob=link(B.objects.new('Kepler / inspection glass',c));s.camera=ob
    return ob
def lamp(name,at,target,watts,hue,size,shape='AREA',parent=None,height=None):
    l=B.lights.new(name,shape)
    l.energy=watts;l.color=hue
    if shape=='AREA':
        l.shape='RECTANGLE' if height else 'DISK'
        l.size=size
        if height:l.size_y=height
    if shape=='POINT':l.shadow_soft_size=size
    if shape=='SUN':l.angle=size
    ob=link(B.objects.new(name,l),parent);ob.location=at;aim(ob,target)
    return ob
def plate_label(label,at,rotation,size,m,parent=None,emboss=.0003,spacing=1.):
    font=B.curves.new('Marking / '+label,'FONT')
    font.body=label;font.size=size;font.align_x='CENTER';font.align_y='CENTER'
    font.space_character=spacing;font.resolution_u=5;font.extrude=emboss;font.bevel_depth=emboss*.37
    ob=link(B.objects.new('Engraving / '+label,font),parent)
    ob.location=at;ob.rotation_euler=rotation.to_euler()
    ob.data.materials.append(m.make());return ob
def rig(key,at=O,parent=None,angles=O):
    data=parts[key];coll=bpy.context.scene.collection
    obj=group(key,at,parent);obj.rotation_euler=angles
    for n,part_ in data.chunks.items():
        if not part_.f:continue
        child=finish(n,part_,coll);child.parent=obj
    return obj
def instance(template,at,parent,rot):
    obj=group(template.name,at,parent);obj.rotation_euler=rot.to_euler()
    for child in template.children:
        c=child.copy();link(c,obj)
    return obj
def node(tree,kind,x=0,y=0,**kw):
    a=tree.nodes.new('ShaderNode'+kind)
    a.location=(x,y)
    for k,v in kw.items():setattr(a,k,v)
    return a
def plug(tree,data,inlet):
    if isinstance(data,bpy.types.NodeSocket):tree.links.new(data,inlet)
    else:inlet.default_value=data
def op(tree,key,a,b=None,c=None):
    t=node(tree,'Math',operation=key)
    for j,v in enumerate([a,b,c]):
        if v is not None:plug(tree,v,t.inputs[j])
    return t.outputs[0]
def mix2(tree,a,b,f=1.,key='MIX'):
    t=node(tree,'MixRGB',blend_type=key)
    plug(tree,f,t.inputs[0]);plug(tree,a,t.inputs[1]);plug(tree,b,t.inputs[2])
    return t.outputs[0]
def vivid(key,hue,energy):
    m=Finish(key,hue,.2,.19,4)
    ma=m.make();p=ma.node_tree.nodes.get('Principled BSDF')
    p.inputs['Emission Strength'].default_value=energy
    return m
def patina(m,scale=116.,coarseness=.16,amount=.00067):
    if not m.use_nodes:return
    nt=m.node_tree;p=nt.nodes.get('Principled BSDF')
    if not p:return
    c=node(nt,'TexCoord',-930,295)
    spectrum=node(nt,'TexNoise',-654,328)
    spectrum.inputs['Scale'].default_value=scale
    spectrum.inputs['Detail'].default_value=4.7
    spectrum.inputs['Roughness'].default_value=.647
    plug(nt,c.outputs['Object'],spectrum.inputs['Vector'])
    graze=node(nt,'MapRange',-325,461)
    for i,v in enumerate((.29,.76,max(.037,m.roughness-coarseness*.58),min(.9,m.roughness+coarseness*.71)),1):
        graze.inputs[i].default_value=v
    plug(nt,spectrum.outputs['Fac'],graze.inputs[0])
    plug(nt,graze.outputs[0],p.inputs['Roughness'])
    nick=node(nt,'Bump',-279,102)
    nick.inputs['Strength'].default_value=.352
    nick.inputs['Distance'].default_value=amount
    plug(nt,spectrum.outputs['Fac'],nick.inputs['Height'])
    plug(nt,nick.outputs[0],p.inputs['Normal'])
def save(s,file,packed=True):
    linear();s.frame_set(1)
    if packed:
        for i in B.images:
            if i.source=='FILE' and not i.packed_file:
                i.pack()
            if i.source=='FILE' and i.packed_file:
                nm='//Textures/'+Path(i.filepath).name
                i.filepath_raw=nm
                for item in i.packed_files:item.filepath=nm
    for screen in B.screens:
        for a in screen.areas:
            for ui in a.spaces:
                if ui.type=='FILE_BROWSER' and ui.params:ui.params.directory=b'//'
    bpy.context.preferences.filepaths.save_version=0
    file=Path(file);file.parent.mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(file),relative_remap=False,compress=True)
    print('ZENITH_CAMERA_NEGATIVE',file.name,len(s.objects),s.frame_end,flush=True)
