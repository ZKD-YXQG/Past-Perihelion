"""Instrumentation for the dry checks. Uses only authored mesh coordinates."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import unreal as u
here=Path(__file__).resolve().parent
src=here.parent/'RiftMaterials.py'
exec(compile(src.read_text('utf-8-sig').split("create('M_RiftSky'")[0],str(src),'exec'))
folder='/Game/Prism/'
for key in ('Shell','Core','Field'):
    trans=key!='Core'
    create('M_Relay'+key,False,trans)
    m.set_editor_property('two_sided',key!='Shell')
    data=dict(PosWS=node('WorldPosition'),Nrm=node('PixelNormalWS'),
              Sight=node('CameraVectorWS'),PortOrigin=rgb('PortOrigin',(0,0,0)),
              Ink=rgb('Ink',(.257,.78,1.)),Gain=scalar('Gain',1.),Mark=scalar('Mark',0.),
              PulseTime=scalar('PulseTime',0.),Sweep=scalar('Sweep',0.))
    fx=shader((here/('Relay'+key+'.ush')).read_text('utf-8-sig'),data,True)
    prop(mask(fx),'EMISSIVE_COLOR')
    if trans:prop(mask(fx,False),'OPACITY')
    save()
u.log('RELAY_MATERIALS_OK')
