# 近日点之后 · Unreal Engine 5.8

打开 PastPerihelion.uproject 编译 C++ 模块，在编辑器中运行。场景在游戏启动时生成，地图使用 /Engine/Maps/Entry。需要 UE 5.8、受支持的 C++ 工具链和目标平台 SDK。Blender 源文件与导出脚本在 Art 中，已生成的模型和材质位于 Content。打包时保留 Content/Geometry 的 UFS 配置。

本目录包含独立编写的 UE 项目，未合并旧 GPL 原型代码。根目录 GPL 许可仅适用于旧原型。本目录暂未授予额外的开源许可。引擎仍按 [Epic 的条款](https://www.unrealengine.com/eula/unreal) 提供。第三方素材及许可见 [ART.md](ART.md)。

This is a standalone UE 5.8 C++ project. The scene is generated at runtime. The legacy GPL prototypes are separate works. The root GPL license does not apply to this directory. See ART.md for third-party credits.

## 0.0.2 · 蓝色晨昏线

[下载 Windows 与 Android 版](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.2) · [配乐触发与行星大气](Orbit.md)

![从坡道望向冰原和气态巨星](Icefield.png)

跨过坡道外沿后，《蓝色晨昏线》进入管弦乐主段。工程已包含游戏所需的音频和材质，构建时无需 FL Studio。开发用单音采样和母工程留在本地。

[操作与任务提示](试玩说明.txt) · [剧情和后续规划](STORY.md)

使用 PowerShell 7，执行 `./Package.ps1 Win64 -Engine 'H:\Unreal\UE_5.8'` 或 `./Package.ps1 Android -Engine 'H:\Unreal\UE_5.8'`，按本机安装位置调整路径。Android 需要配置 SDK、NDK 和 JDK。输出位于 ReleaseBuild/0.0.2。Windows 打包完成后可运行 `./Bundle.ps1` 生成便携压缩包。
