"""Import edited effects and mix stems in the isolated UE authoring commandlet."""
from pathlib import Path
import os
import unreal as u
src=Path(__file__).resolve().parents[1]/'Art/Prism/Provenance.py'
exec(compile(src.read_bytes(),str(src),'exec'))
root=Path(os.environ['PP_MIX'])
loop={'P7_Outside','P7_Mind','P7_Drive','P7_Load'}
songs={p.stem for p in root.glob('P7_Music*.wav')}
sources=sorted(root.glob('P7_*.wav'))
assert len(sources)>=25 and len(songs)==7
for file in sources:
    task=u.AssetImportTask()
    for key,value in dict(filename=str(file),destination_path='/Game/Acoustics',automated=True,
                          replace_existing=True,replace_existing_settings=True,save=False).items():
        task.set_editor_property(key,value)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    obj=task.get_objects()[0];assert obj.get_name()==file.stem
    obj.set_editor_property('looping',file.stem in loop or file.stem in songs)
    obj.set_editor_property('compression_quality',96 if file.stem in songs else 88)
    set_portable_source(obj,file)
    assert u.EditorAssetLibrary.save_loaded_asset(obj,False)
    u.log('PRISM_SOUND '+file.stem+' '+str(obj.get_editor_property('duration')))
u.log('PRISM_AUDIO_OK')
