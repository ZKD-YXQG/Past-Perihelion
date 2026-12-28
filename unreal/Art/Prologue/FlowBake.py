"""Standalone Blender 5.1 cache writer, no add-on required.
BuildFlow.ps1 compiles Flow.cpp into Saved/Kepler. Renderers never load the
kernel. A change to the contact trajectory invalidates the snow solve.
"""
from pathlib import Path
import argparse,sys,os,time,hashlib,json,ctypes
import numpy as np
import openvdb as vdb
here=Path(__file__).resolve().parent
root=here.parents[1]
sys.path.insert(0,str(here))
from Descent import GROUND_CUT, forward_speed
from ContactTrace import ground,digest
p=argparse.ArgumentParser()
p.add_argument('kind',choices=['air','snow'])
p.add_argument('out',type=Path)
p.add_argument('--frames',default='all')
p.add_argument('--threads',type=int,default=4)
p.add_argument('--kernel',type=Path,default=root/'Saved/Kepler/Flow.dll')
a=p.parse_args(sys.argv[sys.argv.index('--')+1:])
target=a.out.resolve()/a.kind
target.mkdir(parents=True,exist_ok=True)
snow=a.kind=='snow'
library=ctypes.CDLL(str(a.kernel.resolve()))
I=ctypes.c_int;F=ctypes.c_float
Arr=np.ctypeslib.ndpointer(dtype='float32',flags='C_CONTIGUOUS')
library.init.argtypes=[I,I,I,F,F,F,F,I];library.init.restype=None
library.interface8.argtypes=[F,Arr];library.interface8.restype=None
library.advance8.argtypes=[I,F,Arr,Arr,Arr];library.advance8.restype=I
library.shelf8.argtypes=[Arr];library.shelf8.restype=None

if snow:
    n=600
    origin=(-184.,-173.,-21.)
    voxel=1.47;size=(357,244,132)
    situation=json.loads((root/'Saved/Reel/KeplerContact.json').read_text('utf8'))
    if digest()!=situation['hash']:raise ValueError('Regenerate ContactTrace.py first')
    contacts=np.array(situation['surface'])
else:
    n=720
    origin=(-369.,-151.,-121.)
    voxel=1.68;size=(384,181,158)
key=hashlib.sha256((here/'Flow.cpp').read_bytes()+Path(__file__).read_bytes()+(digest().encode() if snow else b'bow')).hexdigest()
header={'key':key,'origin':origin,'voxel':voxel,'dimensions':size,'fps':60,'count':n}
manifest=target/'volume.json'
if manifest.exists():
    if json.loads(manifest.read_text('utf8'))['key']!=key:raise ValueError('Cache lineage differs, bake to a fresh folder')
else:manifest.write_text(json.dumps(header,indent=2)+'\n',encoding='utf8')
library.init(*size,voxel,*origin,a.threads)
density=np.zeros(size,'f')
if snow:
    u=np.arange(size[0],dtype='f')*voxel+origin[0]
    v=np.arange(size[1],dtype='f')*voxel+origin[1]
    library.shelf8(np.ascontiguousarray(ground(u[:,None],v[None,:]),'f'))
    silt=np.zeros_like(density)
def emit(name,src):
    grid=vdb.FloatGrid();grid.name=name
    grid.copyFromArray(src)
    grid.gridClass=vdb.GridClass.FOG_VOLUME
    grid.transform=vdb.createLinearTransform(voxelSize=voxel)
    grid.saveFloatAsHalf=True
    return grid

choices=set(range(1,n+1)) if a.frames=='all' else set(map(int,a.frames.split(',')))
assert 1<=min(choices)<=max(choices)<=n
start=time.perf_counter()
def filename(f):return target/('flow.%04d.vdb'%f)
for frame in range(1,max(choices)+1):
    t=(frame-1)/60.
    path=filename(frame)
    save=frame in choices and not path.is_file()
    if snow:
        row=[np.interp(t,contacts[:,0],channel) for channel in contacts[:,1:].T]
        launch=np.array([*row[:6],forward_speed(t-GROUND_CUT),row[-1]],'f')
        count=library.advance8(frame,t-GROUND_CUT,density,silt,launch)
        assert count>=0
    elif save:library.interface8(t,density)
    if save:
        grids=[emit('density',density)]
        if snow:grids.append(emit('temperature',silt))
        tmp=path.with_suffix('.partial.vdb')
        vdb.write(str(tmp),grids=grids,metadata={'simulation':'Asteria / '+a.kind,'frame':frame})
        # Reject corrupt and stale frames before making them visible to Cycles.
        check=vdb.read(str(tmp),'density')
        assert check.activeVoxelCount()==grids[0].activeVoxelCount()
        os.replace(tmp,path)
        if frame%20==0 or a.frames!='all' or frame==1:
            print('FLOW',a.kind,frame,'particles',count if snow else 0,'voxels',check.activeVoxelCount(),'range',round(float(density.max()),3),
                  'MiB',round(path.stat().st_size/1048576,3),'wall',round(time.perf_counter()-start,1),flush=True)
        del grids,check
    if (target/'PAUSE').exists():break
else:
    assert all(filename(f).is_file() for f in choices)
    print('BATCH_READY',a.kind,len(choices),round(time.perf_counter()-start,1),flush=True)
