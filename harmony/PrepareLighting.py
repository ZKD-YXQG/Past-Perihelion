"""Unreal Python commandlet for a separate, content-only Harmony material project."""
import unreal as u
from pathlib import Path
lib=u.MaterialEditingLibrary
folder='/Game/FirstLight/'
if Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).name!='ArtRoom':
    raise RuntimeError('Run in the ArtRoom copy only')
src=(Path(__file__).resolve().parent/'Native/Indirect.ush').read_text('utf-8-sig')
for name in ('MF_Alloy','MF_Hull','MF_Deck','M_RiftHull','M_Watch'):
    m=u.load_asset(folder+name)
    if not m:raise RuntimeError(name)
    base=lib.get_material_property_input_node(m,u.MaterialProperty.MP_BASE_COLOR)
    prior=lib.get_material_property_input_node(m,u.MaterialProperty.MP_EMISSIVE_COLOR)
    if not base:raise RuntimeError('missing albedo '+name)
    nodes=dict(World=lib.create_material_expression(m,u.MaterialExpressionWorldPosition,-820,-1420),
               ViewOrigin=lib.create_material_expression(m,u.MaterialExpressionCameraPositionWS,-820,-1270),
               Normal=lib.create_material_expression(m,u.MaterialExpressionPixelNormalWS,-820,-1140),
               Eye=lib.create_material_expression(m,u.MaterialExpressionCameraVectorWS,-820,-1010),
               SurfaceColor=base)
    inputs=[]
    for k in nodes:
        ref=u.CustomInput()
        ref.set_editor_property('input_name',k);inputs.append(ref)
    custom=lib.create_material_expression(m,u.MaterialExpressionCustom,-405,-1160)
    custom.set_editor_property('inputs',inputs)
    custom.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property('description','Cabin / bounced light')
    custom.set_editor_property('code',src)
    for k,v in nodes.items():assert lib.connect_material_expressions(v,'',custom,k),k
    output=custom
    if prior:
        output=lib.create_material_expression(m,u.MaterialExpressionAdd,-167,-630)
        assert lib.connect_material_expressions(prior,'',output,'A')
        assert lib.connect_material_expressions(custom,'',output,'B')
    assert lib.connect_material_property(output,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(m)
    assert u.EditorAssetLibrary.save_loaded_asset(m,False)
    u.log('PP_EMERGENCY_OK '+name)
