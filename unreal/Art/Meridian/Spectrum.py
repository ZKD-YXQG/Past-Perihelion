"""Two tileable slope fields for the littoral swell, 64 m and 9 m.
Four signed gradients in a linear RGBA texture, evaluated in opposing wind
directions at runtime. This is only surface relief. Tide height is shared
with the hull physics in MeridianMotion.cpp.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import numpy as np
from scipy.fft import fftfreq,fft2,ifft2
rng=np.random.default_rng(830)
n=1024
def gradients(length,bearing,rate,capillary):
    x,y=np.meshgrid(fftfreq(n,length/n)*np.pi*2,fftfreq(n,length/n)*np.pi*2)
    k=np.sqrt(x*x+y*y)
    k[0,0]=1.
    phase=rng.normal(0.,1.,(n,n)).astype('f')
    L=rate*rate/9.81
    dot=(np.cos(bearing)*x+np.sin(bearing)*y)/k
    p=np.exp(-1./(k*L)**2)*(.12+dot**4)*np.exp(-(k*capillary)**2)/k**4
    p[0,0]=0
    heights=fft2(phase)*np.sqrt(p)
    gx,gy=(ifft2(1j*axis*heights).real for axis in (x,y))
    norm=max(gx.std(),gy.std())*3.42
    return [gx/norm,gy/norm]
if __name__=='__main__':
    path=Path(__file__).resolve().parents[2]/'Saved/MeridianIn/T_M11_Swell.tga'
    path.parent.mkdir(parents=True,exist_ok=True)
    a,b=gradients(64.,.78,12.,.19)
    c,d=gradients(9.,1.82,6.,.0235)
    data=np.rint(127.5+127.5*np.clip(np.stack((c,b,a,d),axis=2),-1,1)).astype('u1')
    with path.open('wb') as f:
        import struct
        f.write(struct.pack('<BBB5s4sHHBB',0,0,2,bytes(5),bytes(4),n,n,32,40))
        f.write(data.tobytes())
    print('SWELL',n,n,[int(round(g.std())) for g in data.transpose((2,0,1))])
