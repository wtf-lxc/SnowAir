<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="./images/banner.png">
    <img src="./images/banner.png" alt="SnowAir 轻雪">
  </picture>
</p>
<h1 align="center">
  <span>SnowAir 轻雪</span>
</h1>
<p align="center">
  <span align="center">SnowAir 轻雪是一款轻量化效率工具，涵盖截图、长截图、录屏、演示、白板、标注、贴图、OCR 识别、翻译、剪切板、图片编辑，提供 Lite 版与功能更完整的专业版。</span>
</p>
<h3 align="center">
  <a tabindex="-1" href="#-版本">版本</a>
  <span> · </span>
  <a tabindex="-1" href="#-下载使用">下载使用</a>
  <span> · </span>
  <a tabindex="-1" href="Native/ARCHITECTURE.md">架构文档</a>
  <span> · </span>
  <a tabindex="-1" href="docs/macos-build.md">macOS 开发准备</a>
  <span> · </span>
  <a tabindex="-1" href="https://github.com/CM-idea/SnowAir/releases">发布说明</a>
</h3>
<p align="center">
  <span>简体中文</span>
  <span> | </span>
  <a tabindex="-1" href="README.en.md">English</a>
</p>

<p align="center">
  <a href="https://github.com/CM-idea/SnowAir/releases"><img src="https://img.shields.io/github/v/release/CM-idea/SnowAir?label=release&style=flat-square&color=34C759" alt="Release"></a>
  <a href="https://github.com/CM-idea/SnowAir/releases"><img src="https://img.shields.io/github/downloads/CM-idea/SnowAir/total?label=downloads&style=flat-square&color=0969DA" alt="Downloads"></a>
  <a href="https://github.com/CM-idea/SnowAir/stargazers"><img src="https://img.shields.io/github/stars/CM-idea/SnowAir?label=stars&style=flat-square&color=FF8D28" alt="Stars"></a>
  <a href="https://github.com/CM-idea/SnowAir/blob/main/LICENSE"><img src="https://img.shields.io/github/license/CM-idea/SnowAir?label=license&style=flat-square&color=8250DF" alt="License"></a>
  <a href="https://github.com/CM-idea/SnowAir/releases"><img src="https://img.shields.io/badge/platform-Windows%2010%20%2F%2011-0078D6?style=flat-square" alt="Platform"></a>
</p>

## 🪧 功能

从区域截图、屏幕录制、演示画布到贴图、剪切板与图片编辑，SnowAir 内置日常截图所需的一整套工具：

- 📸 **截图** — 区域、全屏与长截图，支持截图回溯与查找元素；长截图可滚动拼接长网页与聊天记录
- 🎬 **屏幕录制** — 录制 MP4 或动图（GIF / WebP / APNG，APNG 扩展名为 PNG），边录边标注、标完可鼠标穿透操作屏幕
- ⌨️ **录制键鼠显示** — 已有按键/组合键、鼠标按键与滚轮提示，以及点击波纹、光标缩放、高亮、轨迹与局部放大；在「功能设置 → 录屏」开启
- 📝 **演示白板** — 全屏白板随时写画，可设纯色 / 图片 / PPT 背景；支持鼠标穿透与快照导出
- 📌 **贴图 / 贴屏** — 画面钉在屏幕上跨屏对照，支持动图与历史；「快速贴屏」可把任意文件贴到屏幕调用
- 🔍 **OCR/翻译** — 截图识别文字与翻译，支持倾斜 / 垂直文本、二维码、`Alt+C` 快捷浮层与离线使用
- 📋 **剪切板** — 记录文字、图片、文件与色值，支持分类标签、OCR 搜索与 `Alt+V` 浮层
- 🖼️ **图片编辑** — 创造拼图 / 合并文档，支持自定义布局，可合并导出 PDF / PPT
- ⚡ **超级动作*** — 设定修饰键 + 鼠标动作，直接执行截图、OCR、翻译、音量亮度、打开软件等
- 🪞 **屏幕镜像*** — 把窗口实时画面或局部设为置顶贴图，支持贴图操作；鼠标穿透后可直接操作原窗口

> 带星号为专业版功能。

此外还有托盘常驻、全局热键（默认 `F1` 截图、`F2` 录屏、`F3` 画布、`Alt+V` 剪切板、`Alt+C` 快捷翻译）、历史记录、自定义外观，以及有趣的「SnowAir 晾衣架」Beta 插件；专业版另提供 AI 大模型接入与持续更新支持。

## 🖼️ 界面

浅色 / 深色两种主题，可跟随系统自动切换，也可手动指定；图片编辑器与快捷浮层延续同一套观感。

| 浅色主题 | 深色主题 |
| :---: | :---: |
| ![浅色主题](images/Bright.png) | ![深色主题](images/dark.png) |

| 快捷翻译 / 剪切板浮层 | 图片编辑 |
| :---: | :---: |
| ![快捷翻译浮层](images/quick-translate.png) | ![图片编辑](images/image-editor.png) |

## 📣 为什么选择 SnowAir

- **小**：一个 exe，4MB 级，不装服务、不写注册表，扔进 U 盘就能用
- **快**：C++ 原生实现，启动即用，热键毫秒级响应
- **轻**：闲时 CPU 占用 0%，常驻内存仅 5M，含晾衣架 10M 左右
- **离线可用**：默认用系统 OCR，另有离线 OCR 组件与翻译语言包，断网也可用
- **干净**：无广告、无捆绑，代码开源可查
- **简洁**：现代化 UI 和直观的菜单逻辑，各种设置一目了然
- **自定义**：可自定义工具栏样式、功能、默认参数，打造自己的使用习惯

## 🧩 版本

SnowAir 分为两个版本，共享同一套使用体验与功能布局：

| 版⁠本 | 说明 | 获⁠取⁠方⁠式 |
| --- | --- | --- |
| **Lite 版** | 4MB 级超小体积、单文件免安装，覆盖截图、长截图、录屏、演示画布、贴图、识别、翻译、剪切板与图片编辑等日常功能。 | [点⁠此⁠获⁠取](https://github.com/CM-idea/SnowAir/releases) |
| **专⁠业⁠版** | 基于 Qt6 开发，在 Lite 版基础上提供更完整的专业功能（AI 大模型、屏幕镜像、超级动作等）与持续更新支持。 | [点⁠此⁠获⁠取](https://github.com/CM-idea/SnowAir/releases) |

## 📦 下载使用

以下为软件的获取、运行与扩展组件说明，详细说明见 [`Native/README.md`](Native/README.md)：

**Lite 版系统要求**：Windows 10 1809 以上 / 11，64 位；单文件免安装。

本 fork 当前保留 Windows 实现，macOS 原生端尚未实现，暂时不能在 Mac 上直接编译。平台状态、环境准备和后续编译交接见 [macOS 开发与编译准备](docs/macos-build.md)，完整功能对齐范围见 [macOS 移植基线](docs/macos-port.md)。

<details open>
<summary><strong>软件下载</strong></summary>
<br/>

前往 [SnowAir Releases](https://github.com/CM-idea/SnowAir/releases)，展开 **Assets** 下载 `SnowAir-Lite.exe`，双击即可运行，无需安装。

本次 Windows 验证基线为上游 [Lite v0.1.32](https://github.com/CM-idea/SnowAir/releases/tag/v0.1.32-lite)，[下载 Windows x64 EXE](https://github.com/CM-idea/SnowAir/releases/download/v0.1.32-lite/SnowAir-Lite.exe)。它是未修改的上游发行文件，不是本 fork 重新构建的版本。键鼠效果设置、录制与标注验证步骤见 [Windows 试用说明](docs/windows-testing.md)。

配置、语言与插件默认在 `%AppData%\SnowAir\`；在 `SnowAir-Lite.exe` 同目录放一个空 `config.json` 即可整包便携，删掉即恢复默认。剪贴板、截图/录屏历史与上次选区属于本机数据，固定放在 `%AppData%\SnowAir\local.json`，不随配置同步；剪贴板历史可在「功能设置 → 其他功能 → 剪切板加密」加密存为同目录的 `local.fow`（DPAPI，绑定本机账户）。

运行日志在 `%LocalAppData%\SnowAir\Logs\`（按天一个文件，保留最近 2 天），可从「设置 → 关于 → 运行日志」打开，反馈问题时附上即可。

</details>

<details>
<summary><strong>开源范围</strong></summary>
<br/>

SnowAir Lite 本体以 **Apache License 2.0** 开源。本 fork 已基于公开版 Ling 补写兼容层，位于 `Native/vendor/Ling`，可通过 [Windows 构建说明](docs/windows-build.md) 从源码构建；它并非上游未公开的定制 Ling。

</details>

<details>
<summary><strong>离线组件</strong></summary>
<br/>
包含离线 OCR、离线翻译与 SnowAir 晾衣架等插件，按需下载、不随安装包内置：在设置中心的「插件集成」里选装，离线 OCR / 翻译再到「功能设置」启用，断网也能识别与翻译，引擎用完即释放、不长期占用内存；晾衣架装好后可把截图、图片或文件挂到屏幕顶端的晾衣绳上，点按复制、拖出分享，鼠标移开自动收起。

</details>

<details>
<summary><strong>命令行</strong></summary>
<br/>
不带参数启动时**只挂托盘图标待命**，不会自动进入截图模式：

```text
SnowAir-Lite.exe                     # 托盘待命，默认
SnowAir-Lite.exe --reset             # 重置配置 config.json 后启动（不动截图/剪贴板历史）
SnowAir-Lite.exe --auto-quit=true    # 截完即退出
SnowAir-Lite.exe --enter=pin         # 贴图
SnowAir-Lite.exe --enter=long        # 长截图
SnowAir-Lite.exe --enter=video       # 录屏
SnowAir-Lite.exe --enter=ocr         # 文字识别
SnowAir-Lite.exe --enter=demo        # 演示画布
SnowAir-Lite.exe --enter=edit        # 图片编辑
SnowAir-Lite.exe --enter=tray        # 仅托盘，等同于默认行为
```

托盘入口：托盘图标单击，按「功能设置 → 单击托盘执行」选择截图 / 打开设置 / 无操作。

</details>

## ✨ 新特性

想了解最新版本变化？请查看 [发布说明](https://github.com/CM-idea/SnowAir/releases)。

## 🛣️ 开发规划

持续优化 Lite 版使用体验，完善 OCR / 翻译服务集成，并平稳推进专业版测试与开发。

本 fork 的新增方向是独立 macOS 原生端，按当前 Lite 源码完整对齐功能，保留 Windows 实现。已有键鼠显示沿用原版行为，不额外依赖外置显示工具。当前阶段为源码分析与文档准备，尚无 macOS 工程、构建脚本或安装包；后续实现和实机验收以 [完整功能清单](docs/macos-port.md) 为准。

Windows 源码已增加框选反馈：截图与录屏在查找区域、拖动框选和开录前调整选区时，选区外显示半透明灰色蒙版，选区内保持清晰；开始录制后移除蒙版。此变更已包含在本 fork 的兼容构建中，不包含在上述上游 v0.1.32 EXE 中。完整桌面流程仍需实机验收。

兼容构建 0.1.32.2 新增动图原始分辨率（不缩放），避免默认缩至 720P 导致文字模糊；保留 480P/720P/1080P、原有 MP4/GIF/WebP/APNG 和键鼠效果。动图帧率增加 30/60 FPS，GIF 播放速度受查看器的最短帧延时限制。升级及验证范围见 [Windows 试用说明](docs/windows-testing.md)。

当前源码构建版本为 0.1.32.15。Ctrl + 滚轮调整贴图不透明度，滚轮缩放经过原始尺寸时停在 100%，锁定、编辑和关闭移至右键菜单。0.1.32.14 贴图支持缩到 8%，小图可从整张图面拖动。0.1.32.13 修正 MP4 采样节拍与音轨时间戳。0.1.32.12 减少录制中鼠标特效的全屏重绘和桌面回读。PP-OCRv6 可通过独立离线组件启用。0.1.32.11 修复 Windows MP4 编码时的帧缓冲复用问题，并改进短点击采集。0.1.32.10 修复 GIF 采集掉帧时播放加速的问题。0.1.32.9 已修复大尺寸画面生成 GIF 调色板时的内存越界。此前版本已停用 0.1.32.7 的录制失败模态弹窗，改成系统通知和持久错误日志，并提前释放录制会话输入控制。保留此前 GIF 编码错误检查、矩形交互和设置窗口拖动修复。真实录制及间歇性粘贴问题仍需验证；详见 [Windows 测试状态](docs/windows-testing.md)。Windows 包由本地构建产出，尚未发布 GitHub Release。

## ❤️ 轻雪社区

SnowAir 由 [Liuyiran](https://github.com/CM-idea) 维护，欢迎通过 [Issue](https://github.com/CM-idea/SnowAir/issues) 反馈问题或提出建议。

## 🔒 隐私声明

SnowAir 是本地工具，默认不上传任何截图或文本；联网仅用于检查更新、在线 OCR / 翻译服务与插件下载。

## 🙏 特别鸣谢

感谢 [xland](https://github.com/xland) 及 [ScreenCapture](https://github.com/xland/ScreenCapture) 的开源与分享。

[![LINUX DO](https://img.shields.io/badge/LINUX%20DO-Community-1677FF?style=flat-square)](https://linux.do/)

## 📄 许可声明

本项目以 **Apache License 2.0** 协议开源，全文见 [`LICENSE`](LICENSE)；第三方组件与上游署名见 [`NOTICE`](NOTICE)。

本仓库包含 SnowAir Lite 本体及基于公开 Ling 的兼容实现；上游未公开的定制版 Ling 不在其中。第三方代码保留各自许可证。



