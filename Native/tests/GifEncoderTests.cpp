#include <algorithm>
#include "../Src/Win/GifTimeline.h"
#include <thread>
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <vector>
#include <iostream>
#include <stdexcept>
#include <cstring>
using Microsoft::WRL::ComPtr;
static void check(bool ok, const char* what) { if (!ok) throw std::runtime_error(what); }
struct Sink {
    bool fail{};
    std::vector<unsigned char> bytes;
    static int write(void* ctx, const uint8_t* data, size_t size) {
        auto& self = *static_cast<Sink*>(ctx);
        if (self.fail) return -1;
        self.bytes.insert(self.bytes.end(), data, data + size);
        return 0;
    }
};
static void open(GifEncoder& encoder, Sink& sink) {
    CGIFrgb_Config cfg{};
    cfg.width = 8; cfg.height = 8;
    cfg.pWriteFn = Sink::write; cfg.pContext = &sink;
    check(encoder.open(cfg), "encoder open");
}
static bool add(GifEncoder& encoder, unsigned char color) {
    std::vector<unsigned char> rgb(8 * 8 * 3, color);
    CGIFrgb_FrameConfig frame{};
    frame.fmtChan = CGIF_CHAN_FMT_RGB; frame.pImageData = rgb.data(); frame.delay = 10;
    frame.attrFlags = CGIF_RGB_FRAME_ATTR_NO_DITHERING;
    return encoder.add(frame);
}
// Use real elapsed time and decode the on-disk GIF. Slow frame arrival,
// pause/resume and a delay after stop must all be reflected correctly.
static void checkPlaybackTime() {
    using namespace std::chrono;
    using Clock = steady_clock;
    CGIFrgb_Config cfg{};
    cfg.path = "timing-realtime.gif";
    cfg.width = 32;
    cfg.height = 32;
    GifEncoder encoder;
    check(encoder.open(cfg), "open timing GIF");
    TimedGifFrames frames(encoder);
    std::vector<unsigned char> pixels(32 * 32 * 3);
    const auto start = Clock::now();
    GifClock clock;
    const auto capture = [&](unsigned char gray) {
        std::fill(pixels.begin(), pixels.end(), gray);
        const auto at = clock.sample();
        check(at && frames.capture(pixels, *at), "capture timed frame");
    };
    capture(30);
    std::this_thread::sleep_for(milliseconds(220));
    const auto pausedAt = Clock::now();
    clock.pause(true);
    std::this_thread::sleep_for(milliseconds(300));
    check(!clock.sample(), "paused capture skipped");
    clock.pause(false);
    const auto resumedAt = Clock::now();
    const auto change = Clock::now();
    capture(180);
    std::this_thread::sleep_for(milliseconds(420));
    clock.pause(true);
    const auto stopped = Clock::now();
    std::this_thread::sleep_for(milliseconds(160));
    check(frames.finish(clock.endTick()) && encoder.close(), "finish timed GIF");

    ComPtr<IWICImagingFactory> factory;
    check(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))), "timing decoder factory");
    ComPtr<IWICBitmapDecoder> decoder;
    check(SUCCEEDED(factory->CreateDecoderFromFilename(L"timing-realtime.gif", nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder)), "read timing GIF");
    UINT count{};
    check(SUCCEEDED(decoder->GetFrameCount(&count)) && count == 2, "timing GIF frame count");
    long totalMs = 0;
    for (UINT i = 0; i < count; ++i) {
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICMetadataQueryReader> metadata;
        PROPVARIANT delay{};
        check(SUCCEEDED(decoder->GetFrame(i, &frame)) && SUCCEEDED(frame->GetMetadataQueryReader(&metadata)), "GIF frame metadata");
        check(SUCCEEDED(metadata->GetMetadataByName(L"/grctlext/Delay", &delay)) && delay.vt == VT_UI2, "GIF frame delay");
        totalMs += 10 * delay.uiVal;
        const auto expected = duration_cast<milliseconds>((i ? stopped : change) - start - (resumedAt - pausedAt)).count();
        check(std::abs(totalMs - expected) <= 10, "decoded timestamp matches active recording time");
        if (i) std::cout << "active recording " << expected << " ms, GIF playback " << totalMs << " ms\n";
    }
}
int main() {
    try {
        {
            Sink sink; GifEncoder encoder; open(encoder, sink);
            // cgif defers writes until enough distinct frames have accumulated.
            sink.fail = true;
            bool failed = false;
            for (int i = 0; i < 8; ++i) if (!add(encoder, static_cast<unsigned char>(i * 20))) { failed = true; break; }
            check(failed && encoder.result() == CGIF_EWRITE, "positive frame write failure must be detected");
            const auto* stage = encoder.stage();
            check(!encoder.close() && encoder.result() == CGIF_EWRITE && encoder.stage() == stage, "close must preserve first error");
        }
        {
            Sink sink; GifEncoder encoder; open(encoder, sink);
            check(add(encoder, 25), "buffered frame");
            sink.fail = true;
            check(!encoder.close() && encoder.result() == CGIF_EWRITE, "deferred final write failure must be detected");
            check(std::wcscmp(encoder.stage(), L"完成 GIF 封装") == 0, "finalization failure stage");
        }
        {
            Sink sink; GifEncoder encoder; open(encoder, sink);
            check(!encoder.close(), "zero frames cannot succeed");
        }
        {
            Sink sink; sink.fail = true; GifEncoder encoder;
            CGIFrgb_Config cfg{}; cfg.width = 8; cfg.height = 8; cfg.pWriteFn = Sink::write; cfg.pContext = &sink;
            check(!encoder.open(cfg), "initial write failure must be detected");
        }
        {
            constexpr int width = 2560, height = 1392;
            Sink sink;
            GifEncoder encoder;
            CGIFrgb_Config cfg{};
            cfg.width = width; cfg.height = height;
            cfg.pWriteFn = Sink::write; cfg.pContext = &sink;
            check(encoder.open(cfg), "open desktop-sized animation");
            // Light desktop background with a color gradient and a changing panel.
            std::vector<unsigned char> canvas(width * height * 3, 255);
            for (int y = 0; y < 32; ++y) {
                for (int x = 0; x < 256; ++x) {
                    size_t pos = 3 * (y * width + x);
                    canvas[pos] = static_cast<unsigned char>(x);
                    canvas[pos + 1] = static_cast<unsigned char>(y * 8);
                }
            }
            CGIFrgb_FrameConfig input{};
            input.fmtChan = CGIF_CHAN_FMT_RGB;
            input.attrFlags = CGIF_RGB_FRAME_ATTR_NO_DITHERING;
            input.delay = 2;
            input.pImageData = canvas.data();
            check(encoder.add(input), "encode light desktop");
            std::fill(canvas.begin(), canvas.end(), 32);
            input.delay = 1;
            check(encoder.add(input) && encoder.close(), "finalize changed desktop");
            check(SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)), "COM");
            {
                ComPtr<IWICImagingFactory> factory;
                check(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))), "WIC factory");
                ComPtr<IWICStream> stream;
                check(SUCCEEDED(factory->CreateStream(&stream)), "WIC stream");
                check(SUCCEEDED(stream->InitializeFromMemory(sink.bytes.data(), static_cast<DWORD>(sink.bytes.size()))), "GIF stream");
                ComPtr<IWICBitmapDecoder> decoder;
                check(SUCCEEDED(factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnLoad, &decoder)), "decode GIF");
                UINT count{};
                check(SUCCEEDED(decoder->GetFrameCount(&count)) && count == 2, "GIF must contain two frames");
                for (UINT i = 0; i < count; ++i) {
                    ComPtr<IWICBitmapFrameDecode> frame; check(SUCCEEDED(decoder->GetFrame(i, &frame)), "decode frame");
                    ComPtr<IWICFormatConverter> converter; check(SUCCEEDED(factory->CreateFormatConverter(&converter)), "converter");
                    check(SUCCEEDED(converter->Initialize(frame.Get(), GUID_WICPixelFormat24bppRGB, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)), "RGB");
                    UINT w{}, h{};
                    check(SUCCEEDED(frame->GetSize(&w, &h)) && w == width && h == height, "native desktop size");
                    std::vector<unsigned char> pixels(width * height * 3);
                    check(SUCCEEDED(converter->CopyPixels(nullptr, width * 3, static_cast<UINT>(pixels.size()), pixels.data())), "pixels");
                    check(pixels.back() == (i ? 32 : 255), "background color preserved");
                }
            }
            checkPlaybackTime();
            CoUninitialize();
        }
        std::cout << "PASS: positive write errors, deferred close errors, first error retention, empty/init failures, two-frame WIC decode\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
