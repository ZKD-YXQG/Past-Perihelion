"""Import all game audio. Run using ImportStage.ps1 in editor authoring mode."""
from pathlib import Path
import os, hashlib, json, wave
import unreal as u

src=Path(__file__).resolve().parents[1]/'Art/Prism/Provenance.py'
exec(compile(src.read_bytes(),str(src),'exec'))
root=Path(os.environ['PP_AUDIO_EDIT'])
index=json.loads((root/'index.json').read_text(encoding='utf-8'))
assert len(index)==89 and sum(v['loop'] for v in index.values())==21
assert {f.stem for f in root.glob('*.wav')}==set(index)
expected={f.stem for f in (src.parents[2]/'Content/Acoustics').glob('*.uasset')}
assert expected==set(index)
# Verify every recording before replacing any existing asset.
for name,spec in index.items():
    file=root/(name+'.wav')
    assert hashlib.sha256(file.read_bytes()).hexdigest()==spec['sha256'],name
    with wave.open(str(file)) as reader:
        assert reader.getframerate()==48000 and reader.getsampwidth()==2
        assert reader.getnchannels()==spec['channels'] and reader.getnframes()==spec['samples']
for name,spec in index.items():
    file=root/(name+'.wav')
    task=u.AssetImportTask()
    for key,value in dict(filename=str(file),destination_path='/Game/Acoustics',automated=True,
                          replace_existing=True,replace_existing_settings=True,save=False).items():
        task.set_editor_property(key,value)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    replacement=task.get_objects()
    assert len(replacement)==1 and replacement[0].get_name()==name,name
    obj=replacement[0]
    song=name.startswith(('P7_Music','BT_'))
    obj.set_editor_property('looping',spec['loop'])
    obj.set_editor_property('compression_quality',96 if song else 89)
    assert abs(obj.get_editor_property('duration')-spec['samples']/48000.)<.001,name
    assert obj.get_editor_property('looping')==spec['loop'],name
    set_portable_source(obj,file)
    assert u.EditorAssetLibrary.save_loaded_asset(obj,False)
    u.log('PRISM_SOUND '+name+' '+str(obj.get_editor_property('duration'))+' '+str(spec['channels']))
u.log('PRISM_AUDIO_REPLACED 89 WAVES 21 LOOPS')
