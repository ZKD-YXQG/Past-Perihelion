"""The tablet lighting pass lives in its own asset. No changes to desktop snow."""
from pathlib import Path
import unreal as u
here=Path(__file__).resolve().parent
ref=here.parent/'RiftMaterials.py'
exec(compile(ref.read_text('utf-8-sig').split("create('M_RiftSky'")[0],str(ref),'exec'))
folder='/Game/Prism/'
def build(near):
    global folder
    folder='/Game/Prism/'
    create('M_SurveyIce' if near else 'M_SurveyFar',False)
    m.set_editor_property('two_sided',False)
    uv=node('TextureCoordinate')
    field=shader(source('SurveyWind'),dict(Grid=uv))
    field.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT2)
    def scaled(x,y):
        return mul(field,node('Constant2Vector',r=x,g=y))
    coarse=scaled(.038,.029)
    medium=scaled(.21,.169)
    folder='/Game/FirstLight/'
    params=dict(GridUV=uv,NormalWS=node('PixelNormalWS'),Climate=node('VertexColor'),
        KeyVector=rgb('KeyVector',(.641,-.421,.41)),Daylight=scalar('Daylight',.386),
        Storm=scalar('Storm',.14),Powder=tex('snow_03_Diffuse',medium),
        Bank=tex('snow_03_Diffuse',coarse))
    if near:
        params.update(Viewer=node('CameraVectorWS'),Stone=tex('Basalt',medium),
                      Bump=(tex('snow_03_nor_dx',field,'NORMAL'),'RGB'))
        for key in ('FootA','FootB','FootC'):
            params[key]=rgb(key,(3000.,3000.,1.))
    else:
        params['Fissure']=node('TextureCoordinate',coordinate_index=1)
    prop(shader(source('SurveyIce' if near else 'SurveyFar'),params),'EMISSIVE_COLOR')
    save()
build(True)
build(False)
u.log('PRISM_SURVEY_ICE_OK')
