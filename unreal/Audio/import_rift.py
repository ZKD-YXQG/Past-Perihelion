import unreal as ue
from pathlib import Path
root=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))/'Audio/Rift'
for src in sorted(root.glob('*.wav')):
    job=ue.AssetImportTask()
    for k,v in dict(filename=str(src),destination_path='/Game/Acoustics',automated=True,replace_existing=True,save=False).items():
        job.set_editor_property(k,v)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([job])
    wave=job.get_objects()[0]
    wave.set_editor_property('looping',src.stem in ['Leak','Fan','Induction','Aeolian','KeelResonance'])
    wave.set_editor_property('compression_quality',85)
    assert ue.EditorAssetLibrary.save_loaded_asset(wave,False)
    ue.log('RIFT_AUDIO '+src.stem)
