"""Periodic 3-D density and erosion fields for UE and the optical render.
128 trilinear sections, 2-pixel gutters for each tiled slice. No photo inputs.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates
from scipy.fft import rfftn, irfftn, rfftfreq, fftfreq
import struct
N=128
def fields():
    rng=np.random.default_rng(124912)
    dims=(N,N,N)
    f=fftfreq(N)*N
    e=rfftfreq(N)*N
    k=np.sqrt(f[:,None,None]**2+f[None,:,None]**2+e**2).astype('f')
    def band(freq, fall=3.4):
        amp=np.power(.013+(k/freq)**4,-fall*.125)
        amp[k<freq*.64]=0
        wave=irfftn(rfftn(rng.standard_normal(dims,dtype=np.float32))*amp)
        return wave/wave.std()
    def cell(n):
        pt=rng.uniform(.07,.93,(3,n,n,n)).astype('f')
        a=np.arange(N)*n/N
        g=np.stack(np.broadcast_arrays(a[:,None,None],a[None,:,None],a)).astype('f')
        key=g.astype('int32')
        best=np.full(dims,123,'f')
        for i in np.ndindex(3,3,3):
            shift=(np.array(i,dtype='i')-1)[:,None,None,None]
            cell=key+shift
            pos=pt[:,cell[0]%n,cell[1]%n,cell[2]%n]+cell
            best=np.minimum(best,((pos-g)**2).sum(axis=0))
        return 1.-np.sqrt(np.clip(best,.0,1.)).astype('f')
    field=np.indices(dims,dtype='f')
    # Wind shear rolls the tops over while lifting the large cellular masses.
    for i in range(3):field[i]+=band(2.6,4.76)*2.1+band(9.,4.7)*.83
    field[1]+=np.sin(field[0]*(np.pi*2/N))*4.7
    def drift(v):return map_coordinates(v,field,mode='grid-wrap',order=1)
    large=drift(band(2.9,4.37))
    medium=drift(cell(9))
    fine=drift(cell(21))
    detail=band(13,3.21)
    mix=.497+.184*large+.389*(medium-.55)+.237*(fine-.54)+.043*detail
    curl=band(6.,4.1)
    texture=np.stack([mix,.442*fine+.54*medium+.078*detail,.514+.195*curl,.477+.186*band(4,3.68)],-1)
    data=np.pad(texture[:,2:-2,2:-2,:],((0,0),(2,2),(2,2),(0,0)),mode='wrap')
    # Keep the x/y boundaries periodic including a linear-interpolation gutter.
    a=np.mod(np.arange(-2,126)*N/124.,N).astype('f')
    scale=np.stack(np.broadcast_arrays(np.arange(N,dtype='f')[:,None,None],a[None,:,None],a))
    for i in range(4):data[...,i]=map_coordinates(texture[...,i],scale,mode='grid-wrap',order=1)
    return np.rint(np.clip(data,0,1)*255.).astype('uint8')
if __name__=='__main__':
    data=fields()
    atlas=data.reshape(8,16,N,N,4).transpose(0,2,1,3,4).reshape(N*8,N*16,4)
    path=Path(__file__).resolve().parents[2]/'Saved'/'ZenithIn'/'T_Z12_Air.tga'
    path.parent.mkdir(exist_ok=True,parents=True)
    path.write_bytes(struct.pack('<BBB5s4sHHBB',0,0,2,bytes(5),bytes(4),N*16,N*8,32,40)+atlas[:,:,[2,1,0,3]].tobytes())
    print('AEROSOL_DENSITY',atlas.shape,np.percentile(data[...,0],[6,30,55,90,99]))
