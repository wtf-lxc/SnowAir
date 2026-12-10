# macOS 原生移植与功能对齐基线

状态：源码评估与移植约束，尚未实现 macOS 应用，不能据此宣称已支持 macOS。

基线仓库：https://github.com/wtf-lxc/SnowAir

基线提交：`5b7d61ae32c4b8ecd0fccba4dd88357489b14416`

## 已确认的交付要求

- 保留现有 Windows 版本及其全部功能；新增独立 macOS 原生端。
- macOS 以当前 Lite 源码的实际功能为对齐基线，不用只有截图、录屏的精简版本代替完整移植。
- 键鼠显示沿用现有行为与动画参数，不另外引入外置键鼠显示软件，不实现按键重映射或输入注入。
- MP4、GIF、动态 WebP、动态 PNG（APNG，原版扩展名 `.png`）全部纳入。原版源码实际还支持 GIF，不能因 README 简写而遗漏。
- 录制时可以标注，切到鼠标穿透后继续操作被录应用；已画标注保留在画面和导出文件里。
- “代码已写”“Mac 编译通过”“Mac 实机验证通过”是不同状态；只有最后一种能作为功能完成依据。

## 当前构建约束

上游定制版 Ling 未公开。本 fork 已基于公开 Ling 补写兼容实现（`Native/vendor/Ling`），通过 CMake 构建 Windows EXE，见 [Windows 构建说明](windows-build.md)。这不代表 macOS 移植已完成。

当前界面依赖 Windows Composition/Ling，绘制依赖 Direct2D，采集与编码依赖 GDI、DXGI、Windows Graphics Capture、Media Foundation 和 WASAPI。不能通过增加 Xcode 工程或 `#ifdef __APPLE__` 把整个程序直接编译成 Mac 应用。

README 中提到专业版使用 Qt 6，但当前检出并未包含该专业版源码，不能把它作为已获得的跨平台实现。

本次工作环境为 Windows。未执行 macOS 编译、签名、公证或实机录制。基线核查后，Windows 源码新增了框选区域外灰色蒙版（尚未编译验证）；后续 Mac 端也需对齐这一交互，原有功能仍须保留。

## 功能覆盖矩阵

以下是按源码模块拆分的迁移和验收范围，所有条目的 macOS 状态目前均为**未实现、未验证**。表中描述是功能组，不替代其下的全部设置项、快捷键和边界行为。实现前须继续以对应源码和语言资源逐项核对。

| 功能组 | 必须保留的行为 | 原版依据 | macOS 对应实现方向 |
| --- | --- | --- | --- |
| 截图 | 区域、全屏、焦点窗口、窗口/元素识别、调整选区、上次选区 | `Native/Src/Win/WinCap.cpp`、`ScreenCapture.cpp`、`CutMask.cpp` | ScreenCaptureKit、AppKit 选区、Accessibility 元素查询 |
| 截图辅助 | 放大镜、取色、光标开关、截图回溯 | `Win/PixLens.h`、`Win/WinCapTrail.cpp`、`Tool/ToolPicker.cpp` | 原生取景、色值转换、回溯缓存 |
| 长截图 | 滚动捕获、拼接、结束、撤销/异常处理 | `Win/CapLong.cpp`、`Win/LongMatch.h`、`Tool/ToolLong.cpp` | 复用/移植匹配算法，替换采集和滚动输入接口 |
| 几何标注 | 矩形、椭圆、多边形、星形、箭头各形态、线段、尺寸/角度/气泡/爆裂/波浪线 | `Shape/`、`Tool/ToolInitialDefs.h`、`Tool/ToolSub.cpp` | C++ 几何模型与 Core Graphics 绘制适配 |
| 其他标注 | 常规/软笔/荧光/渐隐画笔、数字/字母/表情序号、文字、马赛克/模糊、高亮、水印、包浆、链接 | `Shape/`、`Tool/ToolInitialDefs.h` | 原生文本及图像效果、原版参数与形态 |
| 标注编辑 | 选择、移动、调整、删除、撤销/重做、工具样式记忆、工具栏布局与快捷键 | `Win/AnnotHost.cpp`、`Tool/ToolbarStore.cpp`、`CommandKeys.cpp` | 共享文档模型、命令栈、AppKit 工具栏 |
| MP4 | 开始/暂停/恢复/停止/取消、H.264/H.265/自动、硬件加速、质量、帧率、分辨率 | `Win/CapVideo.cpp`、`Win/VideoMp4.hpp`、`Win/RecorderClock.h` | ScreenCaptureKit + AVFoundation/VideoToolbox |
| 录音 | 系统声音、麦克风、设备选择、音画同步、暂停时的时间戳处理 | `Win/VideoMp4.hpp`、`Win/MediaWriter.h`、`Tool/ToolVideo.cpp` | 系统音频采集、AVAudioEngine/AVCaptureSession、统一媒体时钟 |
| 动图 | GIF、WebP、APNG；10/15/24 fps；480/720/1080P；暂停、取消；原版 10 分钟上限 | `Win/CapVideo.cpp`、`Win/VideoGif.hpp`、`Tool/ToolVideo.cpp` | 移植动图编码路径，libwebp、GIF/APNG 编码器 |
| 边录边标注 | 录制期间使用原版标注工具，标注写入输出帧 | `Win/WinCap.cpp`、`Tool/ToolVideo.cpp`、`Win/AnnotHost.cpp` | 独立透明标注窗 + 编码前的统一合成 |
| 鼠标穿透 | 原版默认设置、录制中切换、穿透时操作其他软件、返回标注 | `Win/WinCap.cpp`、`Tool/ToolVideo.cpp` | `NSWindow.ignoresMouseEvents` 与全局控制快捷键 |
| 录制区域/工具栏 | 移动录制区域、选区跟随鼠标、工具栏排除捕获、贴边隐藏、跨屏限制/提示 | `Win/CapVideo.cpp`、`Tool/ToolVideo.cpp`、`Win/WinCap.cpp` | 动态更新采集裁剪、屏幕坐标转换、工具窗口排除 |
| 键鼠按键提示 | 左/右/关闭、组合键、左/右/中键和滚轮、过滤录制控制键 | `Win/WinCap.cpp` 的钩子与 `paintKeyOverlay` | Core Graphics 事件监听；保留原版提示行为 |
| 鼠标点击特效 | 单色波纹、光标缩放、组合、关闭、颜色 | `Win/MouseFxParams.h`、`Win/MagnifierDraw.h`、`Win/CapVideo.cpp` | 共用特效时间线，预览和编码前分别渲染 |
| 鼠标轨迹/放大 | 高亮、线条跟随、局部放大、临时切换及倍率调整 | `Win/MouseFxDraw.h`、`Win/MagLens.h`、`Win/LensSceneTap.h` | 光标元数据与采集原帧合成，避免递归抓到放大镜 |
| 演示白板 | 全屏画布、纯色/图片/PPT 背景、标注、穿透、快照、画布内录屏 | `Win/WinCap.cpp`、`Tool/ToolCap.cpp`、`Tool/ToolVideo.cpp` | AppKit 画布和共享标注/录制链路；PPT 背景解析需要单独移植 |
| 贴图 | 静态/动态贴图、置顶、缩放/旋转/透明度、跨屏、菜单、历史 | `Win/WinPin.cpp`、`Win/PinMenu.cpp`、`Image/AnimatedImage.cpp` | 原生浮窗与动图解码 |
| 快速贴屏 | 文件/图片/文本等内容的贴屏及相关菜单行为 | `Win/ClipPin.cpp`、`Win/WinClipboard.cpp` | NSPasteboard、文件预览、原生浮窗 |
| OCR | 系统识别、可选离线模型、语言/方向、原位覆盖/重排、复制与搜索 | `Ocr/`、`Tool/ToolOcr.cpp`、`Tool/ToolOcrCompare.cpp` | Vision 作为系统 OCR；离线引擎与模型需 Mac 构建 |
| 二维码 | 检测、识别、自动识别流程与结果操作 | `quirc/`、`Tool/ToolQrcode.cpp`、`Win/WinCap.cpp` | 复用 quirc/ZXing，替换图像和结果 UI |
| 翻译 | 原版在线服务、离线翻译、字典、文本对照、译图复制、快捷浮层 | `Translate/`、`Win/WinQuickTranslate.cpp` | 移植协议/模型调用，替换 HTTP、窗口和字体绘制接口 |
| 剪贴板 | 文本/图片/文件/颜色历史、分类标签、OCR 搜索、粘贴、快捷浮层 | `Win/WinClipboard.cpp`、`Win/ClipTagWindow.cpp`、`Ocr/ClipboardOcr.cpp` | NSPasteboard、原生持久化、授权后的粘贴行为 |
| 数据加密 | 原版本机剪贴板加密、配置与本机历史分离 | `Security/FowStore.cpp`、`Setting.cpp` | Keychain + 本机加密存储；不能复用 Windows DPAPI 密文 |
| 图片编辑 | 拼图、自定义布局、图片合并、标注、合并文档 | `Win/WinImageEdit.cpp`、`Win/ImageEditCollage.cpp`、`Win/ImageEditMerge.cpp`、`Win/ImageEditAnnot.cpp` | 原生编辑器、共享图像文档模型 |
| 导出 | 图片格式、PDF、PPT、文件命名、保存/复制、完成动作 | `Export/`、`Win/WinCap.cpp`、`Setting.cpp` | 移植格式写出，原生保存对话框与剪贴板 |
| 历史 | 截图/录屏/贴图历史、预览、打开目录、管理 | `History.cpp`、`Win/WinSettingHistory.cpp`、`Setting.cpp` | 原生持久化、Quick Look/预览界面 |
| 设置/外观 | 浅/深/系统主题、多语言、工具栏外观、参数、热键/系统按键、冲突处理 | `Win/WinSetting*.cpp`、`Setting.cpp`、`Lang/`、`CommandKeys.cpp` | AppKit 设置界面、Mac 修饰键适配、版本化设置 |
| 常驻与启动 | 托盘/菜单栏、单实例、全局热键、命令行入口、便携配置语义 | `App.cpp`、`Tray.cpp`、`SingleInstance.cpp`、`main.cpp` | NSStatusItem、原生单实例/启动机制与参数路由 |
| 插件 | 插件管理、下载/启停、离线 OCR/翻译、晾衣架等原有扩展入口 | `Plugin/`、`Win/WinSettingPlugins.cpp`、`Ocr/`、`Translate/` | Mac 插件 ABI、架构兼容、独立签名的可执行组件 |
| 更新/诊断 | 更新检查、版本、运行日志、关于页 | `Update.cpp`、`Win/WinSettingAbout.cpp`、`Net/HttpClient.cpp` | Mac 更新包、日志路径、签名与公证 |

不能把 Windows `.exe`/DLL 插件直接复制进 Mac 包。未公开的插件实现和模型运行时需取得可移植源码、兼容的 Mac 发行包或实现行为等价替代；在解决前，相应功能必须记为阻塞，不能从清单删除。

专业版独有的 AI、超级动作、屏幕镜像在 README 中有说明，但未因宣传文案就视为本仓库已提供源码。本清单以当前 Lite 可执行路径为基线；任何实际存在的功能都不能因分组名称而被排除。

## 键鼠显示：原版行为，不重复造功能

设置入口在“功能设置 → 录屏”：

- “记录操作按键”：视窗左侧 / 视窗右侧 / 无，默认关闭。
- “鼠标单击效果”：单色波纹 / 光标缩放 / 光标波纹组合 / 无。
- “鼠标轨迹效果”：高亮提醒 / 线条跟随 / 局部放大 / 无。

当前 `WinCap.cpp` 已用 `WH_KEYBOARD_LL` / `WH_MOUSE_LL` 收集按键提示；只在鼠标穿透操作被录应用时显示，并过滤录制控制快捷键和注入事件。

原版提示最多保留三条。组合键前缀补全和相同按键重复会替换最后一条，停止输入 1500ms 后清除。鼠标提示包括左键、右键、中键和上下滚轮。Mac 需要对应 `⌘/⌥/⌃/⇧`，保留同样的控制键过滤及穿透条件。

`MouseFxParams.h` 的波纹为 520ms，半径从 8 到 50 逻辑像素，线宽从 5 到 2，透明度从 0.5 渐隐；高亮半径 25，透明度 0.20。这些参数是移植依据，而非重新设计。

`CapVideo::syncClickOverlay` 把点击/轨迹状态传给 MP4 和动图采集线程；`VideoMp4.hpp` 和 `VideoGif.hpp` 有编码前合成调用。因此已有的不只是界面开关。当前没有可构建的 Windows 基线，结论属于源码核实，尚未通过运行导出视频验证。

## 原生技术分层

建议 AppKit + Objective-C++ 承载 macOS 窗口与系统接口，保留可拆出的 C++ 业务/几何/格式逻辑。避免为了界面迁移，把所有算法再改写一遍。

```text
Mac 原生界面：菜单栏、选区、工具栏、设置、贴图、OCR、编辑器
                    │
平台无关业务：标注文档、撤销重做、配置模型、拼接、特效时间线
                    │
Mac 平台适配：采集 / 音频 / 输入事件 / 文件 / 剪贴板 / 权限
                    │
ScreenCaptureKit → 标注与键鼠统一合成 → MP4 / GIF / WebP / APNG
```

原版头文件直接引用 `HWND`、`RECT`、D2D、WinRT JSON 等类型，不能仅移动文件目录就称为共享。提取共享逻辑需要对应的适配边界和原版回归验证；在依赖不可构建时，不贸然改动 Windows 业务文件。

### 录制必须满足的技术约束

1. 预览和最终文件读取同一份标注及键鼠状态；不能只在桌面叠一层、导出时没有效果。
2. 明确排除工具栏、选择边框和预览特效窗，再合成一次标注/特效，避免双重波纹和递归放大镜。
3. MP4 与所有动图格式走相同合成链路，不能只为 MP4 实现标注。
4. 标注窗切穿透只改变输入接收，不清空标注、不暂停采集、不吞掉被录应用操作。
5. 屏幕全局坐标、AppKit 坐标、Retina 逻辑点、录制像素坐标明确转换；覆盖跨屏和负坐标。
6. 暂停/恢复统一重基媒体时间戳，音频、动画时长与视频一致；停止后完整收尾编码，取消清理临时文件。
7. Mac 权限按能力申请：屏幕录制、输入监控、麦克风、必要的辅助功能；权限拒绝/撤回必须有可恢复状态。遵循系统安全输入限制。
8. 系统版本、Apple Silicon/Intel、HDR、编码器支持必须有明确支持矩阵。最低系统版本需结合所需 ScreenCaptureKit 音频等 API 确定，不能默认所有 Mac 都兼容。

## 开源键鼠方案核实

这些方案是备选参考；按用户要求，本移植优先延续 SnowAir 原版交互，不新增外置依赖。

| 项目 | 核实到的能力 | 许可证与适用性 |
| --- | --- | --- |
| [Keyviz](https://github.com/mulaRahul/keyviz) | 当前 README 提供 Windows/macOS 安装方式，显示键盘、点击、滚轮、组合鼠标动作，可调外观和动画 | GPL-3.0；可独立试用或参考行为，直接合并源码需按其许可证处理 |
| [KeyCastr](https://github.com/keycastr/keycastr) | macOS 原生键盘提示，可显示鼠标点击，支持修饰键筛选 | BSD-3-Clause；适合参考 Mac 事件监听与显示方式 |
| [libuiohook](https://github.com/kwhat/libuiohook) | C 接口的 Windows/macOS/Linux 全局键鼠事件采集；不是现成特效界面 | `1.2` 分支头文件声明 LGPL-3.0-or-later；若采用需保留相应授权义务 |
| [KeyCastOW](https://github.com/brookhong/KeyCastOW) | Windows 轻量按键显示 | README 声明 MIT；不能单独解决 Mac 移植 |
| [input-overlay](https://github.com/univrsal/input-overlay) | OBS 输入可视化；当前 README 提供 Windows/Linux 支持 | 根许可证识别为 GPL-2.0，依赖还含其他许可证；不作为此项目的 Mac 直接集成方案 |

核实来源为上述项目当前 README、GitHub 元数据及 libuiohook 的头文件与 `COPYING.LESSER.md`；没有在本机安装或运行这些工具，也没有引入其源码。

## 实施与完成判定

阶段是内部施工顺序，不是允许删功能的交付边界：

1. 锁定原版功能和设置/命令清单，建立可运行的 Windows 行为参考，确认 Mac 构建与验收环境。
2. 建立原生应用和平台接口，打通采集、音频、全部编码格式、完整标注工具与穿透。
3. 对齐截图/长截图/贴图/演示/OCR/翻译/剪贴板/图片编辑及其输出。
4. 对齐设置、快捷键、历史、插件、更新与原版完整交互。
5. Windows 回归、Mac 全矩阵验收、签名/公证/安装包；逐条关闭功能差异后才称完整适配。

当前尚未进入已验证实现阶段。待解决事项：Mac 编译/运行环境；Windows 兼容层的完整功能回归；未公开插件在 Mac 上的实现或替代路径。
