#include "../Src/Win/AnimationFrame.h"
#include "../Src/Win/cgif/cgif.h"
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <vector>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
using Microsoft::WRL::ComPtr;
static void check(bool ok) { if (!ok) throw std::runtime_error("animation quality regression"); }
static void encode(const char* path, int width, int height, std::vector<unsigned char>& rgb) {
    CGIFrgb_Config cfg{};
    cfg.path=path; cfg.width=static_cast<uint16_t>(width); cfg.height=static_cast<uint16_t>(height);
    cfg.genFlags=CGIF_FRAME_GEN_USE_DIFF_WINDOW | CGIF_FRAME_GEN_USE_TRANSPARENCY;
    auto gif=cgif_rgb_newgif(&cfg); check(gif!=nullptr);
    CGIFrgb_FrameConfig frame{};
    frame.fmtChan=CGIF_CHAN_FMT_RGB; frame.pImageData=rgb.data(); frame.delay=10;
    frame.attrFlags=CGIF_RGB_FRAME_ATTR_NO_DITHERING;
    check(cgif_rgb_addframe(gif,&frame)==CGIF_OK);
    check(cgif_rgb_close(gif)==CGIF_OK);
}
int main(int argc, char** argv) {
    // Optional raw BGRA input produces a same-source comparison through the
    // production scaler and GIF encoder. Default fixture has single-pixel detail.
    int width=2441, height=1221;
    std::vector<unsigned char> bgra;
    if(argc==4) {
        width=std::stoi(argv[2]); height=std::stoi(argv[3]);
        check(width>1 && height>1 && width<=65535 && height<=65535);
        bgra.resize(static_cast<size_t>(width)*height*4);
        std::ifstream input(argv[1],std::ios::binary);
        check(static_cast<bool>(input.read(reinterpret_cast<char*>(bgra.data()),bgra.size())));
    } else {
        bgra.resize(static_cast<size_t>(width)*height*4);
        for(int y=0;y<height;y++) for(int x=0;x<width;x++) {
            auto i=(static_cast<size_t>(y)*width+x)*4;
            bgra[i]=static_cast<unsigned char>((x%2)*255);
            bgra[i+1]=static_cast<unsigned char>((y%2)*255);
            bgra[i+2]=static_cast<unsigned char>(((x/13+y/17)%2)*255);
            bgra[i+3]=255;
        }
    }
    for (int option : {AnimationFrame::OriginalResolution, -1, 99}) {
        auto size=AnimationFrame::outputSize(width,height,option);
        check(size.width==width && size.height==height);
    }
    for(int option=0;option<3;option++) {
        auto smallSize=AnimationFrame::outputSize(320,201,option);
        check(smallSize.width==320 && smallSize.height==201);
    }
    auto legacy=AnimationFrame::outputSize(2440,1220,1);
    check(legacy.width==1440 && legacy.height==720);
    std::vector<unsigned char> rgb(static_cast<size_t>(width)*height*3);
    AnimationFrame::bgraToRgbScaled(bgra.data(),width,height,rgb.data(),width,height);
    for(size_t i=0;i<rgb.size()/3;i++) {
        check(rgb[i*3]==bgra[i*4+2] && rgb[i*3+1]==bgra[i*4+1] && rgb[i*3+2]==bgra[i*4]);
    }
    encode("animation-native.gif",width,height,rgb);
    check(SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)));
    {
        ComPtr<IWICImagingFactory> factory;
        check(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))));
        ComPtr<IWICBitmapDecoder> decoder;
        check(SUCCEEDED(factory->CreateDecoderFromFilename(L"animation-native.gif",nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder)));
        ComPtr<IWICBitmapFrameDecode> frame;
        check(SUCCEEDED(decoder->GetFrame(0,&frame)));
        UINT w=0,h=0; check(SUCCEEDED(frame->GetSize(&w,&h))); check(w==width && h==height);
        ComPtr<IWICFormatConverter> converter;
        check(SUCCEEDED(factory->CreateFormatConverter(&converter)));
        check(SUCCEEDED(converter->Initialize(frame.Get(),GUID_WICPixelFormat24bppRGB,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)));
        std::vector<unsigned char> decoded(rgb.size());
        check(SUCCEEDED(converter->CopyPixels(nullptr,width*3,static_cast<UINT>(decoded.size()),decoded.data())));
        // The synthetic fixture uses 8 colors: GIF must preserve every pixel.
        if(argc!=4) check(decoded==rgb);
    }
    CoUninitialize();
    auto size=AnimationFrame::outputSize(width,height,1);
    rgb.resize(static_cast<size_t>(size.width)*size.height*3);
    AnimationFrame::bgraToRgbScaled(bgra.data(),width,height,rgb.data(),size.width,size.height);
    encode("animation-720p.gif",size.width,size.height,rgb);
    std::cout << "PASS: native dimensions, exact RGB conversion, GIF decode and legacy scaling\n";
}
