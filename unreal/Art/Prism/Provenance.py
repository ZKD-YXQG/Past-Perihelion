"""Keep only a project-relative source in the public editor asset.
The Interchange node graph can contain the workstation's absolute filename.
The import recipe is in this repository instead of in the editor graph."""
from pathlib import Path
import unreal as unreal7

def set_portable_source(asset,filename):
    project=Path(unreal7.Paths.convert_relative_path_to_full(unreal7.Paths.project_dir())).resolve()
    file=Path(filename).resolve()
    assert file.is_relative_to(project/'Saved') and file.is_file(),file.name
    if isinstance(asset,unreal7.Texture2D):
        assert unreal7.PrismSourceTools.use_portable_import(asset,file.as_posix())
    current=asset.get_editor_property('asset_import_data')
    assert current is not None
    if not isinstance(asset,unreal7.Texture2D):
        current.scripted_add_filename(file.as_posix(),0,'')
    assert len(current.extract_filenames())==1
    registered=Path(current.get_first_filename()).resolve()
    assert registered.name==file.name,registered.name
    asset.modify()
