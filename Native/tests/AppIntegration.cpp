#include "pch.h"
#include "App.h"
#include "Setting.h"
#include "Util.h"
#include "Win/WinSetting.h"
#include "Win/WinCap.h"
#include "Win/WinPin.h"
#include "Win/CapVideo.h"
#include "Tool/ToolVideo.h"
#include "Tool/ToolCap.h"
#include "Tool/ToolSub.h"
#include "History.h"
#include "Shape/ShapeBase.h"
#include "Shape/ShapeRect.h"
#include "Shape/ShapeEllipse.h"
#include "Shape/ShapeArrow.h"
#include "Win/CutMask.h"
#include "Win/CaptureEsc.h"
#include "RecordingNotice.h"
#include <fstream>
#include <wincodec.h>
#include <dwmapi.h>

// Opt-in interactive regression, never run by ordinary CTest: it briefly shows
// a synthetic recording surface and replaces the clipboard. Use an isolated
// SNOWAIR_DATA_DIR, --auto-quit=true --enter=settings --verify-workflow=record.
namespace {
std::ofstream report;
UINT_PTR timer = 0;
int phase = 0, attempts = 0, failures = 0;
ULONGLONG started = 0;
HWND pattern = nullptr;
bool alternate = false;
DWORD clipboardBefore = 0;
HWND recordingHwnd = nullptr;
bool queueAfterFinish = false;
bool failureWorkflow() {
    const auto mode = Ling::App::get()->args[L"--verify-workflow"];
    return mode == L"record-failure" || mode == L"record-cancel-failure";
}
void log(const std::string& line) {
    if(line.starts_with("FAIL ")) ++failures;
    report << line << std::endl;
}
template<class T> void checkFreshShape(AnnotHost* host, const char* name) {
    // Reuse nonzero memory deliberately: an uninitialized undo flag can otherwise
    // appear correct on a zero-filled heap and fail only in a later session.
    alignas(T) unsigned char storage[sizeof(T)];
    memset(storage,0xa5,sizeof(storage));
    auto* shape=new(storage) T(host);
    unsigned char undoBytes[sizeof(bool)]{};
    memcpy(undoBytes,&shape->isUndo,sizeof(bool));
    bool visible=true;
    for(auto byte:undoBytes) visible=visible && byte==0;
    log(std::string(visible ? "PASS fresh visible " : "FAIL fresh visible ")+name);
    shape->~T();
}
Ling::Button* findButton(Ling::Node* node,const std::wstring& id) {
    if(!node) return nullptr;
    if(node->id==id && (node->typeMask() & Ling::Button::kTag)) return static_cast<Ling::Button*>(node);
    for(auto& child:node->children) if(auto* b=findButton(child.get(),id)) return b;
    return nullptr;
}
void checkRectInteraction(WinCap* cap) {
    auto check=[](bool ok,const char* name) { log(std::string(ok ? "PASS " : "FAIL ")+name); };
    auto* outer=cap->history->shapes.front().get();
    cap->shapeHover=outer;
    const auto before=outer->editSnapshot();
    const float l=before[0],t=before[1],r=before[2],b=before[3],d=cap->dpi;
    outer->mouseMove((l+r)/2,(t+b)/2);
    check(outer->hoverDraggerIndex==-1,"hollow interior stays available for drawing");
    outer->mouseMove(l+14*d,t+14*d);
    check(outer->hoverDraggerIndex==-1,"corner-radius area does not steal drawing");
    outer->mouseMove(r+12*d,t-12*d);
    check(outer->hoverDraggerIndex==-1,"invisible rotation ring does not steal drawing");
    outer->mouseMove(l+(r-l)*0.25f,t);
    check(outer->hoverDraggerIndex==8,"rectangle stroke moves instead of resizing");
    const D2D1_POINT_2F handles[]={{l,t},{(l+r)/2,t},{r,t},{r,(t+b)/2},{r,b},{(l+r)/2,b},{l,b},{l,(t+b)/2}};
    bool handlesOk=true;
    for(int i=0;i<8;++i) { outer->mouseMove(handles[i].x,handles[i].y); handlesOk=handlesOk && outer->hoverDraggerIndex==i; }
    check(handlesOk,"eight resize handles");
    const auto drag=[&](POINT a,POINT z) {
        // This test feeds client events without moving the user's actual cursor.
        // Separate gestures so the global-cursor double-click detector cannot
        // mistake distinct recorded positions for a physical double click.
        Sleep(GetDoubleClickTime()+1);
        cap->onMouseMove(a); cap->onMouseDown(a,false); cap->onMouseMove(z); cap->onMouseUp(z,false);
    };
    drag(POINT{LONG(l+60),LONG(t+40)},POINT{LONG(l+130),LONG(t+80)});
    check(cap->history->shapes.size()==2 && outer->editSnapshot()==before,"draw nested rectangle without moving outer frame");
    if(cap->history->shapes.size()!=2) return;
    drag(POINT{LONG(l+40),LONG(t)},POINT{LONG(l+50),LONG(t+15)});
    const auto moved=outer->editSnapshot();
    check(moved[0]==l+10 && moved[1]==t+15 && moved[2]==r+10 && moved[3]==b+15,"drag stroke moves frame without resizing");
    drag(POINT{LONG(moved[2]),LONG(moved[3])},POINT{LONG(moved[2]+20),LONG(moved[3]+10)});
    const auto resized=outer->editSnapshot();
    check(resized[0]==moved[0] && resized[1]==moved[1] && resized[2]==moved[2]+20 && resized[3]==moved[3]+10 && resized[4]==0,"resize keeps opposite corner and angle fixed");
    cap->toolCap->cancelSelect();
    cap->shapeHover=outer;
    outer->mouseMove(resized[0]+14*d,resized[1]+14*d);
    check(outer->hoverDraggerIndex==10,"corner editing retained outside drawing mode");
    outer->mouseMove(resized[2]+12*d,resized[1]-12*d);
    check(outer->hoverDraggerIndex==9,"rotation retained outside drawing mode");
}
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
// Sample a white pin over our own solid-color window after DWM has composited it.
void checkPinHoverOpacity(WinPin* pin) {
    RECT r{};
    GetWindowRect(pin->hwnd, &r);
    HWND backdrop = CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
        L"STATIC", L"", WS_POPUP | SS_BLACKRECT, r.left, r.top, r.right - r.left, r.bottom - r.top,
        nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!backdrop) { log("FAIL opacity backdrop"); return; }
    SetWindowPos(backdrop, pin->hwnd, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    UpdateWindow(backdrop);
    auto brightness = [&]() {
        pin->refresh();
        UpdateWindow(pin->hwnd);
        // Let the compositor submit this surface while the test timer owns the UI thread.
        for (int i = 0; i < 12; ++i) {
            MSG msg{};
            while (PeekMessageW(&msg, nullptr, WM_USER, 0xffff, PM_REMOVE)) DispatchMessageW(&msg);
            DwmFlush();
        }
        HDC screen = GetDC(nullptr);
        COLORREF pixel = GetPixel(screen, r.left + 120, r.top + 80);
        ReleaseDC(nullptr, screen);
        return pixel == CLR_INVALID ? -1 : int(GetRValue(pixel));
    };
    pin->hide();
    const int background = brightness();
    pin->show();
    pin->setOpacityPercent(100);
    const int opaque = brightness();
    log("background/opaque reference=" + std::to_string(background) + "/" + std::to_string(opaque));
    for (int percent : {25, 50}) {
        pin->setOpacityPercent(percent);
        SendMessageW(pin->hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(120, 80));
        const int hovered = brightness();
        SendMessageW(pin->hwnd, WM_MOUSELEAVE, 0, 0);
        const int outside = brightness();
        const int expected = background + ((opaque - background) * percent + 50) / 100;
        bool ok = background >= 0 && opaque - background > 60 && std::abs(hovered - expected) <= 4 && std::abs(outside - expected) <= 4;
        log(std::string(ok ? "PASS " : "FAIL ") + "composited pin at " + std::to_string(percent)
            + "% inside/outside=" + std::to_string(hovered) + "/" + std::to_string(outside));
    }
    pin->setOpacityPercent(100);
    DestroyWindow(backdrop);
}
void checkPinWheel(WinPin* pin) {
    POINT point{32, 32};
    auto wheel = [&](short delta, bool ctrl = false) {
        POINT screen = point;
        ClientToScreen(pin->hwnd, &screen);
        SendMessageW(pin->hwnd, WM_MOUSEWHEEL, MAKEWPARAM(ctrl ? MK_CONTROL : 0, delta), MAKELPARAM(screen.x, screen.y));
    };
    BYTE savedKeys[256]{}, keyState[256]{};
    GetKeyboardState(savedKeys);
    memcpy(keyState, savedKeys, sizeof(keyState));
    keyState[VK_CONTROL] = 0x80;
    SetKeyboardState(keyState); // Current test thread only.
    pin->setOpacityPercent(100);
    const float originalScale = pin->scale;
    wheel(-120, true);
    bool opacityOk = pin->getOpacityPercent() == 95;
    for (int i = 0; i < 120; ++i) wheel(-1, true);
    opacityOk &= pin->getOpacityPercent() == 90;
    wheel(120, true);
    opacityOk &= pin->getOpacityPercent() == 95;
    wheel(-2400, true);
    opacityOk &= pin->getOpacityPercent() == 10;
    wheel(2400, true);
    opacityOk &= pin->getOpacityPercent() == 100 && pin->scale == originalScale;
    log(opacityOk ? "PASS Ctrl wheel opacity, fractional deltas and limits" : "FAIL Ctrl wheel opacity");
    keyState[VK_CONTROL] = 0;
    SetKeyboardState(keyState);
    for (int action : {0, 1}) {
        Setting::get()->setPinWheelAction(action);
        auto originalSize = [&]() {
            RECT rect{};
            GetClientRect(pin->hwnd, &rect);
            return pin->scale == 1.f && rect.right == 600 && rect.bottom == 300;
        };
        wheel(-60);
        bool zoomOk = pin->scale < 1.f;
        wheel(120);
        zoomOk &= originalSize();
        wheel(60);
        zoomOk &= pin->scale > 1.f;
        wheel(-120);
        zoomOk &= originalSize();
        wheel(-120);
        zoomOk &= pin->scale < 1.f;
        wheel(120);
        zoomOk &= originalSize();
        log(std::string(zoomOk ? "PASS " : "FAIL ") + "original pixel size from both directions, zoom mode " + std::to_string(action));
    }
    Setting::get()->setPinWheelAction(0);
    SetKeyboardState(savedKeys);
}
void checkPinInteraction() {
    Setting::get()->setPinWheelAction(0);
    Setting::get()->setPinAutoOcr(false);
    std::vector<BYTE> pixels(600 * 300 * 4, 255);
    auto* pin = WinPin::initFromData(100, 100, 600, 300, pixels);
    if (!pin) { log("FAIL create pin"); return; }
    const HWND window = pin->hwnd;
    checkPinHoverOpacity(pin);
    checkPinWheel(pin);
    const LONG center = std::lround(26 * pin->dpi);
    const LONG width = std::lround(pin->w);
    bool dragOk = true;
    for (LONG x : {center, width - center - LONG(std::lround(40 * pin->dpi)), width - center}) {
        SendMessageW(window, WM_MOUSEMOVE, 0, MAKELPARAM(x, center));
        SendMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, center));
        dragOk &= GetCapture() == window;
        SendMessageW(window, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(x + 15, center));
        SendMessageW(window, WM_LBUTTONUP, 0, MAKELPARAM(x, center));
        dragOk &= IsWindow(window) && !pin->isEditing();
    }
    log(dragOk ? "PASS drag at former hover icons" : "FAIL former icons intercept input");
    for (int percent : {20, 10, 8}) {
        const float steps = std::log((percent / 100.f) / pin->scale) / std::log(1.1f);
        pin->onMouseWheel(POINT{0, 0}, steps * 60.f * pin->dpi);
        RECT client{};
        GetClientRect(window, &client);
        bool ok = client.right == 6 * percent && client.bottom == 3 * percent;
        for (LONG y : {0L, client.bottom / 2, client.bottom - 1}) {
            for (LONG x : {0L, client.right / 2, client.right - 1}) {
                POINT pt{x, y};
                ClientToScreen(window, &pt);
                ok &= SendMessageW(window, WM_NCHITTEST, 0, MAKELPARAM(pt.x, pt.y)) == HTCLIENT;
                RECT before{}, after{};
                GetWindowRect(window, &before);
                SendMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
                ok &= GetCapture() == window;
                SendMessageW(window, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(x + 17, y + 9));
                SendMessageW(window, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
                GetWindowRect(window, &after);
                OffsetRect(&before, 17, 9);
                ok &= EqualRect(&before, &after) && GetCapture() != window;
            }
        }
        log(std::string(ok ? "PASS " : "FAIL ") + "nine pin drag origins at " + std::to_string(percent) + "%");
    }
    auto doubleClick = [window]() {
        for (int i = 0; i < 2; ++i) {
            SendMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(10, 10));
            if (IsWindow(window)) SendMessageW(window, WM_LBUTTONUP, 0, MAKELPARAM(10, 10));
        }
    };
    Setting::get()->setPinDoubleClickAction(0);
    doubleClick();
    RECT thumb{};
    GetClientRect(window, &thumb);
    log(IsWindow(window) && thumb.right == thumb.bottom ? "PASS double-click enters thumbnail" : "FAIL thumbnail");
    Setting::get()->setPinDoubleClickAction(1);
    doubleClick();
    log(!IsWindow(window) ? "PASS double-click closes pin" : "FAIL close pin");
}
void finish() {
    KillTimer(nullptr,timer);
    if(pattern) { DestroyWindow(pattern); pattern=nullptr; }
    report.close();
    Ling::App::get()->quit(failures);
}
void CALLBACK tick(HWND,UINT,UINT_PTR,DWORD) {
    try {
        if(++attempts>100) { log("FAIL workflow timeout"); finish(); return; }
        auto* app=Ling::App::get();
        if (phase == 3) {
            log(queueAfterFinish ? "PASS dispatcher continues after failure" : "FAIL dispatcher blocked");
            log(!WinCap::get() && !IsWindow(recordingHwnd) ? "PASS recording session destroyed" : "FAIL session retained");
            log(GetCapture() == nullptr ? "PASS mouse capture released" : "FAIL mouse capture retained");
            log(!CaptureEsc::isOwner(recordingHwnd) ? "PASS recording Escape released" : "FAIL Escape retained");
            bool modal = false;
            EnumThreadWindows(GetCurrentThreadId(), [](HWND w, LPARAM p) -> BOOL {
                wchar_t name[80]{}; GetClassNameW(w, name, 80);
                if (IsWindowVisible(w) && wcscmp(name, L"#32770") == 0) *reinterpret_cast<bool*>(p) = true;
                return TRUE;
            }, reinterpret_cast<LPARAM>(&modal));
            log(!modal ? "PASS no modal error window" : "FAIL modal error window");
            log(GetClipboardSequenceNumber() == clipboardBefore ? "PASS failed recording preserves clipboard" : "FAIL clipboard changed");
            std::ifstream input(RecordingNotice::logPath(), std::ios::binary);
            std::string contents((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
            const bool cancelled = app->args[L"--verify-workflow"] == L"record-cancel-failure";
            log(cancelled ? (contents.empty() ? "PASS cancel has no error notification" : "FAIL cancel reported error")
                : (contents.find(winrt::to_string(L"创建动图临时文件")) != std::string::npos ? "PASS actual file-open failure logged" : "FAIL error log missing"));
            finish(); return;
        }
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
            if (app->args[L"--verify-workflow"] == L"pin-interaction") {
                checkPinInteraction(); finish(); return;
            }
            WinSetting::dispose();
            if (failureWorkflow()) {
                // Keep pumping after WinCap closes so queued cleanup/notification is tested.
                app->args[L"--auto-quit"] = L"false";
                clipboardBefore = GetClipboardSequenceNumber();
            }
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
            if(app->args[L"--verify-workflow"]==L"annotation" || app->args[L"--verify-workflow"]==L"rect-interaction") {
                auto* rectButton=cap->toolCap ? findButton(cap->toolCap->body.get(),L"rect") : nullptr;
                if(!rectButton) { log("FAIL rectangle button absent"); finish(); return; }
                rectButton->onClick(rectButton);
                log("selected="+winrt::to_string(cap->getCurToolId())+" live="+std::to_string(cap->isAnnotating()));
                checkFreshShape<ShapeRect>(cap,"rectangle");
                checkFreshShape<ShapeEllipse>(cap,"ellipse");
                checkFreshShape<ShapeArrow>(cap,"arrow");
                std::vector<BYTE> baseline,drawn,undone,redone;
                D2D1_SIZE_U size{};
                const auto crop=cap->cutMask->maskRect;
                const bool baseOk=cap->getAnnotPixels(baseline,size,&crop);
                const POINT from{160-cap->x,150-cap->y}, to{390-cap->x,280-cap->y};
                cap->onMouseDown(from,false);
                log("after down shapes="+std::to_string(cap->history ? cap->history->shapes.size() : 0));
                cap->onMouseMove(to);
                cap->onMouseUp(to,false);
                if(cap->history) for(auto& shape:cap->history->shapes) {
                    auto r=shape->bounds();
                    log("bounds="+std::to_string(r.left)+","+std::to_string(r.top)+","+std::to_string(r.right)+","+std::to_string(r.bottom));
                }
                log(cap->hasAnnotShapes() ? "PASS rectangle created" : "FAIL rectangle missing");
                const bool drawOk=cap->getAnnotPixels(drawn,size,&crop);
                log(baseOk && drawOk && drawn!=baseline ? "PASS rendered rectangle pixels" : "FAIL rendered rectangle pixels");
                cap->history->undo();
                const bool undoOk=cap->getAnnotPixels(undone,size,&crop);
                log(undoOk && undone==baseline ? "PASS undo removes rectangle" : "FAIL undo pixels");
                cap->history->redo();
                const bool redoOk=cap->getAnnotPixels(redone,size,&crop);
                log(redoOk && redone==drawn && drawn!=baseline ? "PASS redo restores rectangle" : "FAIL redo pixels");
                if(app->args[L"--verify-workflow"]==L"rect-interaction") {
                    checkRectInteraction(cap);
                    cap->getAnnotPixels(redone,size,&crop);
                }
                if(redoOk) Util::saveToFile((Setting::get()->getDataPath()/L"rectangle-result.png").wstring(),size.width,size.height,redone.data());
                if(app->args[L"--hold"]==L"true") { KillTimer(nullptr,timer); log("holding for visual inspection"); return; }
                cap->close(); finish(); return;
            }
            cap->startVideo();
            const bool selected=cap->runCommand(L"cmd_toggle_gif");
            const bool recording=cap->runCommand(L"cmd_record_toggle");
            recordingHwnd = cap->hwnd;
            log(selected && recording ? "PASS recording commands handled" : "FAIL recording commands");
            started=GetTickCount64(); phase=2; return;
        }
        alternate=!alternate; InvalidateRect(pattern,nullptr,FALSE); UpdateWindow(pattern);
        if(GetTickCount64()-started<2200) return;
        auto* cap=WinCap::get();
        if(!cap) { log("FAIL recording session lost"); finish(); return; }
        log("invoke production finish-to-clipboard");
        if (failureWorkflow()) {
            // Deliberately retain input ownership to verify the completion path releases it.
            SetCapture(cap->hwnd);
            if (app->args[L"--verify-workflow"] == L"record-cancel-failure") cap->close();
            else log(cap->runCommand(L"cmd_done") ? "PASS finish handled" : "FAIL finish ignored");
            app->dq.TryEnqueue([] { queueAfterFinish = true; });
            phase = 3;
            return;
        }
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
int AppIntegrationExitCode(int normalCode) { return failures ? failures : normalCode; }
