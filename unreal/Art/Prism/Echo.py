"""Author the optical-reconstruction material and its gameplay recordings."""
# SPDX-License-Identifier: MIT
import json,hashlib,wave
from pathlib import Path
import unreal as u
here=Path(__file__).resolve().parent
src=here.parent/'RiftMaterials.py'
exec(compile(src.read_text('utf-8-sig').split("create('M_RiftSky'")[0],str(src),'exec'))
exec(compile((here/'Provenance.py').read_bytes(),'Provenance.py','exec'))
folder='/Game/Prism/'
create('M_Echo',False)
m.set_editor_property('material_domain',u.MaterialDomain.MD_POST_PROCESS)
m.set_editor_property('blendable_location',u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
m.set_editor_property('is_blendable',True)
m.set_editor_property('two_sided',False)
scene=node('SceneTexture',scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
grid=node('TextureObjectParameter',parameter_name='EchoTex',
    texture=u.load_asset(folder+'T_P7_Rifts'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
values=dict(BaseRGB=mask(scene),World=node('WorldPosition'),SightLine=node('CameraVectorWS'),
    Datum=rgb('Datum',(0,0,0)),Optic=rgb('Optic',(0,0,0)),EchoTex=grid)
for name in ('Mode','GlitchTime','Instability','Startup','DirectView','ChartOnly'):
    values[name]=scalar(name,0.)
prop(shader((here/'Echo.ush').read_text('utf-8-sig'),values),'EMISSIVE_COLOR')
save()
root=here.parents[1]/'Saved/Echo/UE'
index=json.loads((root/'index.json').read_text('utf8'))
assert len(index)==11 and all(n.startswith('P9_') for n in index)
for name,info in index.items():
    f=root/(name+'.wav')
    assert info['sha256']==hashlib.sha256(f.read_bytes()).hexdigest()
    job=u.AssetImportTask()
    for k,v in dict(filename=str(f),destination_path='/Game/Prism/Signals',automated=True,
                    replace_existing=True,replace_existing_settings=True,save=False).items():
        job.set_editor_property(k,v)
    tools.import_asset_tasks([job])
    result=job.get_objects()
    assert len(result)==1 and result[0].get_name()==name
    item=result[0]
    item.set_editor_property('looping',info['loop'])
    item.set_editor_property('compression_quality',95)
    assert abs(item.get_editor_property('duration')-info['samples']/48000.)<.001
    set_portable_source(item,f)
    assert api.save_loaded_asset(item,False)
u.log('ECHO_IMPORTED optical material and 11 sounds')
