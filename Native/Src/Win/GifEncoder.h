#pragma once
#include "cgif/cgif.h"

// Keep the first error, including positive cgif error codes and deferred writes
// performed by close(). The callback also lets tests exercise actual write failures.
class GifEncoder {
public:
    ~GifEncoder() { if (gif_) cgif_rgb_close(gif_); }
    GifEncoder() = default;
    GifEncoder(const GifEncoder&) = delete;
    GifEncoder& operator=(const GifEncoder&) = delete;

    bool open(CGIFrgb_Config& config) {
        gif_ = cgif_rgb_newgif(&config);
        if (!gif_) { stage_ = L"初始化 GIF 编码器"; result_ = CGIF_ERROR; }
        return gif_ != nullptr;
    }
    bool add(CGIFrgb_FrameConfig& frame) {
        if (!gif_ || result_ != CGIF_OK) return false;
        return check(cgif_rgb_addframe(gif_, &frame), L"编码或写入 GIF 帧");
    }
    bool close() {
        if (gif_) {
            auto* gif = gif_;
            gif_ = nullptr;
            check(cgif_rgb_close(gif), L"完成 GIF 封装");
        }
        return result_ == CGIF_OK;
    }
    cgif_result result() const { return result_; }
    const wchar_t* stage() const { return stage_; }
private:
    bool check(cgif_result result, const wchar_t* stage) {
        if (result != CGIF_OK && result_ == CGIF_OK) {
            result_ = result;
            stage_ = stage;
        }
        return result_ == CGIF_OK;
    }
    CGIFrgb* gif_{};
    cgif_result result_{CGIF_OK};
    const wchar_t* stage_{L"GIF 编码"};
};
