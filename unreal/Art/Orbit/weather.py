"""Bake a periodic weather data field. R ammonia cloud depth, G upper wisps, B vortices."""
import numpy as np
from scipy.ndimage import map_coordinates
from PIL import Image
from pathlib import Path
R=np.random.default_rng(122904)
H,W=2048,4096
def lattice(w,h):
 return R.standard_normal((h,w)).astype('f')
coarse=[lattice(12*2**i,8*2**i) for i in range(8)]
fine=[lattice(13*2**i,14*2**i) for i in range(7)]
storms=[(.436,.564,.046,.042,1),(.476,.394,.022,.025,-1),(.35,.594,.014,.024,1),(.598,.435,.025,.038,-1),(.532,.66,.019,.024,1),(.555,.32,.015,.025,-1)]
for j in range(23):
 storms.append((R.random(),R.uniform(.19,.82),R.uniform(.009,.026),R.uniform(.011,.027),(-1)**j))
def field(m,x,y):
 h,w=m.shape
 return map_coordinates(m,[y*h,x*w],mode='grid-wrap',order=1)
def smooth(z):
 a=np.clip(z,0,1)
 return a*a*(3-2*a)
pic=np.empty((H,W,3),dtype='uint8')
p=2*np.pi
for start in range(0,H,128):
 y,x=np.mgrid[start:start+128,0:W].astype('f')
 x=(x+.5)/W;y=(y+.5)/H
 v=y+.008*np.sin(3*p*x+49*y)+.0025*np.cos(11*p*x-73*y)
 u=x+.024*np.sin(v*p*11)+.008*np.cos(20*p*v)
 v+=.006*field(coarse[1],u,v)+.0017*field(coarse[3],u,v*1.5)
 spot=np.zeros_like(u)
 for cx,cy,rx,ry,spin in storms:
  if abs(cy-(start+64)/H)>ry*2+.04:continue
  dx=((x-cx+.5)%1-.5)/rx;dy=(y-cy)/ry
  d=dx*dx+dy*dy
  twist=spin*6.6*np.exp(-1.15*d)
  cs=np.cos(twist);sn=np.sin(twist)
  u+=rx*((cs-1)*dx-sn*dy)
  v+=ry*(sn*dx+(cs-1)*dy)
  spot=spot+.96*np.exp(-d*4)-.36*np.exp(-32*(d-.61)**2)+.32*np.exp(-19*(d-1.13)**2)
 for i in range(2,6):
  v+=field(coarse[i],u,v)*(.007/(2**i))
  u+=field(fine[i],u,v)*(.014/(2**i))
 low=sum(field(m,u,v)*(.58**i) for i,m in enumerate(coarse))
 high=sum(field(m,u*2,v*3)*(.69**i) for i,m in enumerate(fine))
 z=v+.0021*high
 jet=.21*np.sin(11*p*z+1.2*np.sin(5*p*z))+.13*np.sin(22*p*z)+.062*np.sin(49*p*z+low)+.038*np.sin(116*p*z)
 depth=.50+jet+.105*low+.062*high+.045*spot
 pic[start:start+128]=np.uint8(255*np.clip(np.stack((depth,.5+.195*high,.35+.56*spot),axis=-1),0,1))
Image.fromarray(pic).save(Path(__file__).with_name('T_JovianField.png'),compress_level=2)
