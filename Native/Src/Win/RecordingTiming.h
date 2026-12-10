#pragma once
#include <cstdint>

namespace RecordingTiming {
// Difference of rounded absolute timestamps; avoids cumulative rounding drift.
// GIF uses 100 ticks/s, WebP uses 1000 ticks/s.
constexpr uint32_t frameDelay(uint64_t frame, uint32_t fps, uint32_t ticksPerSecond)
{
    if (!fps) fps = 10;
    const auto at = [=](uint64_t n) {
        return (n / fps) * ticksPerSecond
            + ((n % fps) * ticksPerSecond + fps / 2) / fps;
    };
    return static_cast<uint32_t>(at(frame + 1) - at(frame));
}
// Return PCM frames (one sample per channel), not 10 ms packet count.
// Round up by at most one sample; calculate against the shared video end
// timestamp so fractional video frame durations cannot accumulate drift.
constexpr uint64_t silenceFramesUntil(uint64_t videoEnd, uint64_t audioEnd, uint32_t sampleRate)
{
    if (videoEnd <= audioEnd || sampleRate == 0) return 0;
    const uint64_t gap = videoEnd - audioEnd;
    return (gap / 10000000) * sampleRate
        + ((gap % 10000000) * sampleRate + 9999999) / 10000000;
}
}
