#pragma once
#include <filesystem>
#include <string>

namespace RecordingNotice {
std::filesystem::path logPath();
// UI thread only. Never creates a modal dialog, activates a window or captures input.
void report(const std::wstring& details, const std::wstring& title = L"SnowAir 录制提示");
}
