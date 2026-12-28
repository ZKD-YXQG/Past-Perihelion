"""Save the approval model, with a camera-free orthographic modelling view."""
# SPDX-License-Identifier: MIT
out9=Path(os.environ['PP_STUDY'])/'Review'
out9.mkdir(parents=True,exist_ok=True)
s.name='ASTERIA   /   Commissioning'
s.unit_settings.system='METRIC'
s.render.filepath='//Frames/assembly/####'
s.render.fps=60
s.frame_start=1;s.frame_end=N
assert N==2160
s.render.use_motion_blur=False
s.frame_set(1513)
s['Length convention']='Metres. Stern to bow +X  /  Port -Y  /  Deck 07 at Z=0.'
s['Inspection']='1513 open, 2160 closed. Layers 02 hull removed, 03 services, 04 accommodation. Decks 05 to 10.'
s['Registry']='Decks.json / Services.json / Propulsion.json. Socket and Address are physical node IDs.'
# All meshes remain in their original transforms. Organise by assembly stage,
# including the radiators which ride on the aft outer shell carriers.
cache9={}
def lot9(title,parent=None):
    k=(title,parent)
    if k not in cache9:
        group=bpy.data.collections.new(title)
        (parent or s.collection).children.link(group)
        cache9[k]=group
    return cache9[k]
draw9=lot9('00   •   Flight camera and rig')
base9=lot9('01   •   Keel and inner bottom')
hotel9=lot9('02   •   Decks     |     179 compartments')
skin9=lot9('03   •   Hull sleeves')
wing9=lot9('04   •   Heat exchangers')
dock9=lot9('05   •   Kepler Yard')
sky9=lot9('06   •   Earth, stars and light')
bus9=lot9('07   •   Services')
case9=lot9('08   •   Pressure hulls')
drives9=lot9('09   •   Propulsion')
systems9={k:lot9(k+'   /   '+n[1]+' · '+n[0],bus9) for k,n in LEGEND.items()}
systems9.update({q:lot9(q,case9) for q in ('JACKET','HAB')})
systems9.update({q:lot9(q,drives9) for q in ('POD','MAIN')})
systems9['FRAME']=lot9('Saddles and trusses',base9)
room9={}
for level9 in range(5,11):
    deck9=lot9('D%02d    |    Z  %+.1f m'%(level9,(7-level9)*RISER),hotel9)
    for idx9 in range(15):
        room9[deck_roots[level9,idx9]]=lot9('%02d-%02d    /    frame %02d'%(level9,idx9+1,idx9+1),deck9)
def family9(o):
    t=o
    while t:
        sysname=t.get('System')
        if sysname in systems9:return systems9[sysname]
        if t.get('Stage') in ('Drive','RCS'):return drives9
        if t.get('Stage') in ('Cell','Plant','Storage','Joint','Rest','Ecology'):
            if o.type=='FONT':return case9
            return draw9
        if t in room9:return room9[t]
        if t.get('Stage')=='Skin':return lot9('Port  /  P' if t.name.startswith('Port') else 'Starboard  /  S',skin9)
        if t.get('Stage')=='Thermal':return lot9('Radiator   '+t.name,wing9)
        if t==dock:return dock9
        if t==ship:return draw9 if t==o else base9
        if t==cam:return draw9
        t=t.parent
    return sky9
for item9 in tuple(s.objects):
    group9=family9(item9)
    for old9 in tuple(item9.users_collection):old9.objects.unlink(item9)
    group9.objects.link(item9)
    if item9.type=='EMPTY':item9.empty_display_size=.25
# Switch to this view layer to get the cross-section even at the last frame.
bpy.context.view_layer.name='01   /   Assembly'
xray9=s.view_layers.new('02   /   Cutaway')
for c9 in (skin9,wing9,dock9,sky9):xray9.layer_collection.children[c9.name].exclude=True
xray9.use=False
for title9,omit9 in [('03   /   Engineering',(skin9,dock9,sky9,hotel9,case9,base9,wing9)),
                     ('04   /   Deck access',(skin9,wing9,dock9,sky9,bus9,case9,drives9,base9))]:
    v9=s.view_layers.new(title9)
    for c9 in omit9:v9.layer_collection.children[c9.name].exclude=True
    v9.use=False
for screen9 in bpy.data.screens:
    for area9 in screen9.areas:
        if area9.type=='VIEW_3D':
            v9=area9.spaces.active
            v9.overlay.show_overlays=False
            v9.shading.type='SOLID';v9.shading.color_type='MATERIAL'
            v9.clip_end=20000
            rv9=v9.region_3d
            rv9.view_perspective='ORTHO';rv9.view_distance=325.
            rv9.view_location=(0.,0.,0.)
            rv9.view_rotation=orient((27,-101,36),(0,0,0))
s.timeline_markers.new('Inspection   /   open',frame=1513)
s.timeline_markers.new('Inspection   /   closed',frame=N)
bpy.data.orphans_purge(do_recursive=True)
for im9 in bpy.data.images:
    if im9.source=='FILE':
        if not im9.packed_file:im9.pack()
        assert im9.packed_file
        name9='//Textures/'+Path(im9.filepath).name
        im9.filepath_raw=name9
        for r9 in im9.packed_files:r9.filepath=name9
assert len([x for x in s.objects if x.get('ID')])==179
bpy.data.texts.new('Decks.json').write(json.dumps(SHEET,ensure_ascii=False,indent=2))
(out9/'Decks.json').write_text(json.dumps(SHEET,ensure_ascii=False,indent=2),encoding='utf8')
YARD10.save(out9/'Services.json')
(out9/'Propulsion.json').write_text(json.dumps(drive10.data(),ensure_ascii=False,indent=2),encoding='utf8')
for data9 in ('Services.json','Propulsion.json'):
    bpy.data.texts.new(data9).write((out9/data9).read_text(encoding='utf8'))
bpy.data.texts.new('Read me • 使用指南').write(
    'ASTERIA   /   PARALLAX\n\n第 1513 帧为合壳前，第 2160 帧为总装状态。\n'
    '切换右上角视图层。02 去外壳，03 机电系统，04 分层舱室。\n'
    '03 内按 07 Services 子集合隔离管路。对象的 Address 对应 Services.json 的编号。\n'
    '推进器的 Socket 对应 Propulsion.json。+X 指向舰艏，+Y 右舷，+Z 上方。单位为米。\n\n'
    'Frame 1513 open, 2160 complete. Choose view layer 02 for a cutaway, 03 for circuits, 04 for decks.\n'
    'Match Address to Services.json and Socket to Propulsion.json. Metres, +X forward, +Y starboard, +Z up.\n'
    'Use the Outliner to isolate a circuit under 07 or a level under 02. The camera is keyed at 60 Hz.')
bpy.context.preferences.filepaths.save_version=0
for wm in bpy.data.window_managers:
    for win in wm.windows:
        for area in win.screen.areas:
            for space in area.spaces:
                if space.type=='FILE_BROWSER' and space.params:
                    space.params.directory=b'//'
bpy.ops.wm.save_as_mainfile(filepath=str(out9/'Asteria-Assembly.blend'),compress=True,relative_remap=False)
print('PACKED',len(s.objects),len(cache9),len(bpy.data.images),flush=True)
