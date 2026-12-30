"""Bundle the original dry dock, the current fleet and three new editable negatives."""
# SPDX-License-Identifier: MIT
import argparse
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, ZIP_STORED
import hashlib
import shutil
from Portable import verify

ART=Path(__file__).resolve().parent
UE=ART.parents[1]
OLD={
    'Asteria-Assembly.blend','NOTICE.txt','MIT.txt','Audio/PrismStage/recordings.json',
    'Checks/ProbeResults.json','Checks/Closeups.json','Checks/Exposure.json',
    'Checks/ExposeAssembly.py','Checks/KeplerLens.py','Checks/EchoFits.py','Checks/RelayFits.py',
    'Decks.json','Services.json','Propulsion.json','README.txt','Shipyard.md','LICENSES.md'
}
MODEL='7a3e2848f6a7c26fa7c38ce91a4287ede758be38948bbd8d1afd61f5876acb38'

def hashes(z):
    result={}
    for item in z.infolist():
        if item.filename=='SHA256SUMS.txt':
            continue
        with z.open(item) as f:
            result[item.filename]=hashlib.file_digest(f,'sha256').hexdigest()
    return result

def check(condition, why):
    if not condition:
        raise ValueError(why)

def build(source, target, stages):
    optical=ART.parent/'Zenith'
    masters={}
    for reel in ('IrisC','Departure','Holdover'):
        src=stages/(reel+'.blend')
        check(src.is_file() and not src.is_symlink() and src.resolve().is_relative_to(stages.resolve()),reel)
        raw=src.read_bytes()
        verify(raw,role=reel)
        masters[reel]=hashlib.sha256(raw).hexdigest()
        del raw
    verify((ART/'Flotilla.blend').read_bytes())
    check(target.suffix=='.zip' and not target.exists(),'Choose a new archive name')
    temp=target.with_suffix('.pending.zip')
    with ZipFile(source) as old:
        check(set(old.namelist())==OLD|{'SHA256SUMS.txt'} and len(old.namelist())==len(OLD)+1,'Unknown source inventory')
        expected={name:h for h,name in (x.split('  ',1) for x in old.read('SHA256SUMS.txt').decode('ascii').splitlines())}
        check(expected.get('Asteria-Assembly.blend')==MODEL and hashes(old)==expected,'Source integrity')
        notes=old.read('README.txt').decode('utf-8-sig').replace('RELAY     /     0.1.0','ZENITH     /     0.1.2')
        notes=notes.replace('本地预览 · 可编辑总装工程','''天穹     /     剪辑与母工程
  先看 Zenith/README.md，三部新工程位于 Zenith/Stages。它们以 60 Hz 工作，带有效片段以外的安全余量。
  IrisC 是船坞检修镜头。Departure 包含撤出夹具、热试、拖船和六机离港。Holdover 展示同一台可携舰钟。
  Asteria-Assembly.blend 保留初版总装与舰内布置。新版剪辑还使用三个摄影工程，以 Zenith/Splice.py 为准。

ZENITH     /     Edit and camera masters
  Open Zenith/README.md and the three independent 60 Hz masters inside Zenith/Stages.
  IrisC is the inspection iris. Departure contains fixture release, the thermal test, tugs and six-engine flight.
  Holdover follows the ship clock. The original Asteria-Assembly.blend still contains the decks and initial assembly.
  See Zenith/Splice.py for the new edit. The camera masters include extra frames before and after the cuts.

船队和前哨
  打开 Meridian/Flotilla.blend 查看岩獾、白鹭、海燕、拖船和三项联合工程。轴心和面数在 Meridian/Flotilla.json。
  组件可在 Blender 单独编辑。重新生成的步骤见 Meridian/README.md。地表贴图与来源保留在 Meridian/Samples。

New fleet and outposts
  Meridian/Flotilla.blend includes Badger, Heron, Petrel, the tugs and three joint works. See Meridian/Flotilla.json for pivots and counts.
  See Meridian/README.md for regeneration and Meridian/Samples for the licensed source maps.

本地预览 · 可编辑总装工程''')
        with ZipFile(temp,'x',ZIP_DEFLATED,compresslevel=4) as out:
            for name in sorted(OLD-{'README.txt','NOTICE.txt'}):
                with old.open(name) as src,out.open(name,'w') as dest:
                    shutil.copyfileobj(src,dest,2**20)
            out.writestr('README.txt',notes)
            out.write(UE/'NOTICE.txt','NOTICE.txt')
            out.write(UE/'Content/Geometry/Flotilla.json','Meridian/Flotilla.json')
            for k in masters:
                out.write(stages/(k+'.blend'),'Zenith/Stages/'+k+'.blend',ZIP_STORED)
            for p in sorted(optical.iterdir()):
                if p.is_file() and p.suffix in ('.py','.ush','.md','.cpp','.ps1'):
                    check(not p.is_symlink() and p.resolve().is_relative_to(optical),'Unexpected stage')
                    out.write(p,'Zenith/'+p.name)
            out.write(ART.parent/'KeplerStations.py','KeplerStations.py')
            for src in ('Propulsion','PrismReel','FrameCut','Edit'):
                out.write(ART.parent/'Prologue'/(src+'.py'),'Prologue/'+src+'.py')
            for name in ('SiteRelay','SiteRCS','SiteTrim','SitePumpFace'):
                out.write(UE/'Content/Geometry'/(name+'.meshbin'),'Reference/'+name+'.meshbin')
            for src in ('ZenithClearance','ZenithInterfaces'):
                out.write(UE/'Tests'/(src+'.py'),'Checks/'+src+'.py')
            for p in sorted(ART.rglob('*')):
                if not p.is_file() or p.suffix not in ('.py','.ush','.jpg','.md','.blend','.json'):
                    continue
                check(not p.is_symlink() and p.resolve().is_relative_to(ART), 'Unexpected item')
                out.write(p,'Meridian/'+p.relative_to(ART).as_posix(),ZIP_STORED if p.suffix in ('.blend','.jpg') else ZIP_DEFLATED)
    with ZipFile(temp) as bundle:
        inventory=hashes(bundle)
        for name,sha in masters.items():
            check(inventory['Zenith/Stages/'+name+'.blend']==sha,'Wrong camera master')
        check('Zenith/README.md' in inventory and 'Zenith/Splice.py' in inventory,'Missing camera notes')
        check(inventory['Asteria-Assembly.blend']==MODEL, 'Wrong ship')
        check(all(inventory[n]==expected[n] for n in OLD-{'README.txt','NOTICE.txt'}),'Unintended changes')
        check(inventory['Meridian/Flotilla.blend']==hashlib.sha256((ART/'Flotilla.blend').read_bytes()).hexdigest(),'Wrong fleet')
    with ZipFile(temp,'a',ZIP_DEFLATED) as out:
        out.writestr('SHA256SUMS.txt',''.join(f'{inventory[k]}  {k}\n' for k in sorted(inventory)))
    with ZipFile(temp) as out:
        check(len(out.namelist())==len(inventory)+1 and not out.testzip(),'CRC')
    temp.rename(target)
    print('SHIPYARD_KIT_OK',len(inventory),'checksums',target.stat().st_size,'bytes')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('relay',type=Path)
    parser.add_argument('target',type=Path)
    parser.add_argument('--stages',type=Path,required=True,help='Verified portable camera copies')
    args=parser.parse_args()
    build(args.relay,args.target,args.stages)
