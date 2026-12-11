cmake_minimum_required(VERSION 3.24)
project(SnowAir LANGUAGES C CXX RC)
if(NOT WIN32 OR NOT MSVC)
  message(FATAL_ERROR "Windows MSVC build only. macOS is a separate port.")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:/utf-8>)
add_compile_definitions(UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
include(FetchContent)
FetchContent_Declare(webp GIT_REPOSITORY https://github.com/webmproject/libwebp.git GIT_TAG 4fa21912338357f89e4fd51cf2368325b59e9bd9)
FetchContent_Declare(zxing GIT_REPOSITORY https://github.com/zxing-cpp/zxing-cpp.git GIT_TAG 287c85df6f961c8efbfb5ffd736cd9457b8b890e)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/deps/libwebp/CMakeLists.txt")
  set(FETCHCONTENT_SOURCE_DIR_WEBP "${CMAKE_CURRENT_SOURCE_DIR}/deps/libwebp")
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/deps/zxing-cpp-311/CMakeLists.txt")
  set(FETCHCONTENT_SOURCE_DIR_ZXING "${CMAKE_CURRENT_SOURCE_DIR}/deps/zxing-cpp-311")
endif()
foreach(opt ANIM_UTILS CWEBP DWEBP GIF2WEBP IMG2WEBP VWEBP WEBPINFO WEBPMUX EXTRAS)
  set(WEBP_BUILD_${opt} OFF CACHE BOOL "" FORCE)
endforeach()
set(WEBP_LINK_STATIC ON CACHE BOOL "" FORCE)
set(ZXING_WRITERS OFF CACHE STRING "" FORCE)
set(ZXING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ZXING_C_API OFF CACHE BOOL "" FORCE)
set(ZXING_LINK_CPP_STATICALLY ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(webp zxing)
file(GLOB_RECURSE YOGA_SOURCES CONFIGURE_DEPENDS vendor/Ling/yoga/*.cpp)
add_library(Yoga STATIC ${YOGA_SOURCES})
target_include_directories(Yoga PUBLIC vendor/Ling)
file(GLOB LING_SOURCES CONFIGURE_DEPENDS vendor/Ling/src/*.cpp)
add_library(Ling STATIC ${LING_SOURCES})
target_include_directories(Ling PUBLIC vendor/Ling PRIVATE vendor/Ling/src)
target_compile_options(Ling PRIVATE /GR-)
target_precompile_headers(Ling PRIVATE vendor/Ling/src/pch.h)
target_link_libraries(Ling PUBLIC Yoga d2d1 dwrite d3d11 dxgi dwmapi shcore shlwapi runtimeobject windowsapp imm32)
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/../images/About.png" "${CMAKE_CURRENT_BINARY_DIR}/resources/About.png" COPYONLY)
add_executable(SnowAir WIN32
  Src/App.cpp
  Src/Plugin/PluginHost.cpp
  Src/CommandKeys.cpp
  Src/Export/ImageExport.cpp
  Src/Export/PdfWriter.cpp
  Src/Export/PptxWriter.cpp
  Src/History.cpp
  Src/RecordingNotice.cpp
  Src/Lang.cpp
  Src/main.cpp
  Src/SelfTest.cpp
  Src/Net/HttpClient.cpp
  Src/Ocr/OcrModelManager.cpp
  Src/Ocr/OcrRuntimeManager.cpp
  Src/Ocr/OcrService.cpp
  Src/Ocr/LwPpOcrEngine.cpp
  Src/Ocr/SystemOcr.cpp
  Src/Ocr/ClipboardOcr.cpp
  Src/pch.cpp
  Src/Setting.cpp
  Src/Security/FowStore.cpp
  Src/Security/DesktopFileAccess.cpp
  Src/Shape/AnnotCursor.cpp
  Src/Shape/ArrowPoly.cpp
  Src/Shape/FreehandStroke.cpp
  Src/Shape/LaserStroke.cpp
  Src/Shape/RoundBox.cpp
  Src/Shape/PatinaEffect.cpp
  Src/Shape/ShapeArea.cpp
  Src/Shape/ShapeArrow.cpp
  Src/Shape/ShapeBase.cpp
  Src/Shape/ShapeEllipse.cpp
  Src/Shape/ShapeHighlight.cpp
  Src/Shape/ShapeLine.cpp
  Src/Shape/ShapeMosaic.cpp
  Src/Shape/ShapeNumber.cpp
  Src/Shape/ShapePatina.cpp
  Src/Shape/ShapePen.cpp
  Src/Shape/ShapeLink.cpp
  Src/Shape/ShapeRect.cpp
  Src/Shape/ShapeText.cpp
  Src/Shape/ShapeWatermark.cpp
  Src/Tip.cpp
  Src/Tool/PropSlider.cpp
  Src/Tool/ToolbarChrome.cpp
  Src/Tool/ToolbarWindow.cpp
  Src/Tool/ToolbarStore.cpp
  Src/Tool/ToolCap.cpp
  Src/Tool/ToolColorPanel.cpp
  Src/Tool/ToolLong.cpp
  Src/Tool/ToolNestedPanel.cpp
  Src/Tool/ToolOcr.cpp
  Src/Tool/ToolQrcode.cpp
  Src/Tool/ToolOcrCompare.cpp
  Src/Tool/ToolPicker.cpp
  Src/Tool/ToolSub.cpp
  Src/Tool/ToolVideo.cpp
  Src/Translate/BergamotEngine.cpp
  Src/Translate/DictLookup.cpp
  Src/Translate/DictPopup.cpp
  Src/Translate/FreeWebTranslate.cpp
  Src/Translate/TranslateModelManager.cpp
  Src/Translate/TranslateService.cpp
  Src/Tray.cpp
  Src/TrayIcon.cpp
  Src/Update.cpp
  Src/Image/AnimatedImage.cpp
  Src/Image/WebpCodec.cpp
  Src/Util.cpp
  Src/ThirdParty/fpng/fpng.cpp
  Src/SingleInstance.cpp
  Src/Win/AnnotHost.cpp
  Src/Win/CapLong.cpp
  Src/Win/CaptureEsc.cpp
  Src/Win/CaptureShield.cpp
  Src/Win/CapVideo.cpp
  Src/Win/CutMask.cpp
  Src/Win/HotkeyHook.cpp
  Src/Win/KeyCapture.cpp
  Src/Win/ScreenCapture.cpp
  Src/Win/SettingWidgets.cpp
  Src/Win/WinCap.cpp
  Src/Win/WinCapTrail.cpp
  Src/Win/WinClipboard.cpp
  Src/Win/WinQuickTranslate.cpp
  Src/Win/ClipTagWindow.cpp
  Src/Win/ClipPin.cpp
  Src/Win/WinPin.cpp
  Src/Win/PinMenu.cpp
  Src/Win/ImageEditCollage.cpp
  Src/Win/ImageEditAnnot.cpp
  Src/Win/ImageEditMerge.cpp
  Src/Win/WinImageEdit.cpp
  Src/Win/WinSetting.cpp
  Src/Win/WinSettingAbout.cpp
  Src/Win/WinSettingAppearance.cpp
  Src/Win/WinSettingFeatures.cpp
  Src/Win/WinSettingHistory.cpp
  Src/Win/WinSettingHotkeys.cpp
  Src/Win/WinSettingSystemKeys.cpp
  Src/Win/WinSettingPlugins.cpp
  Src/Win/WinSettingQuickTranslate.cpp
  Src/Win/cgif/cgif.c
  Src/Win/cgif/cgif_raw.c
  Src/Win/cgif/cgif_rgb.c
  Src/Res/Resource.rc
  Src/Res/SnowAir.manifest
)
target_include_directories(SnowAir PRIVATE . Src Src/Res "${CMAKE_CURRENT_BINARY_DIR}/resources" "${webp_SOURCE_DIR}/src" "${zxing_SOURCE_DIR}/core/src" "${zxing_BINARY_DIR}/core")
target_compile_definitions(SnowAir PRIVATE SNOWAIR_LITE)
target_compile_options(SnowAir PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/GR-> $<$<COMPILE_LANGUAGE:CXX>:/bigobj>)
target_precompile_headers(SnowAir PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/Src/pch.h>")
target_link_libraries(SnowAir PRIVATE Ling webp libwebpmux webpdemux ZXing dwmapi shcore uxtheme windowsapp comctl32 comdlg32 windowscodecs imm32 version mf mfreadwrite mfplat mfuuid avrt ntdll userenv uiautomationcore oleacc kernel32 user32 gdi32 winspool advapi32 shell32 ole32 oleaut32 uuid)
set_target_properties(SnowAir PROPERTIES OUTPUT_NAME "SnowAir-Compat-0.1.32.15")

include(CTest)
if(BUILD_TESTING)
  target_sources(SnowAir PRIVATE tests/AppIntegration.cpp)
  set_property(SOURCE Src/main.cpp APPEND PROPERTY COMPILE_DEFINITIONS SNOWAIR_APP_INTEGRATION_TESTS)
  add_executable(DesktopFileAccessTests tests/DesktopFileAccessTests.cpp Src/Security/DesktopFileAccess.cpp)
  target_link_libraries(DesktopFileAccessTests PRIVATE shell32 ole32 advapi32 user32)
  add_test(NAME DesktopFileAccess COMMAND DesktopFileAccessTests)
  set_tests_properties(DesktopFileAccess PROPERTIES TIMEOUT 20)
  add_executable(WindowHitTestTests tests/WindowHitTestTests.cpp)
  target_precompile_headers(WindowHitTestTests PRIVATE vendor/Ling/src/pch.h)
  target_compile_options(WindowHitTestTests PRIVATE /GR-)
  target_link_libraries(WindowHitTestTests PRIVATE Ling version)
  add_test(NAME WindowNativeHitTest COMMAND WindowHitTestTests)
  set_tests_properties(WindowNativeHitTest PROPERTIES TIMEOUT 20)
  add_executable(AnimationQualityTests tests/AnimationQualityTests.cpp Src/Win/cgif/cgif.c Src/Win/cgif/cgif_raw.c Src/Win/cgif/cgif_rgb.c)
  add_executable(GifEncoderTests tests/GifEncoderTests.cpp Src/Win/cgif/cgif.c Src/Win/cgif/cgif_raw.c Src/Win/cgif/cgif_rgb.c)
  target_link_libraries(GifEncoderTests PRIVATE windowscodecs ole32)
  add_test(NAME GifEncoderFailures COMMAND GifEncoderTests)
  set_tests_properties(GifEncoderFailures PROPERTIES TIMEOUT 20)
  target_link_libraries(AnimationQualityTests PRIVATE windowscodecs ole32)
  add_test(NAME AnimationNativeQuality COMMAND AnimationQualityTests)
  set_tests_properties(AnimationNativeQuality PROPERTIES TIMEOUT 30)
  add_executable(RecordingTimingTests tests/RecordingTimingTests.cpp)
  add_test(NAME RecordingTiming COMMAND RecordingTimingTests)
  add_executable(MediaWriterSmoke tests/MediaWriterSmoke.cpp)
  target_link_libraries(MediaWriterSmoke PRIVATE mfplat mfreadwrite mfuuid ole32)
  add_test(NAME MediaWriterSilentMp4 COMMAND MediaWriterSmoke)
  set_tests_properties(MediaWriterSilentMp4 PROPERTIES TIMEOUT 30)
endif()

if(BUILD_TESTING)
  add_executable(MediaWriterLifecycleTests tests/MediaWriterLifecycleTests.cpp)
  target_link_libraries(MediaWriterLifecycleTests PRIVATE mfplat mfreadwrite mfuuid ole32)
  add_test(NAME MediaWriterLifecycle COMMAND MediaWriterLifecycleTests)
  set_tests_properties(MediaWriterLifecycle PROPERTIES TIMEOUT 15)
endif()
