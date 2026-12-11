#pragma once
#include "GifEncoder.h"
#include <algorithm>
#include <chrono>
#include <mutex>
#include <optional>
#include <vector>

// Both threads observe a single monotonic timeline. Freeze it on the UI thread
// so encoding the final frame cannot extend the recording or include a pause.
class GifClock {
    using Clock = std::chrono::steady_clock;
    using Duration = Clock::duration;
    std::mutex mutex_;
    Clock::time_point resumed_ = Clock::now();
    Duration accumulated_{};
    bool paused_{};
    Duration elapsed() const {
        return accumulated_ + (paused_ ? Duration::zero() : Clock::now() - resumed_);
    }
    static uint64_t ticks(Duration d) {
        return (std::chrono::duration_cast<std::chrono::microseconds>(d).count() + 5000) / 10000;
    }
public:
    void pause(bool on) {
        std::lock_guard guard(mutex_);
        if (paused_ == on) return;
        if (on) accumulated_ = elapsed();
        else resumed_ = Clock::now();
        paused_ = on;
    }
    std::optional<uint64_t> sample() {
        std::lock_guard guard(mutex_);
        if (paused_) return std::nullopt;
        return ticks(elapsed());
    }
    uint64_t endTick() {
        std::lock_guard guard(mutex_);
        return ticks(elapsed());
    }
};

// The next capture (or the user's stop) determines how long the previous
// image was visible. Swap two reusable buffers rather than storing all frames.
class TimedGifFrames {
    GifEncoder& encoder_;
    std::vector<unsigned char> pending_;
    uint64_t writtenTicks_{};
    bool hasFrame_{};
    bool writeUntil(uint64_t end) {
        CGIFrgb_FrameConfig frame{};
        frame.fmtChan = CGIF_CHAN_FMT_RGB;
        frame.attrFlags = CGIF_RGB_FRAME_ATTR_NO_DITHERING;
        frame.pImageData = pending_.data();
        while (writtenTicks_ < end) {
            frame.delay = static_cast<uint16_t>((std::min)(end - writtenTicks_, uint64_t{65535}));
            if (!encoder_.add(frame)) return false;
            writtenTicks_ += frame.delay;
        }
        return true;
    }
public:
    explicit TimedGifFrames(GifEncoder& encoder) : encoder_(encoder) {}
    bool capture(std::vector<unsigned char>& pixels, uint64_t at) {
        if (hasFrame_ && !writeUntil(at)) return false;
        if (!hasFrame_) pending_.resize(pixels.size());
        pending_.swap(pixels);
        hasFrame_ = true;
        return true;
    }
    bool hasFrame() const { return hasFrame_; }
    bool finish(uint64_t end) {
        return hasFrame_ && writeUntil((std::max)(end, uint64_t{1}));
    }
};
