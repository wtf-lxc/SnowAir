#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>
#include <mutex>
#include <vector>

// Packet positions and the output cursor use PCM frames on the same session clock.
namespace RecordingAudio {
inline int64_t frameAt(int64_t pts, int rate)
{
    return pts / 10000000 * rate + (pts % 10000000 * rate + 5000000) / 10000000;
}

inline int64_t ptsAt(int64_t frame, int rate)
{
    return frame / rate * 10000000 + frame % rate * 10000000 / rate;
}

class Endpoint {
    struct Packet {
        int64_t start;
        std::vector<int16_t> samples;
    };
    std::mutex mutex_;
    std::deque<Packet> packets_;
public:
    void push(int64_t start, const int16_t* samples, size_t frames, int channels, int rate)
    {
        if (!samples || !frames) return; // Uncovered parts of the output are already silent.
        std::lock_guard lock(mutex_);
        while (!packets_.empty() && packets_.front().start < start - 5LL * rate)
            packets_.pop_front();
        packets_.push_back({start, {samples, samples + frames * channels}});
    }

    void mix(int64_t start, size_t frames, int channels, std::vector<int32_t>& sum)
    {
        std::lock_guard lock(mutex_);
        const int64_t end = start + static_cast<int64_t>(frames);
        while (!packets_.empty()) {
            const auto& packet = packets_.front();
            const int64_t packetEnd = packet.start + static_cast<int64_t>(packet.samples.size() / channels);
            if (packet.start >= end) break;
            const int64_t first = (std::max)(start, packet.start);
            const int64_t last = (std::min)(end, packetEnd);
            for (int64_t i = first * channels; i < last * channels; ++i)
                sum[i - start * channels] += packet.samples[i - packet.start * channels];
            if (packetEnd > end) break;
            packets_.pop_front();
        }
    }
};
}
