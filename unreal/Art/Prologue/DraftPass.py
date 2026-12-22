"""Fast, low-sample review. Included only by Camera.py in explicit draft mode.
The parent supplies a new directory per revision. No full-rate source is overwritten.
"""
hop=int(selection.split('=',1)[1])
if not (1<=hop<=8 and fps==60 and width==1280 and 'PP_FRAME_ROOT' in os.environ):
    raise ValueError("Invalid screening options")
first,last=1,N
s.render.use_compositing=shot in ('fall','plough','hush','nova')
if shot in ('fall','plough','hush'):
    tree=s.compositing_node_group
    for node in list(tree.nodes):
        if node.bl_idname in ('CompositorNodeDenoise','CompositorNodeGlare'):
            source=node.inputs[0].links[0].from_socket
            sink=node.outputs[0].links[0].to_socket
            tree.links.new(source,sink)
            tree.nodes.remove(node)

if shot in ('fall','plough','hush'):
    # Preserve the mist composition, but budget the ray march for the review raster.
    s.cycles.volume_max_steps=10
    s.cycles.volume_step_rate=6.0
s.render.use_motion_blur=False
s.cycles.max_bounces=3
s.cycles.diffuse_bounces=1
s.cycles.glossy_bounces=2
s.cycles.transmission_bounces=3
s.render.image_settings.quality=94
s.frame_start=first
s.frame_end=min(last,N)
s.frame_step=hop
s.render.filepath=str(frames/shot/'####.jpg')
(frames/shot).mkdir(exist_ok=True,parents=True)
s.render.use_overwrite=False
s.render.use_placeholder=False
s.render.use_file_extension=True
if first<=s.frame_end:bpy.ops.render.render(animation=True)
if last>=N and not (frames/shot/f'{N:04}.jpg').exists():
    s.frame_set(N)
    s.render.filepath=str(frames/shot/f'{N:04}.jpg')
    bpy.ops.render.render(write_still=True)
print('SHOT_READY',shot,N,flush=True)
