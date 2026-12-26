"""UE editor commandlet. Run after EquatorPlay.py."""
from pathlib import Path
import unreal as ue
base=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
items=sorted((base/'Audio/Snow').glob('*.wav'))
assert len(items)==21
for src in items:
    task=ue.AssetImportTask()
    for key,value in dict(filename=str(src),destination_path='/Game/Acoustics',
                         automated=True,replace_existing=True,replace_existing_settings=True,save=False).items():
        task.set_editor_property(key,value)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    obj=task.get_objects()[0]
    assert obj.get_name()==src.stem
    obj.set_editor_property('looping',src.stem in ('Drive','BT_Cabin','BT_Hush'))
    obj.set_editor_property('compression_quality',96 if src.stem.startswith('BT_') else 88)
    assert ue.EditorAssetLibrary.save_loaded_asset(obj,False)
    ue.log('SNOW_PRINT '+src.stem+' '+str(obj.get_editor_property('duration')))
