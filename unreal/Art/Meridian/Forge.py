"""Bake only the authored fleet and harbour. Run in an isolated factory-startup Blender."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import sys,bpy
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent/'Zenith')]
sys.dont_write_bytecode=True
args=sys.argv[sys.argv.index('--')+1:]
if bpy.data.filepath or '--factory-startup' not in sys.argv:
    raise RuntimeError('Use a fresh headless factory session.')
if len(args)<2:raise ValueError('Pass two output paths after -- (blend and m11)')
bpy.ops.wm.read_factory_settings(use_empty=True)
from Fabric import export
for name in (args[2:] or ['Badger','Heron','Petrel','Harbour','Retrofit','Coastal','Rescue','Joint','Drive','Rigging','Harvest','District']):
    if name not in ('Badger','Heron','Petrel','Harbour','Retrofit','Coastal','Rescue','Joint','Drive','Rigging','Harvest','District'):raise ValueError(name)
    __import__(name)
if any(name in sys.modules for name in ('Badger','Heron','Petrel')):
    import VehicleWorks
if 'Badger' in sys.modules and 'District' in sys.modules:
    import Chronometry
    Chronometry.kit()
export(Path(args[0]),Path(args[1]))
