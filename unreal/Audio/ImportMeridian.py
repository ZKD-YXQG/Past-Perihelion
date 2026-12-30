"""Import just the 0.1.1 soundtrack and new environmental loops. Run from UE Python."""
# SPDX-License-Identifier: MIT
import json,hashlib,wave
from pathlib import Path
import unreal as u
ue=Path(__file__).resolve().parents[1]
exec(compile((ue/'Art/Prism/Provenance.py').read_bytes(),'Provenance.py','exec'))
stage=ue/'Saved/MeridianSound'
index=json.loads((stage/'index.json').read_text(encoding='utf8'))
assert len(index)==19 and sum(data['loop'] for data in index.values())==11
for k,spec in index.items():
    file=stage/(k+'.wav')
    assert hashlib.sha256(file.read_bytes()).hexdigest()==spec['sha256']
    with wave.open(str(file)) as stream:
        assert stream.getnchannels()==2 and stream.getframerate()==48000 and stream.getnframes()==spec['samples']
    task=u.AssetImportTask()
    for field,value in dict(filename=str(file),destination_path='/Game/Prism/Meridian',automated=True,
            replace_existing=True,replace_existing_settings=True,save=False).items():task.set_editor_property(field,value)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    obj,=task.get_objects()
    assert obj.get_name()==k
    obj.set_editor_property('looping',spec['loop'])
    obj.set_editor_property('compression_quality',96)
    if hasattr(u,'VirtualizationMode'):
        obj.set_editor_property('virtualization_mode',u.VirtualizationMode.PLAY_WHEN_SILENT)
    assert abs(obj.get_editor_property('duration')-spec['samples']/48000.)<.001
    set_portable_source(obj,file)
    assert u.EditorAssetLibrary.save_loaded_asset(obj,False)
    u.log('MERIDIAN_SOUND '+k)
u.log('MERIDIAN_SOUND_READY 19')
