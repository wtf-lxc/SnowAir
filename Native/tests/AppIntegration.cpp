#include "pch.h"
#include "App.h"
#include "Setting.h"
#include "Util.h"
#include "Win/WinSetting.h"
#include "Win/WinCap.h"
#include "Win/CapVideo.h"
#include "Tool/ToolVideo.h"
#include <fstream>
#include <wincodec.h>

// Opt-in interactive regression, never run by ordinary CTest: it briefly shows
// a synthetic recording surface and replaces the clipboard. Use an isolated
// SNOWAIR_DATA_DIR, --auto-quit=true --enter=settings --verify-workflow=record.
namespace {
std::ofstream report;
UINT_PTR timer = 0;
int phase = 0, attempts = 0;
ULONGLONG started = 0;
HWND pattern = nullptr;
bool alternate = false;
void log(const std::string& line) { report << line << std::endl; }
LRESULT CALLBACK patternProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if(m == WM_PAINT) {
        PAINTSTRUCT p{}; HDC dc = BeginPaint(h,&p);
        RECT r{}; GetClientRect(h,&r);
        auto brush = CreateSolidBrush(alternate ? RGB(35,110,190) : RGB(30,170,100));
        FillRect(dc,&r,brush); DeleteObject(brush);
        SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(255,255,255));
        DrawTextW(dc,L"SnowAir GIF clipboard test",-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        EndPaint(h,&p); return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
void inspectClipboard() {
    if(!Util::openClipboardWithRetry()) { log("FAIL OpenClipboard"); return; }
    for(UINT f=EnumClipboardFormats(0); f; f=EnumClipboardFormats(f)) {
        wchar_t name[256]{}; GetClipboardFormatNameW(f,name,256);
        log("format="+std::to_string(f)+" "+winrt::to_string(name));
    }
    auto drop = static_cast<HDROP>(GetClipboardData(CF_HDROP));
    std::wstring path;
    if(drop && DragQueryFileW(drop,0xffffffff,nullptr,0)==1) {
        path.resize(DragQueryFileW(drop,0,nullptr,0)+1);
        DragQueryFileW(drop,0,path.data(),static_cast<UINT>(path.size()));
        path.resize(path.size()-1);
    }
    CloseClipboard();
    if(path.empty()) { log("FAIL missing recorded file"); return; }
    log("file="+winrt::to_string(path));
    Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
    Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
    auto hr = CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory));
    if(SUCCEEDED(hr)) hr = factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder);
    UINT frames=0; if(SUCCEEDED(hr)) hr=decoder->GetFrameCount(&frames);
    log("frames="+std::to_string(frames)+" hr="+std::to_string(hr));
    log(SUCCEEDED(hr)&&frames>1 ? "PASS animated file readable" : "FAIL animation decode");
}
void finish() {
    KillTimer(nullptr,timer);
    if(pattern) { DestroyWindow(pattern); pattern=nullptr; }
    report.close();
    Ling::App::get()->quit();
}
void CALLBACK tick(HWND,UINT,UINT_PTR,DWORD) {
    try {
        if(++attempts>100) { log("FAIL workflow timeout"); finish(); return; }
        auto* app=Ling::App::get();
        if(phase==0) {
            bool found=false;
            for(auto* w:app->windows) if(w->typeMask() & WinSetting::kTag) {
                RECT r{}; GetWindowRect(w->hwnd,&r);
                const auto dpi=GetDpiForWindow(w->hwnd);
                const int border=GetSystemMetricsForDpi(SM_CYFRAME,dpi)+GetSystemMetricsForDpi(SM_CXPADDEDBORDER,dpi);
                const auto hit=SendMessageW(w->hwnd,WM_NCHITTEST,0,MAKELPARAM(r.left+150,r.top+border+GetSystemMetricsForDpi(SM_CYCAPTION,dpi)/2));
                log(hit==HTCAPTION ? "PASS actual WinSetting caption" : "FAIL actual WinSetting caption");
                found=true; break;
            }
            if(!found) return;
            WinSetting::dispose();
            if(app->args[L"--verify-workflow"]==L"clipboard") {
                log(Util::addRecordedFileToClipboard(app->args[L"--input"]) ? "PASS copy returned true" : "FAIL copy returned false");
                inspectClipboard(); finish(); return;
            }
            WNDCLASSW cls{}; cls.lpfnWndProc=patternProc; cls.hInstance=GetModuleHandleW(nullptr); cls.lpszClassName=L"SnowAirRegressionPattern";
            RegisterClassW(&cls);
            pattern=CreateWindowExW(WS_EX_TOPMOST,cls.lpszClassName,L"SnowAir regression",WS_POPUP|WS_VISIBLE,100,100,360,240,nullptr,nullptr,cls.hInstance,nullptr);
            UpdateWindow(pattern);
            log("begin selection");
            WinCap::beginWithRect(RECT{100,100,460,340}); phase=1; return;
        }
        if(phase==1) {
            auto* cap=WinCap::get(); if(!cap || !cap->hwnd || !IsWindow(cap->hwnd)) return;
            cap->startVideo();
            const bool selected=cap->runCommand(L"cmd_toggle_gif");
            const bool recording=cap->runCommand(L"cmd_record_toggle");
            log(selected && recording ? "PASS recording commands handled" : "FAIL recording commands");
            started=GetTickCount64(); phase=2; return;
        }
        alternate=!alternate; InvalidateRect(pattern,nullptr,FALSE); UpdateWindow(pattern);
        if(GetTickCount64()-started<2200) return;
        auto* cap=WinCap::get();
        if(!cap) { log("FAIL recording session lost"); finish(); return; }
        log("invoke production finish-to-clipboard");
        log(cap->runCommand(L"cmd_done") ? "PASS finish handled" : "FAIL finish ignored");
        inspectClipboard(); finish();
    } catch(const winrt::hresult_error& e) { log("FAIL HRESULT "+std::to_string(e.code().value)); finish(); }
      catch(const std::exception& e) { log(std::string("FAIL ")+e.what()); finish(); }
}
}
void StartAppIntegrationTest() {
    auto* app=Ling::App::get();
    if(!app || !app->args.contains(L"--verify-workflow")) return;
    wchar_t isolated[32768]{};
    if(!GetEnvironmentVariableW(L"SNOWAIR_DATA_DIR",isolated,32768) || app->args[L"--auto-quit"]!=L"true") return;
    report.open(std::filesystem::path(isolated)/L"workflow.log",std::ios::trunc);
    log("integration started");
    timer=SetTimer(nullptr,0,200,tick);
}
