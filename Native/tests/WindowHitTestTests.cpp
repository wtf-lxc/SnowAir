#include <include/Ling.h>
#include <stdexcept>
#include <iostream>
static void check(bool value) { if(!value) throw std::runtime_error("window hit test regression"); }
class CustomWindow : public Ling::WinBase {
    LRESULT onHitTest(POINT) override { return HTTRANSPARENT; }
};
int main() {
    check(Ling::init());
    {
        Ling::WinBase window;
        window.setSize(880,600); window.setPosition(100,100);
        window.createNativeWindow(0,WS_OVERLAPPEDWINDOW);
        RECT rect{}; check(GetWindowRect(window.hwnd,&rect));
        const auto at=[&](int x,int y) { return SendMessageW(window.hwnd,WM_NCHITTEST,0,MAKELPARAM(x,y)); };
        const UINT dpi=GetDpiForWindow(window.hwnd);
        const int border=GetSystemMetricsForDpi(SM_CYFRAME,dpi)+GetSystemMetricsForDpi(SM_CXPADDEDBORDER,dpi);
        check(at(rect.left+100,rect.top+border+GetSystemMetricsForDpi(SM_CYCAPTION,dpi)/2)==HTCAPTION);
        check(at(rect.left+1,(rect.top+rect.bottom)/2)==HTLEFT);
        POINT client{200,200}; check(ClientToScreen(window.hwnd,&client));
        check(at(client.x,client.y)==HTCLIENT);
        window.close();
    }
    {
        CustomWindow window;
        window.setSize(400,300); window.createNativeWindow(0,WS_POPUP);
        check(SendMessageW(window.hwnd,WM_NCHITTEST,0,MAKELPARAM(100,100))==HTTRANSPARENT);
        window.close();
    }
    Ling::dispose();
    std::cout << "PASS: native caption drag, resize, client area and custom popup override\n";
}
