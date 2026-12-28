"""Rasterize the impact solution into a terrain material, in metres.

Run after Salvage.py. The same 165 shear meshes feed both cameras in Blender.
The relief and shadows in this field follow Unreal's own render grid, even at
a low robot camera. No elevated ribbons or collision surfaces are required.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import cv2
import numpy as np

root = Path(__file__).resolve().parents[2]
bed = root / 'Saved/Kepler/Bed'
dtype = [('slot','<u4'), ('xyz','<f4',(3,3))]
ox, oy = -108., -126.
W, H = 4096, 2048
px = 352./W  # 8.59375 cm, square pixels
channels = np.zeros((H,W,3), np.float32)

def smooth(x):
    s = np.clip(x,0.,1.)
    return s*s*(3.-2.*s)

def project(p):
    return (p[..., :2]-[ox,oy])/px-.5

def fractures():
    src = np.fromfile(bed/'SiteShear.meshbin',dtype=dtype).reshape(-1,10)
    assert len(src)>920
    assert np.all(src['slot']==[5,5,11,11,6,6,11,11,5,5])
    pts = src['xyz'][:,:,:,0:2]*.01
    rng = np.random.default_rng(884)
    for f in pts:
        # The two triangles in the blue band delimit the actual lips.
        a,b = .5*(f[4,2]+f[5,0]), .5*(f[4,1]+f[4,0])
        r0,r1 = .5*np.linalg.norm(f[4,2]-f[5,0]), .5*np.linalg.norm(f[4,1]-f[4,0])
        margin = 2.7*max(r0,r1)+.5
        i,j = np.floor(project(np.minimum(a,b)-margin)).astype(int)
        m,n = np.ceil(project(np.maximum(a,b)+margin)).astype(int)
        assert 0<i<m<W and 0<j<n<H
        yy,xx = np.mgrid[j:n,i:m].astype('f')
        xx = (xx+.5)*px+ox
        yy = (yy+.5)*px+oy
        vx,vy = b-a
        v = (xx-a[0])*vx+(yy-a[1])*vy
        u = np.clip(v/(vx*vx+vy*vy),0.,1.)
        s,t = xx-a[0]-u*vx,yy-a[1]-u*vy
        dist = np.sqrt(s*s+t*t)
        # A packed drift bridges the survival lock. Only the fine hairline
        # survives directly under the feet of a newly awakened crewmember.
        across = np.hypot(xx-12.21,yy+20.4)
        drift = smooth((across-2.25)/5.3)
        phase = .37*np.sin(3.1*xx+.7*yy)+.24*np.sin(8.9*yy-3.2*xx)
        phase += .16*np.sin(17.8*xx-9.4*yy)+.22*rng.uniform(-1,1,xx.shape)
        width = np.maximum(.063, (r0+u*(r1-r0))*(1.+.127*phase)*(.14+.86*drift))
        # Pack a soft throat, fractured rim and the darker trough beneath.
        base = 1.-smooth((dist-.24*width)/(width*.57+px*.68))
        rim = 1.-smooth((abs(dist-1.10*width)-.025*width)/(.371*width+px))
        transverse = np.clip((vx*t-vy*s)/1.94,-1.,1.)
        granular = np.clip(.708+.32*phase+.21*transverse,.13,1.)
        crest = rim*granular*drift
        trough = (1.-smooth(dist/(width*1.95+px)))*(.37+.12*phase)
        out = channels[j:n,i:m]
        out[...,0] = np.maximum(out[...,0],base*(.28+.72*drift))
        out[...,1] = np.maximum(out[...,1],crest)
        out[...,2] = np.maximum(out[...,2],trough)
    return len(src)

def blocks():
    parts = np.fromfile(root/'Content/Geometry/SiteIcefall.meshbin',dtype=dtype)
    assert 35000 < len(parts) < 50000, 'separate the shear first in Salvage.py'
    points = parts['xyz']*.01
    contact = np.zeros((H,W),np.uint8)
    # Grounding for solid slabs. Every triangle stays in the original wreck
    # pose. The diffuse penumbra is centred on its contact patch.
    xy = np.rint(project(points)).astype(np.int32)
    mask = (points[:,:,2].max(1)>-.30)&(points[:,:,2].min(1)<1.47)
    for q in xy[mask]:
        if q[:,1].min()>=H:continue
        cv2.fillConvexPoly(contact,q,255,lineType=cv2.LINE_8)
    root_shadow = cv2.GaussianBlur(contact,(0,0),3.67).astype('f')/255.
    spread = cv2.GaussianBlur(contact,(0,0),12.11).astype('f')/255.
    shade = np.maximum(channels[:,:,2], .68*root_shadow+.32*spread)
    def edge(n):
        u=np.arange(n,dtype='f')
        return smooth(np.minimum(u,n-1-u)/35.)
    channels[:,:,2] = shade*edge(H)[:,None]*edge(W)[None,:]
    return len(parts)

def rifts(path):
    """A coverage texture at 18.75 cm per sample, independent of terrain LOD.

    The centre lines are the same primary faults as APPShip::Rift in
    PPSurface.cpp. Do not interpolate a signed offset across a change of
    nearest segment. The false zero crossing looked like vertical spikes.
    """
    x = ((np.arange(W,dtype='f')+.5)*768./W - 384.)[None,:]
    zig = 1.23*np.sin(x*.47)+.39*np.sin(x*1.9)+.14*np.sin(x*7.1)
    # Centre Y, X origin and half extent. Last fault spans the south rim.
    traces = ((-41.30-.23*x-zig,28.2,52.2), (-122.20-.29*x+zig,-92.7,77.),
              (-189.40+.53*x-zig,125.5,72.),(-260.40-.23*x-2.*zig,0.,355.))
    output = np.zeros((H,W,3),dtype='u1')
    for start in range(0,H,128):
        y = ((np.arange(start,start+128,dtype='f')+.5)*384./H - 363.)[:,None]
        band = np.zeros((128,W,3),dtype='f')
        for k,(centre,at,length) in enumerate(traces):
            q = x-at
            across = y-centre
            phase = np.sin(.31*q+k*2)+.51*np.sin(.757*q+.401*zig)+.38*np.sin(.126*q+2.*k)
            cover = 1.-smooth((np.abs(q)-length+10.)/10.)
            width = .95 + .257*phase + .197*np.sin(.97*q+k)
            width *= .66+.34*cover
            distance = np.abs(across)
            mask = 1.-smooth((distance-.20*width)/(1.085*width+.097))
            rim = 1.-smooth(np.abs(across-1.14*width)/(.61+.15*width))
            branch = 1.-smooth(np.abs(across+1.97*width+.519*phase)/.478)
            branch *= smooth(.52+.49*phase)
            band[...,0] = np.maximum(band[...,0],mask*cover)
            band[...,1] = np.maximum(band[...,1],rim*cover)
            band[...,2] = np.maximum(band[...,2],branch*cover)
        output[start:start+128] = np.rint(band*255.).astype('u1')
    assert not output[[0,-1]].any() and not output[:,[0,-1]].any()
    # Every clear centre line must be continuous, including the low-density
    # southern edge on either side of the geothermal well.
    for centre,at,length in traces:
        i = np.flatnonzero(np.abs(x[0]-at)<length-11.)
        j = np.floor((centre[0,i]+363.)*H/384.).astype(int)
        assert np.all(output[j,i,0]>=192)
    assert cv2.imwrite(str(path),output[:,:,::-1],[cv2.IMWRITE_PNG_COMPRESSION,6])
    assert np.array_equal(cv2.imread(str(path))[:,:,::-1],output)
    print('KEPLER_FISSURES_OK',len(traces),'continuous faults',path.name)

if __name__=='__main__':
    count = fractures()
    solids = blocks()
    # R, G, B are linear fields, not sRGB. Empty borders are clamped by UE.
    data = np.round(np.clip(channels,0.,1.)*255.).astype('u1')
    assert not data[[0,-1]].any() and not data[:,[0,-1]].any()
    assert all(np.count_nonzero(c>64)>14000 for c in np.moveaxis(data,2,0))
    out = root/'Saved/PrismIn/Footing/T_P7_Shear.png'
    out.parent.mkdir(parents=True,exist_ok=True)
    rifts(out.with_name('T_P7_Rifts.png'))
    assert cv2.imwrite(str(out),data[:,:,::-1],[cv2.IMWRITE_PNG_COMPRESSION,6])
    assert np.array_equal(cv2.imread(str(out))[:,:,::-1],data)
    print('KEPLER_BED_OK',count,'cross sections,',solids,'solid faces,',out.name,
          *[np.count_nonzero(c>64) for c in np.moveaxis(data,2,0)])
