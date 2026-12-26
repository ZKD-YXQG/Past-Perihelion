# 从源码到公开测试 · Release checklist

[简体中文](#简体中文) · [English](#english) · [版本清单 / Registry](releases.json) · [项目看板 / Board](README.md)

## 简体中文

**当前版本为 0.0.7，应用版本码为 7。** 版本清单记录公开标签、本地预览、六段影片顺序和交付文件名。发布者在干净分支上更新清单、UE 配置、鸿蒙导出、菜单、文档和脚本。只用高清版时，克隆本仓库即可取得游戏素材。制作新镜头和完整母版另见[影片手册](../../unreal/Art/Prologue/)。

### 从仓库根目录开始

使用 PowerShell 7、Python 3.11 或更新版本、Visual Studio 2022 C++ 工具链和 Unreal Engine 5.8。将示例引擎路径改为本机安装目录。以下命令按阶段执行，任一项失败先处理原因。

```powershell
python tools/edition.py check
python tools/test_edition.py
python unreal/Tests/PrismAssets.py
$ue = 'D:/Unreal/UE_5.8'
Push-Location unreal
./Compile.ps1 -Engine $ue
./Tests/PrismRules.ps1
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismWatch -Gallery Hold
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismWatch -Gallery Trek -Pair -English
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismTouch -Gallery Touch -English -MobilePreview
./Package.ps1 -Platform Win64 -Engine $ue -HDOnly
./Bundle.ps1 -HD
python Tests/PrismArchive.py PastPerihelion-0.0.7-Win64-HD.zip
Pop-Location
```

- [完整检查命令](../../unreal/README.md#checks)涵盖手动接管、文字记录、影片续播、交互、音频和场景。每次把交付 ZIP 解压到空目录，用 `unreal/Tests/PrismInstall.ps1 -Root <解压目录> -Compact` 检查高清版。测试使用独立用户目录。完整版改用 `-RequireMaster`。
- **Windows 4K 选装包**　把六段 `*_4K.mp4` 放入 `unreal/Saved/PrismReels/`。制作同一份 Windows 目录时用 `-RequireMaster` 替换 `-HDOnly`，然后依次运行 `./Bundle.ps1` 和 `./Bundle.ps1 -HD`。把两个 ZIP 复制到独立交付目录。完整版供本地比对，公开发布高清版和六段增量包。观看用 MP4 的时间轴连续，不能放进游戏当分段使用。
- **Android**　按 [UE 工程说明](../../unreal/#build)配置 SDK、NDK 和 JDK，执行 Android 打包。用 `aapt dump badging` 核对包名、版本和 ARM64，再用 `apksigner verify --verbose`、`python unreal/Tests/PrismArchive.py <APK>` 检查测试签名和 OBB。真机结果另记。
- **HarmonyOS**　参考 [panedioic 移植分支的接入说明](../../harmony/Port.md)。用 `python harmony/AuditTablet.py <未签名HAP> --public --film unreal/Content/Movies/Vigil.mp4` 检查公开包。真机调试签名始终留在独立副本，设备测试证据见[构建记录](../../harmony/Build.md)。
- **源码**　从待发布的提交执行 `git archive`，用新的空目录解压，复查七个游戏影片、Blender 源件、授权声明和脚本。另用 Python 3.14 以上执行 `python tools/asset_paths.py`，检查解压后的 Blender 文件是否残留个人目录。该只读检查无需启动 Blender。禁止包含私有引擎、个人配置、设备资料、证书、令牌、调试签名和仅授权项目内使用的素材源件。

### 封包与发布

交付目录需包含 [清单](releases.json) 中列出的文件和用于比对的本地 Windows 完整包。`film-pack` 只用六段原生影片。`compare` 按相对路径和 SHA-256 核对高清版加选装包能否完整还原本地完整版。`seal` 仅在清单不存在时写入公开校验文件。已封包后内容变动应回查原因，换用新目录，保留旧清单。

```powershell
$dist = 'D:/Releases/Prism'
python tools/edition.py film-pack $dist
python tools/edition.py compare $dist
python tools/edition.py seal $dist
python tools/edition.py verify $dist
```

1. 确认主分支未出现未合入的更改，标签指向与源码包相同的提交。检查暂存区，清理引擎写回的本地身份字段。核对中英文版本说明、授权和可下载内容。
2. 发布草稿仅上传清单中的 11 个附件和 `SHA256SUMS-v0.0.7.txt`。不要对整个目录使用通配符。按文件核对上传状态、字节数和 SHA-256，确认后公开。
3. 退出登录状态复核下载、标签、语言链接和安装。若发现严重问题，标清受影响平台，保留原标签和校验记录，另发修复版。

## English

**Current edition 0.0.7, application code 7.** The registry tracks public tags, local previews, reel order and delivery names. Update the registry, UE settings, HarmonyOS export, menus, documentation and scripts together on a clean branch. A clone includes the playable HD assets. See [film production](../../unreal/Art/Prologue/) for new shots and full-resolution work.

### Build from the repository root

Use PowerShell 7, Python 3.11+, Visual Studio 2022 C++ tools and Unreal Engine 5.8. Set the example engine path to your installation. Run the [first command block](#从仓库根目录开始) in stages, resolving any failure before continuing.

- The [full test list](../../unreal/README.md#checks) covers manual handovers, transcripts, media resume, controls, audio and scenes. Extract the actual ZIP to a fresh directory. Run `unreal/Tests/PrismInstall.ps1 -Root <directory> -Compact` with an isolated profile for HD. Use `-RequireMaster` for the full edition.
- **Windows 4K option.** Put the six `*_4K.mp4` files in `unreal/Saved/PrismReels/`. Replace `-HDOnly` with `-RequireMaster`, then run `./Bundle.ps1` and `./Bundle.ps1 -HD` on that single Windows build. Copy both ZIPs into a separate delivery directory. Retain the full copy for comparison. Publish the HD base and six-reel upgrade. The continuous screening MP4 cannot substitute for game reels.
- **Android.** Configure SDK, NDK and JDK and run the [Android build](../../unreal/#build). Check the bundle name, version and ARM64 via `aapt dump badging`. Check the test signature and OBB with `apksigner verify --verbose` and `python unreal/Tests/PrismArchive.py <APK>`. Record hardware results separately.
- **HarmonyOS.** See the [port based on panedioic's branch](../../harmony/Port.md). Run `python harmony/AuditTablet.py <unsigned-HAP> --public --film unreal/Content/Movies/Vigil.mp4`. Keep local signing in a separate tree. Record device observations in the [build report](../../harmony/Build.md).
- **Source.** Export the release commit with `git archive`. Extract to a fresh directory and check all seven game videos, Blender sources, notices and scripts. With Python 3.14+, run `python tools/asset_paths.py` to scan assets including decompressed Blender metadata for home paths without opening Blender. Exclude restricted engine code, local settings, device information, certificates, tokens, debug signing data and third-party sources restricted to project use.

### Seal and publish

Use the [second command block](#封包与发布) with the files from the [registry](releases.json) and the local full Windows ZIP. `film-pack` takes only the six native reels. `compare` checks relative paths and SHA-256 to prove that HD plus the upgrade restores the full build. `seal` creates the checksum file only if absent. Investigate any later change and use a fresh directory, keeping the previous manifest.

1. Check for new upstream work. The tag and source export must refer to the same commit. Review staged changes, remove machine-specific fields written by the editor and verify both languages, rights and downloads.
2. Attach only the 11 registered files and `SHA256SUMS-v0.0.7.txt` to a release draft. Avoid directory wildcards. Compare state, byte count and SHA-256 for each upload before publishing.
3. Check downloads, tag, localized links and installation signed out. For a serious regression, identify the affected platform, keep existing tags and verification records, and issue a separate fix.
