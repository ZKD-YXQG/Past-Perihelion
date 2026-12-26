# 参与开发 · Contributing

[简体中文](#简体中文) · [English](#english) · [项目看板 / Project board](docs/project/) · [授权 / Licenses](LICENSES/)

## 简体中文

**报告问题**　使用[试玩反馈表](https://github.com/ZKD-YXQG/Past-Perihelion/issues/new?template=playtest.yml)。请写清版本、平台、语言、开始入口、首位复苏者和复现步骤。片头问题请同时给出段落和时间点。移动端请说明触控方式和显示比例。公开前剪掉通知、昵称、个人目录和设备编号。不要上传原始存档、完整日志、凭据或签名资料。

**开发流程**

1. 从最新 `main` 新建短分支，一次解决一个问题。注明对应的看板编号或 issue，说明对存档、键鼠、触控和两种语言的影响。
2. 先读 [UE 工程说明](unreal/) 和 [构建清单](docs/project/RELEASE.md)。规则改动补一个可复现的场景或测试。镜头调整同步检查字幕、过场接管和音画时点。界面变动附相同机位的前后截图，至少比较宽屏与平板比例。
3. 改过存档格式时说明升级路径、旧档回读和失败处理。只用隔离测试档。提交前检查暂存文件和授权，附上实际运行的命令、结果及未覆盖项。由维护者创建发行标签。

**素材和授权**　记录作者、原始页面、许可及取得日期、改动和用途。请核实所获许可是否涵盖公开的可编辑文件。Fab 等市场可免费获取的素材也要逐项核对。只允许项目内使用的素材留在独立本地目录，保留公开替代素材，并检查没有硬引用。详见 [Fab 许可类型](https://dev.epicgames.com/documentation/en-us/fab/licenses-and-pricing-in-fab)、[Fab 标准许可](https://www.fab.com/eula)和[本项目授权](LICENSES/)。

请仅提交有权贡献的内容。项目自有 UE 与鸿蒙代码、脚本及工程工具按 MIT 许可。原创美术、叙事、声音与公开脱敏对话按 CC BY 4.0 许可。旧原型及测试沿用 GPL-3.0-only。不得重新授权第三方素材。涉及生成式工具时，披露工具和用途，保留必要的审核记录，避免发布未经允许的参考资料。

## English

**Report a problem.** Use the [playtest form](https://github.com/ZKD-YXQG/Past-Perihelion/issues/new?template=playtest.yml). Include version, platform, language, entry point, first survivor and exact steps. For cinema issues, give the reel and timestamp. For mobile issues, describe the gesture and aspect ratio. Crop notifications, account names, personal paths and device identifiers. Keep raw saves, full logs, secrets and signing material private.

**Development workflow**

1. Start a short branch from current `main` and address one problem at a time. Reference a board ID or issue and describe effects on saves, keyboard and mouse, touch and both languages.
2. Read the [UE project notes](unreal/#english) and [release checklist](docs/project/RELEASE.md#english). Include a reproducible scenario or test for rule changes. For film edits, check captions, interactive transitions and audio timing together. Supply matched before and after screenshots for UI work, including widescreen and tablet proportions.
3. Explain migrations, old-save reads and recovery from invalid records when the save format changes. Use isolated test profiles. Review staged files and rights. List commands actually run, results and outstanding checks. Maintainers create release tags.

**Assets and rights.** Record author, source URL, license, acquisition date, edits and intended use. Verify permission to distribute editable files publicly. Check each marketplace asset individually, including free ones. Keep project-only resources in an isolated local directory and retain a public fallback without hard dependencies. See [Fab license types](https://dev.epicgames.com/documentation/en-us/fab/licenses-and-pricing-in-fab), [Fab Standard License](https://www.fab.com/eula) and [project licenses](LICENSES/#english).

Contribute only material you have permission to share. Project-owned UE and HarmonyOS code, scripts and project tools use MIT. Original art, story, audio and redacted public conversations use CC BY 4.0. Earlier prototypes and their tests retain GPL-3.0-only. Respect separate third-party terms. For generative tools, disclose the tool and purpose, retain relevant review records and protect restricted reference material.
