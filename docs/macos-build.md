# macOS 开发与编译准备

## 当前能做什么

当前仓库只有 Windows 原生源码和 macOS 移植文档。**没有 macOS 应用工程、编译脚本或安装包；仅更新 README 不会使现有 Windows 代码变成可在 Mac 上编译的代码。**

本文件用于以后取得 Mac 开发环境时接续工作，不是已经验证通过的构建教程。当前 Windows 程序保持原版；Mac 端按 [完整功能基线](macos-port.md) 新增原生实现。

| 项目 | 当前状态 |
| --- | --- |
| Windows Lite 发行版 | 可下载上游现有 EXE，见 [试用说明](windows-testing.md) |
| Windows 从源码重建 | 已补写公开 Ling 兼容层并通过 Windows CMake 编译；见 windows-build.md |
| macOS 原生工程与平台接口 | 未实现 |
| macOS 编译、自动构建与打包脚本 | 未实现 |
| macOS 键鼠显示及全部录制格式 | 需要移植，不能因原版已有就认为 Mac 已支持 |
| macOS 实机功能验证 | 未执行，目前没有 Mac 测试设备 |
| macOS 签名、公证与发布包 | 未执行 |

## 有 Mac 后先准备环境

1. 安装完整 Xcode，并完成首次启动要求的组件安装与许可证确认。
2. 选择已安装的 Xcode；如果它安装在默认位置，可在终端执行以下命令。

```sh
sudo xcode-select --switch /Applications/Xcode.app/Contents/Developer
xcodebuild -version
xcrun --sdk macosx --show-sdk-path
uname -m
```

`uname -m` 通常为 Apple Silicon 的 `arm64` 或 Intel 的 `x86_64`。最低 macOS 版本和支持的芯片范围尚未锁定，需在选择采集、音频和编码 API 后确定，不能把本节当作兼容性承诺。

3. 获取 fork 源码，并确认 macOS 相关改动已经合入所检出的分支。

```sh
git clone https://github.com/wtf-lxc/SnowAir.git
cd SnowAir
git status
git log -1 --oneline
```

这些命令只准备开发环境和检出仓库，**不编译应用**。当前不能执行针对 `Native/SnowAir.slnx` 的 Mac 构建，也没有可提供的 `xcodebuild -project ...` 或 `swift build` 应用构建命令。

## 编译入口交付前必须补齐的内容

后续开发者完成原生工程后，必须在同一变更中更新本文件，提供实际可执行且经过验证的命令，不能只提交一个空工程或占位构建任务。

- 原生工程或 CMake 入口、应用 target/scheme、最低系统版本、编译器版本。
- Apple Silicon/Intel 的实际支持矩阵；需要 Universal 包时，明确依赖库也包含相应架构。
- 所有第三方依赖的版本、获取位置、许可证和构建方式；不依赖开发者本机未公开目录。
- 从全新检出开始的 Debug、Release 命令及确切输出目录。
- PNG/APNG、GIF、WebP 和 MP4 编码组件；系统音频和麦克风实现。
- 应用 Bundle、图标、Info.plist、权限说明、资源、语言与插件打包。
- 本机开发运行方式，以及发布包的签名、公证、DMG/ZIP 生成方式；发布凭据不能写入仓库。
- 依赖安装失败、系统 API 不支持、权限拒绝时的错误提示和恢复方式。

建议以 AppKit + Objective-C++ 承载 Mac 系统接口，逐步提取可复用 C++ 业务与算法。最终工程结构应以可验证的实现为准。

## 没有 Mac 时的构建方式

工程实现后，可以在本 fork 中配置 GitHub Actions 的 macOS runner，自动构建并上传测试产物。只有文档的当前阶段不添加会虚假报绿的 Mac 构建任务。

自动构建需要覆盖：全新检出、依赖安装、编译、适用的自动测试、打包和产物校验。签名/公证如需 Apple 开发者凭据，应通过仓库 Secrets 配置。

GitHub Actions 编译通过不能替代交互验收。屏幕录制授权、输入监控、辅助功能、麦克风、多屏/Retina、边录边标注和鼠标穿透，最终需要真实 Mac 用户会话验证。

## 功能完成标准

以 [macOS 移植基线](macos-port.md) 为全量对照，记录每项“未实现 / 已实现待编译 / 编译通过待实测 / 实机通过”，不得把未完成项删掉来缩小交付范围。

尤其需要覆盖：MP4、GIF、动态 WebP、APNG 的实际文件可播放；标注和键鼠效果进入最终输出；鼠标穿透后能操作其他应用；暂停恢复后的画面、音频和动画时间正确；长截图、贴图、OCR、翻译、剪贴板、白板、图片编辑和插件功能逐项对齐。

当前没有满足这些条件的 Mac 构建，因此暂不提供或声称存在 macOS 安装包。
