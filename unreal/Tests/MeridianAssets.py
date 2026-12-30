"""Offline checks for the fleet, regional materials and cooked score sources."""
# SPDX-License-Identifier: MIT
import argparse
import hashlib
import json
import struct
from pathlib import Path
import numpy as np

UE = Path(__file__).resolve().parents[1]
ART = UE/'Art'/'Meridian'
PACKED = UE/'Content'/'Prism'
COLUMNS = np.dtype([
    ('point', '<f4', 3), ('normal', '<i2', 3), ('tint', 'u1', 4),
    ('uv', '<f2', 2), ('pbr', 'u1', 2)
])
HEAD = struct.Struct('<32s3fII')

def check(condition, message):
    if not condition:
        raise ValueError(message)

def mesh(path):
    raw = path.read_bytes()
    magic, total = struct.unpack_from('<8sI', raw)
    records = json.loads(path.with_suffix('.json').read_text('utf-8'))
    check(magic == b'MRD11A01' and total == len(records) == 108, 'Fleet roster')
    check(COLUMNS.itemsize == 28 and HEAD.size == 52, 'Game vertex layout')
    offset = 12
    sockets, boxes = {}, {}
    faces = 0
    for record in records:
        name,x,y,z,n,m = HEAD.unpack_from(raw,offset)
        name = name.split(b'\0')[0].decode('ascii')
        check(name == record['part'] and name not in sockets and record['objects'] > 0, name)
        sockets[name] = np.array((x,y,z))
        check(np.all(np.isfinite(sockets[name])) and np.allclose(sockets[name], record['hinge']), name+' pivot')
        check(3 <= n <= 600000 and n == record['vertices'], name+' vertices')
        check(0 < m <= 2400000 and m == 3*record['triangles'], name+' triangle count')
        offset += HEAD.size
        v = np.frombuffer(raw,dtype=COLUMNS,count=n,offset=offset)
        offset += n * COLUMNS.itemsize
        tri = np.frombuffer(raw,dtype='<u4',count=m,offset=offset).reshape(-1,3)
        offset += 4*m
        check(int(tri.max()) < n and np.unique(tri).size == n, name+' indices')
        positions = v['point'].astype('f8')
        check(np.all(np.isfinite(positions)) and np.all(np.isfinite(v['uv'])), name+' NaN')
        normal = np.linalg.norm(v['normal'].astype('f8')/32767.,axis=1)
        check(np.max(abs(normal-1)) < .001, name+' normals')
        a,b,c = positions[tri.T]
        area = np.linalg.norm(np.cross(b-a, c-a),axis=1)
        check(np.min(area) > 1.e-10, name+' zero triangle')
        boxes[name] = (positions.min(axis=0),positions.max(axis=0))
        faces += len(tri)
    check(offset == len(raw), 'Trailing bytes')
    for k in (0,1):
        check(np.array_equal(sockets[f'Duct{k}'], sockets[f'Fan{k}']), 'Fan spindle')
        check(abs(sockets[f'Wheel{k}'][2]+boxes[f'Wheel{k}'][0][2]) < .15,'Wheel contact')
    check(sockets['Wheel0'][1] == -sockets['Wheel1'][1] and sockets['Wheel0'][1] < 0, 'Opposed wheels')
    for name in ('Seaclock','PhaseHall','PilotArray','RaftWorks'):
        lo,hi = boxes[name]+sockets[name]
        check(lo[0] >= -14 and hi[0] <= 14 and lo[1] >= -14 and hi[1] <= 14 and hi[2] < 51,
              name+' service apron envelope')
    print('FLEET_OK',total,'groups',faces,'triangles',len(raw),'bytes')

def resources():
    samples = ART/'Samples'
    maps = json.loads((samples/'sources.json').read_text('utf8'))
    check(len(maps)==12 and {r['file'] for r in maps}=={p.name for p in samples.glob('*.jpg')},'Source list')
    for r in maps:
        check(r['source'].startswith('https://polyhaven.com/a/') and r['license']=='CC0-1.0' and r['artist'],r)
        check(hashlib.sha256((samples/r['file']).read_bytes()).hexdigest()==r['sha256'], r['file'])
    def verify(folder, pattern, prefix, keys):
        files = list(folder.glob(pattern+'.uasset'))
        check({p.stem for p in files}=={prefix+n for n in keys.split()}, pattern)
        for p in files:
            data = p.read_bytes()
            check(data[:4]==b'\xc1\x83\x2a\x9e' and len(data)>1024, p.name)
            for key in ('/Users/', '\\Users\\', ':/PP11/', ':\\PP11\\'):
                check(all(key.encode(enc) not in data for enc in ('utf8','utf-16-le')),p.name+' absolute source')
    verify(PACKED,'M_M11*','M_M11','Coast Craft Fir Firmament Leaf Mist Overcast Reed Survey Tide')
    verify(PACKED,'T_M11_*','T_M11_','Fir FirA Geodesy Grass GrassN Leaf LeafA Reed ReedA Rock RockN Sand SandN Swell')
    verify(PACKED/'Meridian','*','M11_','Yard Berth Approach Front Strike Land Course Dream Drift Fan Flight Marsh Rain Surf Table Tideglass Truck Wake Watch')
    for name,seconds in zip(['Meridian1','Meridian2','Meridian3','Tideglass','Harbor','Dawn'],[114,64,108,166,47,58]):
        with (UE/'Audio'/'Meridian'/(name+'.flac')).open('rb') as f:
            header = f.read(42)
        check(header[:4]==b'fLaC' and header[4]&127==0 and len(header)==42,name)
        spec=int.from_bytes(header[18:26],'big')
        check(spec>>44==48000 and (spec>>41&7)==1 and (spec&((1<<36)-1))==seconds*48000,name+' duration')
    print('MERIDIAN_ASSETS_OK 12 credited maps, 10 materials, 14 textures, 19 audio assets, 6 lossless originals')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--geometry',type=Path,default=UE/'Content'/'Geometry'/'Flotilla.m11')
    a=p.parse_args()
    mesh(a.geometry)
    resources()
