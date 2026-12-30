"""Create a portable copy of a factory Blender 5.1 fleet scene.
Only normalise the exact, terminated OS Documents directory stored in File Browser
defaults. Refuse other paths and unknown file layouts. Requires Python 3.14.
"""
# SPDX-License-Identifier: MIT
import argparse
import re
import struct
from pathlib import Path
from compression import zstd

def check(test, why):
    if not test:
        raise ValueError(why)

def verify(raw,role='Fleet'):
    data=zstd.decompress(raw)
    check(data.startswith(b'BLENDER'), 'Unknown Blender scene')
    names={'Fleet':(b'PilotArray',b'BadgerEye',b'RaftWorks',b'ZChrono'),
           'IrisC':(b'Contact head',b'Lamp skate'),
           'Departure':(b'Flight hardware',b'Jack jaws'),
           'Holdover':(b'Master time and the second source',b'ZChrono')}
    check(all(name in data for name in names[role]),'Not a '+role+' master')
    home=re.compile(rb'(?i)(?:[a-z]:/+users/|/(?:home|users)/)[^/\x00\r\n]{1,100}/')
    clean=data.replace(b'\\',b'/')
    check(not home.search(clean) and not home.search(clean.replace(b'\x00',b'')), 'Review external paths before distributing')
    return data

def publish(source,dest,role='Fleet'):
    raw=source.read_bytes()
    check(not dest.exists() and dest.suffix=='.blend' and not dest.is_symlink(), 'Choose a new .blend destination')
    check(raw[-4:]==bytes.fromhex('b1ea928f') and raw[-5]==0,'Expected the factory seekable archive')
    n=struct.unpack_from('<I',raw,len(raw)-9)[0]
    start=len(raw)-17-8*n
    check(0<start<len(raw) and raw[start:start+4]==bytes.fromhex('5e2a4d18') and
          struct.unpack_from('<I',raw,start+4)[0]==n*8+9,'Seek table')
    # Strings in FileSelectParams occupy a fixed-size slot. Blender can
    # shorten the visible string to // while retaining the old tail after NUL.
    docs = (Path.home()/'Documents').as_posix().encode()
    prefixes = [docs]
    if len(docs)>3 and docs[1:3]==b':/':
        prefixes.append(b'//\0'+docs[3:])
    pattern=re.compile(b'(?:'+b'|'.join(re.escape(a).replace(b'/',br'[\\/]') for a in prefixes)+b')\0',re.I)
    out=bytearray()
    table=bytearray()
    processed=0
    off=0
    for j in range(n):
        length,size=struct.unpack_from('<II',raw,start+8+j*8)
        block=raw[off:off+length]
        off+=length
        unpacked=zstd.decompress(block)
        check(len(unpacked)==size,'Scene chunk size')
        if pattern.search(unpacked):
            data,num=pattern.subn(lambda m:b'//'+bytes(len(m[0])-2),unpacked)
            processed+=num
            block=zstd.compress(data,level=5)
            check(len(data)==size and zstd.decompress(block)==data,'Edited chunk failed readback')
        out+=block
        table+=struct.pack('<II',len(block),size)
    check(off==start and processed in (0,1),'Only a single factory directory may be changed')
    out+=raw[start:start+8]+table+raw[-9:]
    verify(bytes(out),role)
    with dest.open('xb') as f:
        f.write(out)
    print('PORTABLE_OK',role,'document fields corrected',processed,'chunks',n)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('source',type=Path)
    p.add_argument('dest',type=Path)
    p.add_argument('--role',choices=['Fleet','IrisC','Departure','Holdover'],default='Fleet')
    args=p.parse_args()
    publish(args.source,args.dest,args.role)
