"""Native motion, 3840 wide. Each frame has its own Cycles path sample and camera pose."""
first,last=map(int,selection.split('=')[1].split(':'))
if not (1<=first<=last<=N and fps==60 and width==s.render.resolution_x==3840 and 'PP_FRAME_ROOT' in os.environ):raise ValueError('Native clip range')
sub=frames/shot;sub.mkdir(exist_ok=True,parents=True)
s.render.use_motion_blur=shot in ('crossing','vault','shield','graze','corehit','coast','bowshock','strikeice')
if s.render.use_motion_blur:s.render.motion_blur_shutter=.31 if shot!='bowshock' else .268
if shot in ('crossing','vault','stasis','flash','pulse'):
    s.cycles.adaptive_threshold=.044
    s.cycles.adaptive_min_samples=min(s.cycles.samples,6)
    s.cycles.sample_clamp_direct=12.
    s.cycles.sample_clamp_indirect=1.52
s.render.use_compositing=s.compositing_node_group is not None
if shot in ('fall','plough','hush'):
    tree=s.compositing_node_group
    for node in list(tree.nodes):
        if node.bl_idname in ('CompositorNodeDenoise','CompositorNodeGlare'):
            source=node.inputs[0].links[0].from_socket
            sink=node.outputs[0].links[0].to_socket
            tree.links.new(source,sink)
            tree.nodes.remove(node)
s.cycles.max_bounces=3
s.cycles.diffuse_bounces=1
s.cycles.glossy_bounces=2
s.cycles.transmission_bounces=3
s.cycles.volume_max_steps=32 if shot=='burn' else 23 if shot in ('bowshock','strikeice') else 10
s.cycles.volume_step_rate=3.1 if shot=='burn' else 3.6 if shot in ('bowshock','strikeice') else 6.0
s.render.image_settings.quality=98
s.frame_start=first;s.frame_end=last;s.frame_step=1
s.render.filepath=str(sub/'####.jpg')
s.render.use_overwrite=False
s.render.use_placeholder=False
s.render.use_file_extension=True
if not (frames/'PAUSE').exists():
    bpy.ops.render.render(animation=True)
print('EXPOSED',shot,first,last,flush=True)
