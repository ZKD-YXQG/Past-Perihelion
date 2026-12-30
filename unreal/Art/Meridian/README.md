# 子午线船队 / Meridian flotilla

[简体中文](#简体中文) · [English](#english)

## 简体中文

**在 Blender 中编辑**　打开 `Flotilla.blend`。场景以米为单位，按集合分开放置。展开岩獾的车轮和勘探头、白鹭的两具涵道和风扇、海燕的雷达，看每个运动件的父级。工程还包含各站设施、舰钟、喷管、双站联合设施和救援升力架。地面摄影机只在运行时装到对应测量头，母场景展示的是机械资产。

**重新生成**　下方在 `unreal` 目录运行。使用 Blender 5.1.1 的独立后台进程。选择新目录以保护手工修改。`Forge.py` 从此目录的 Python 设计文件生成工程和运行网格。它不会读取另存的手工编辑。若要长期保留几何变更，请同时维护设计文件。Blender 文件可以单独打开和编辑。

```powershell
$blender = 'D:/Blender/blender.exe'
$target = Join-Path $PWD 'Saved/MeridianStudy'
New-Item -ItemType Directory -Path $target
& $blender -b --factory-startup --disable-autoexec --offline-mode --python-exit-code 17 -P Art/Meridian/Forge.py -- "$target/Flotilla.blend" "$target/Flotilla.m11"
python Tests/MeridianAssets.py --geometry "$target/Flotilla.m11"
# Use Python 3.14+ for the optional portable copy and check it in Blender.
py -3.14 Art/Meridian/Portable.py "$target/Flotilla.blend" "$target/Fleet-public.blend"
& $blender -b --factory-startup --disable-autoexec --offline-mode "$target/Fleet-public.blend" --python-exit-code 17 -P Art/Meridian/VerifyScene.py -- "$target/Flotilla.json"
& $blender -b --factory-startup --disable-autoexec --offline-mode "$target/Flotilla.blend" --python-exit-code 17 -P Art/Meridian/Portrait.py -- $target Heron
```

检查后将 `Flotilla.m11` 和同名 JSON 一起复制到 `Content/Geometry`。更新母版前另存旧工程。`Fabric.py` 保留轴心、顶点法线、平面投射坐标、颜色、粗糙度和金属度。UE 端由 `MeridianMesh.cpp` 装载，运动和遮挡由 `MeridianMotion.cpp` 计算。`MeridianHelm.cpp` 在每帧独立更新悬挂、螺旋桨、转向、姿态和视野。甲板模型与载具资产分开管理。

**天穹依赖**　请保留同级 `Zenith` 文件夹。`Soundings.py` 在载具导轨、升力架和舱盖周围测量舰体净空。完整源码从 `Content/Geometry` 读取原网格，独立工程包从 `Reference` 读取同一份数据。`Materials.py` 依赖已导入的 `T_Z12_Air`。从空项目重建前先读 `Zenith/README.md`。

**地貌与材质**　星图的球面高度、湿度和云层从六站经纬度与三维噪声求得。近地环境以站点为单位装载，驾驶、碰撞和画面共享同一套地貌函数。`Spectrum.py` 为海浪生成多尺度频谱。`Materials.py` 在虚幻编辑器导入标准资产，保留原始贴图的校验记录。普通运行与打包都可直接使用已保存的 UE 资产。

## English

**Edit in Blender**　Open `Flotilla.blend`. Each collection has its own space in metres. Inspect the parent pivots for Badger’s wheels and scanner, Heron’s two ducts and fans, and Petrel’s radar. Additional collections contain the local landmarks, clock, nozzles, joint works and rescue fixtures. The cameras attach to their respective sensors at runtime. The master displays mechanical parts.

**Regenerate**　Use the commands above in `unreal`. They run Blender 5.1.1 headlessly in a separate factory session. Pick a fresh folder to protect manual edits. `Forge.py` generates the editable scene and packed meshes from the Python designs in this directory. It does not read changes made in another copy of the scene. Maintain the design files for reproducible geometry changes. The Blender file can also be edited independently.

After inspection, copy `Flotilla.m11` and its matching JSON together to `Content/Geometry`. Keep a copy of the previous master. `Fabric.py` packs pivots, normals, projected surface coordinates, colours, roughness and metalness. `MeridianMesh.cpp` loads them in UE. `MeridianMotion.cpp` computes motion and clearance. `MeridianHelm.cpp` animates the suspension, fans, steering, attitude and camera. The ship’s deck register remains a separate asset.

**Zenith dependencies**　Keep the adjacent `Zenith` directory. `Soundings.py` measures the hull skin at support rails, lift frames and shutters. It reads from `Content/Geometry` in the game tree or from the same files under `Reference` in the kit. `Materials.py` requires the imported `T_Z12_Air` texture. See `Zenith/README.md` before recreating the assets.

**Terrain and materials**　Spherical height, humidity and cloud fields use the six stations’ coordinates and 3D noise. Each station loads its own local scene. Terrain geometry, collision checks and craft motion share the same height functions. `Spectrum.py` builds multiscale wave data. `Materials.py` imports the maps in Unreal Editor and validates the original sources. Bundled UE assets are ready to run and cook.

## 贴图来源 / Map credits

[Poly Haven CC0 1.0](https://polyhaven.com/license) · [原图、作者与 SHA-256 / Source files, artists and SHA-256](Samples/sources.json)

- Rob Tuytel — [Rocks Ground 04](https://polyhaven.com/a/rocks_ground_04), [Grass Path 2](https://polyhaven.com/a/grass_path_2), [Coast Sand 01](https://polyhaven.com/a/coast_sand_01)
- Rico Cilliers & Rob Tuytel — [Fir Tree 01](https://polyhaven.com/a/fir_tree_01)
- Rico Cilliers — [Tree Small 02](https://polyhaven.com/a/tree_small_02), [Grass Medium 02](https://polyhaven.com/a/grass_medium_02)

本项目制作网格、材质程序与动画。上列素材仅提供地表与枝叶贴图。导出的模型包与源代码包分开，重建和测试命令需要完整源码。

The project supplies the meshes, material code and animation. The listed assets supply surface and foliage maps. The model kit is separate from the source snapshot. Use the full source tree for the build and test commands.
