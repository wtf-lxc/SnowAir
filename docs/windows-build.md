# Windows 兼容版构建

本 fork 基于公开 Ling 补写兼容层，包含在 `Native/vendor/Ling`。它不是上游未公开的定制框架。原版 Lite 应用源文件及 `SNOWAIR_LITE` 配置保留；macOS 原生工程尚未实现。

## 环境与命令

已验证：Windows x64、MSVC 14.50.35717（编译器 19.50.35741）、Windows SDK 10.0.26100.0、CMake 4.5.1、Ninja 1.13.2。

安装 Visual Studio C++ 桌面开发工具及 SDK，在 x64 Native Tools Command Prompt 中，从仓库根目录执行：

```bat
cmake -S Native -B Native/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build Native/build --parallel 4
ctest --test-dir Native/build --output-on-failure
```

输出：`Native/build/SnowAir-Compat-0.1.32.15.exe`。程序静态链接 CRT，按需插件不内置。原 `.slnx/.vcxproj` 仍引用上游的私有依赖布局，不是本兼容构建入口。

## 依赖来源

| 依赖 | 固定版本 / 提交 | 获取方式 |
| --- | --- | --- |
| Ling / 随附 Yoga | `2ae45005b2863b004b4432bfe85d6e63d7ee44ca` + 本 fork 兼容改动 | 已纳入 `Native/vendor/Ling`；来源 https://github.com/xland/Ling |
| libwebp 1.6.0 | `4fa21912338357f89e4fd51cf2368325b59e9bd9` | CMake 从 https://github.com/webmproject/libwebp 获取 |
| zxing-cpp 3.1.1 | `287c85df6f961c8efbfb5ffd736cd9457b8b890e` | CMake 从 https://github.com/zxing-cpp/zxing-cpp 获取 |

离线构建可预先将上述固定提交放入 `Native/deps/libwebp` 和 `Native/deps/zxing-cpp-311`；CMake 检测到后直接使用。不要用版本未知的目录替代。第三方代码遵循各自许可证。

## 验证范围

- `DesktopFileAccess`：当前桌面账户目录、原文件完整复制、可读取的剪贴板副本、不覆盖已有目标及临时身份恢复。
- `WindowNativeHitTest`：标题栏、缩放边框和内容区命中，以及自绘窗口覆盖逻辑。
- `AnimationNativeQuality`：原始/奇数尺寸、逐像素颜色转换、实际 GIF 编码后通过 WIC 解码核对像素，以及旧分辨率档位兼容。
- `GifEncoderFailures`：实际编码器的逐帧/最终写入失败、初始化失败、零帧失败、首个错误保留，以及两帧动画解码和像素核对。
- `RecordingTiming`：静音补帧及 10 分钟时间累计误差，包含 60 FPS；GIF/WebP 时间戳取整。
- `MediaWriterSilentMp4`：H.264/AAC 写入、完成封装、逐帧解码。
- `MediaWriterLifecycle`：取消不进入 Finalize、完成排空队列、写入及收尾错误返回。

这些测试不代替桌面完整流程、多显示器、音频设备及高分辨率持续录制验收。兼容层尚未完成所有原版功能的实机回归。

测试独立数据目录（不改变未设置此变量时的默认行为）：

```powershell
$env:SNOWAIR_DATA_DIR = 'C:\SnowAir-TestData'
& .\Native\build\SnowAir-Compat-0.1.32.15.exe
```

此环境变量将配置、本机历史和缓存隔离到指定目录。它不会隔离全局热键或单实例标识；测试前应正常退出其他 SnowAir 实例。

## 可选的录制流程回归

启用 `BUILD_TESTING` 时，应用包含显式触发的 `--verify-workflow=record` 诊断入口；它不属于普通 CTest。先创建独立测试目录并配置 GIF 格式、录制输出目录，然后运行：

```powershell
$env:SNOWAIR_DATA_DIR = 'C:\SnowAir-TestData'
& .\Native\build\SnowAir-Compat-0.1.32.15.exe --auto-quit=true --enter=settings --verify-workflow=record
```

该测试短暂显示设置窗口和纯色测试画面，调用真实录制及完成复制代码，**会覆盖系统剪贴板并写入录制文件**，结果写到测试目录 `workflow.log`。只检查程序链路，不代表聊天软件粘贴验收通过。最近一次运行的多帧断言失败，详见 [测试状态](windows-testing.md)。可用 `-DBUILD_TESTING=OFF` 构建不含诊断入口的程序。

矩形标注回归使用同一入口，将参数改成 `--verify-workflow=annotation`。它覆盖矩形按钮回调、拖动事件、像素导出、撤销/重做以及矩形/椭圆/箭头的非零内存初始化。结果写入 `workflow.log` 和 `rectangle-result.png`；失败时进程返回非零状态。此模式不主动写剪贴板。

矩形交互回归使用 `--verify-workflow=rect-interaction`，检查空心框内连续画框、框线移动、8 个缩放控点、固定对角缩放及高级编辑保留。该模式短暂显示测试界面并导出 PNG，不主动改写剪贴板。

录制失败恢复回归使用 `--verify-workflow=record-failure`；取消失败录制使用 `--verify-workflow=record-cancel-failure`。均需要独立 `SNOWAIR_DATA_DIR`、`--auto-quit=true --enter=settings`，配置 GIF 格式，并把子进程的 `TEMP` 和 `TMP` 设置为不存在的测试子目录。测试调用真实录制/完成或取消路径，检查无模态窗口、输入释放、延迟清理、日志和剪贴板保持不变。建议由外部测试启动器设置超时，仅终止它自己启动的测试进程。
