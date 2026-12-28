"""Bake static stratus in surveyed space and coolant in a moving local frame.
Use the Blender executable shipped with OpenVDB support, with -- <Volumes>.
"""
from pathlib import Path
import os,sys,json,hashlib,time,ctypes
import numpy as np
import openvdb as vdb
target=Path(sys.argv[sys.argv.index('--')+1]).resolve()/'weather'
target.mkdir(parents=True,exist_ok=True)
here=Path(__file__).resolve().parent
src=here.parents[1]/'Saved/Kepler/Weather.dll'
lib=ctypes.CDLL(str(src.resolve()))
I=ctypes.c_int;F=ctypes.c_float
Arr=np.ctypeslib.ndpointer(dtype='float32',flags='C_CONTIGUOUS')
lib.init.argtypes=[I,I,I,F,F,F,F,I];lib.init.restype=None
lib.clouds8.argtypes=[Arr];lib.clouds8.restype=None
lib.plume8.argtypes=[F,Arr,Arr];lib.plume8.restype=None
def emit(name,src,voxel):
    grid=vdb.FloatGrid()
    grid.name=name;grid.copyFromArray(src)
    grid.gridClass=vdb.GridClass.FOG_VOLUME
    grid.transform=vdb.createLinearTransform(voxelSize=voxel)
    grid.saveFloatAsHalf=True
    return grid
def write(file,grids,f):
    tmp=file.with_suffix('.part.vdb')
    vdb.write(str(tmp),grids=grids,metadata={'simulation':'Asteria / vent','frame':f})
    assert vdb.read(str(tmp),'density').activeVoxelCount()==grids[0].activeVoxelCount()
    os.replace(tmp,file)
shape=(279,84,84);origin=(-483.,-72.88,-72.88);dx=1.756
origin_cloud=(-4920.,-2680.,49.)
hash8=hashlib.sha256((here/'Flow.cpp').read_bytes()+(here/'Weather.cpp').read_bytes()+Path(__file__).read_bytes()).hexdigest()
info={'key':hash8,'cloud':origin_cloud,'jet':origin,'duration':1320}
manifest=target/'weather.json'
if manifest.exists():assert json.loads(manifest.read_text('utf8'))['key']==hash8
else:manifest.write_text(json.dumps(info,indent=2),encoding='utf8')
t0=time.monotonic()
if not (target/'bank.vdb').exists():
    cloud=np.zeros((312,416,74),'f');lib.init(*cloud.shape,16.,*origin_cloud,4);lib.clouds8(cloud)
    write(target/'bank.vdb',[emit('density',cloud,16.)],0)
    del cloud
rho=np.zeros(shape,'f')
color=np.zeros_like(rho)
lib.init(*shape,dx,*origin,4)
priority=[1,721,278,485,495,496,497,517,541,558,559,560,609,622,720,1078,1079,1080,1081,1082,1083,982,983,984,985,986,987,988,1320]
for f in priority+list(range(1,1321)):
    path=target/('flume.%04d.vdb'%f)
    if path.exists():continue
    lib.plume8((f-1)/60.,rho,color)
    write(path,[emit('density',rho,dx),emit('glow',color,dx)],f)
    if f%90==0:print('EXHAUST',f,round(time.monotonic()-t0,2),flush=True)
print('WEATHER_READY',len(list(target.glob('*.vdb'))),flush=True)
