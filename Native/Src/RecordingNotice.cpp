#include "pch.h"
#include "RecordingNotice.h"
#include "Setting.h"
#include "Security/DesktopFileAccess.h"
#include <include/Ling.h>
#include <fstream>

namespace RecordingNotice {
std::filesystem::path logPath() {
    wchar_t isolated[32768]{};
    const auto n = GetEnvironmentVariableW(L"SNOWAIR_DATA_DIR", isolated, 32768);
    if (n && n < 32768 && std::filesystem::path(isolated).is_absolute())
        return std::filesystem::path(isolated) / L"Logs" / L"recording.log";
    auto dir = DesktopFileAccess::knownFolder(FOLDERID_LocalAppData);
    if (!dir.empty()) return dir / L"SnowAir" / L"Logs" / L"recording.log";
    return Setting::get()->getDataPath() / L"Logs" / L"recording.log";
}

void report(const std::wstring& details, const std::wstring& title) {
    // Logging/notification failure must never re-enter the recording UI through a dialog.
    std::wstring summary = details.substr(0, details.find(L'\n'));
    try {
        const auto path = logPath();
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
        std::ofstream out(path, std::ios::binary | std::ios::app);
        SYSTEMTIME now{}; GetLocalTime(&now);
        wchar_t stamp[80]{};
        swprintf_s(stamp, L"\n[%04u-%02u-%02u %02u:%02u:%02u] ", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
        out << winrt::to_string(std::wstring(stamp) + title + L"\n" + details + L"\n");
        out.flush();
        summary += out ? L"\n详情已写入：" + path.wstring() : L"\n错误日志写入失败。";
    } catch (...) { summary += L"\n错误日志写入失败。"; }
    OutputDebugStringW(details.c_str());
    if (auto* app = Ling::App::get()) {
        // Execute after the current finish/cancel handler has returned and closed its windows.
        app->dq.TryEnqueue([title, summary]() {
            if (auto* current = Ling::App::get()) current->notifyTray(title, summary);
        });
    }
}
}
