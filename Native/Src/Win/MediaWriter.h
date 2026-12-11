#pragma once
// 录屏写盘线程：采集/混音只投递 sample，SinkWriter 的 WriteSample/Finalize
// 全部在这个线程里做。视频 sample 用固定数量的缓冲池，避免生产端复用正在写的缓冲。
#include <windows.h>
#include <objbase.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mftransform.h>
#include <mfreadwrite.h>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>
#include "../compat/CComPtr.h"

// Bound the producer/writer queue. Media Foundation can keep a sample after
// WriteSample returns, so each handoff owns independent pixels and timestamps.
class VideoFramePool
{
public:
    bool Init(const UINT32 bufferSize, const int count = 3)
    {
        if (!bufferSize || count <= 0) return false;
        std::lock_guard<std::mutex> lock(mutex_);
        slots_.clear();
        slots_.resize(count);
        bufferSize_ = bufferSize;
        stopped_ = false;
        return true;
    }

    bool HasFree() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopped_) return false;
        for (const auto& slot : slots_)
            if (!slot.inUse) return true;
        return false;
    }

    int Acquire()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this]() {
            if (stopped_) return true;
            for (const auto& slot : slots_)
                if (!slot.inUse) return true;
            return false;
        });
        if (stopped_) return -1;
        for (size_t i = 0; i < slots_.size(); ++i)
        {
            if (!slots_[i].inUse)
            {
                auto& slot = slots_[i];
                if (FAILED(MFCreateMemoryBuffer(bufferSize_, &slot.buffer))
                    || FAILED(MFCreateSample(&slot.sample))
                    || FAILED(slot.sample->AddBuffer(slot.buffer)))
                    return -1;
                slot.inUse = true;
                return (int)i;
            }
        }
        return -1;
    }

    IMFMediaBuffer* Buffer(const int index) const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return (index >= 0 && (size_t)index < slots_.size()) ? slots_[index].buffer : nullptr;
    }

    IMFSample* Sample(const int index) const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return (index >= 0 && (size_t)index < slots_.size()) ? slots_[index].sample : nullptr;
    }

    void Release(const int index)
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (index >= 0 && (size_t)index < slots_.size())
            {
                auto& slot = slots_[index];
                slot.sample.Release();
                slot.buffer.Release();
                slot.inUse = false;
            }
        }
        cv_.notify_one();
    }

    void Stop()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopped_ = true;
        }
        cv_.notify_all();
    }

private:
    struct Slot
    {
        CComPtr<IMFMediaBuffer> buffer;
        CComPtr<IMFSample> sample;
        bool inUse = false;
    };

    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::vector<Slot> slots_;
    UINT32 bufferSize_ = 0;
    bool stopped_ = false;
};

class MediaWriter
{
public:
    MediaWriter() = default;
    ~MediaWriter() { Abort(); }

    MediaWriter(const MediaWriter&) = delete;
    MediaWriter& operator=(const MediaWriter&) = delete;

    bool Start(IMFSinkWriter* sink, const DWORD videoStream, const DWORD audioStream,
        VideoFramePool* videoPool)
    {
        if (!sink) return false;
        // 采集线程和 writer 线程都在 MTA；MTA 内的接口指针可直接跨线程使用。
        std::lock_guard<std::mutex> lock(mutex_);
        if (started_ || thread_.joinable()) return false;
        sink_ = sink;
        videoStream_ = videoStream;
        audioStream_ = audioStream;
        videoPool_ = videoPool;
        closing_ = false;
        aborting_ = false;
        failed_ = false;
        finalHr_ = S_OK;
        queue_.clear();
        queuedBytes_ = 0;
        started_ = true;
        thread_ = std::thread([this]() { ThreadMain(); });
        return true;
    }

    bool WriteVideo(IMFSample* sample, const int slot, const size_t bytes)
    {
        return Enqueue(true, sample, slot, bytes);
    }

    bool CanQueueAudio(size_t bytes)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size() + 1 < kMaxPackets && queuedBytes_ + bytes <= kMaxBytes;
    }

    bool WriteAudio(IMFSample* sample, const size_t bytes)
    {
        return Enqueue(false, sample, -1, bytes);
    }

    bool Failed() const
    {
        return failed_.load(std::memory_order_acquire);
    }

    bool Finish()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!started_ && !thread_.joinable())
                return !failed_ && SUCCEEDED(finalHr_);
            closing_ = true;
        }
        cv_.notify_all();
        if (thread_.joinable())
            thread_.join();
        return !failed_ && SUCCEEDED(finalHr_);
    }

    void Abort()
    {
        aborting_.store(true, std::memory_order_release);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closing_ = true;
        }
        cv_.notify_all();
        if (thread_.joinable())
            thread_.join();
    }

private:
    struct Packet
    {
        bool video = false;
        int slot = -1;
        CComPtr<IMFSample> sample;
        size_t bytes = 0;
    };

    bool Enqueue(const bool video, IMFSample* sample, const int slot, const size_t bytes)
    {
        if (!sample || bytes == 0 || bytes > kMaxBytes) return false;
        std::unique_lock<std::mutex> lock(mutex_);

        // 视频队列满时丢最旧的视频 sample，保最新画面；音频不参与丢帧。
        // 这样 writer 慢时采集端不会被旧 4K 帧拖住。
        auto dropOldestVideo = [&]() -> bool {
            for (auto it = queue_.begin(); it != queue_.end(); ++it)
            {
                if (!it->video)
                    continue;
                queuedBytes_ = it->bytes > queuedBytes_ ? 0 : queuedBytes_ - it->bytes;
                if (it->slot >= 0 && videoPool_)
                    videoPool_->Release(it->slot);
                queue_.erase(it);
                ++droppedVideo_;
                return true;
            }
            return false;
        };
        if (video)
        {
            while ((queue_.size() >= kMaxPackets || queuedBytes_ + bytes > kMaxBytes)
                && dropOldestVideo())
            {
            }
        }

        cv_.wait(lock, [this, bytes]() {
            return closing_ || failed_ ||
                (queue_.size() < kMaxPackets && queuedBytes_ + bytes <= kMaxBytes);
        });
        if (closing_ || failed_) return false;

        Packet packet;
        packet.video = video;
        packet.slot = slot;
        packet.sample = sample;
        packet.bytes = bytes;
        queuedBytes_ += bytes;
        queue_.push_back(packet);
        cv_.notify_one();
        return true;
    }

    void ThreadMain()
    {
        const HRESULT comHr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        CComPtr<IMFSinkWriter> sink = sink_;
        if (!sink)
        {
            failed_.store(true, std::memory_order_release);
            finalHr_ = E_FAIL;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                for (auto& packet : queue_)
                    if (packet.video && packet.slot >= 0 && videoPool_)
                        videoPool_->Release(packet.slot);
                queue_.clear();
            }
            cv_.notify_all();
            if (SUCCEEDED(comHr)) CoUninitialize();
            return;
        }
        for (;;)
        {
            Packet packet;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                cv_.wait(lock, [this]() { return closing_ || failed_ || !queue_.empty(); });
                if (aborting_.load(std::memory_order_acquire)) break;
                if (queue_.empty())
                {
                    if (closing_ || failed_) break;
                    continue;
                }
                packet = queue_.front();
                queue_.pop_front();
                queuedBytes_ = packet.bytes > queuedBytes_ ? 0 : queuedBytes_ - packet.bytes;
            }
            cv_.notify_all();

            if (packet.video)
            {
                if (packet.sample && sink)
                    finalHr_ = sink->WriteSample(videoStream_, packet.sample);
                if (videoPool_ && packet.slot >= 0)
                    videoPool_->Release(packet.slot);
            }
            else if (packet.sample && sink)
            {
                finalHr_ = sink->WriteSample(audioStream_, packet.sample);
            }

            if (FAILED(finalHr_))
            {
                failed_.store(true, std::memory_order_release);
                break;
            }
        }

        if (!aborting_.load(std::memory_order_acquire) && !failed_.load(std::memory_order_acquire) && sink)
            finalHr_ = sink->Finalize();
        if (FAILED(finalHr_)) failed_.store(true, std::memory_order_release);

        if (videoPool_)
        {
            // 失败退出时把队列里没写出去的视频槽位还回池子，避免生产者永久等待。
            std::lock_guard<std::mutex> lock(mutex_);
            for (auto& packet : queue_)
                if (packet.video && packet.slot >= 0) videoPool_->Release(packet.slot);
            queue_.clear();
        }
        cv_.notify_all();

        if (SUCCEEDED(comHr))
            CoUninitialize();
    }

    static constexpr size_t kMaxPackets = 64;
    static constexpr size_t kMaxBytes = 128ull * 1024 * 1024;

    std::mutex mutex_;
    std::condition_variable cv_;
    std::thread thread_;
    CComPtr<IMFSinkWriter> sink_;
    VideoFramePool* videoPool_ = nullptr;
    DWORD videoStream_ = 0;
    DWORD audioStream_ = 0;
    std::deque<Packet> queue_;
    size_t queuedBytes_ = 0;
    uint64_t droppedVideo_ = 0;
    bool closing_ = false;
    bool started_ = false;
    std::atomic<bool> failed_{ false };
    std::atomic<bool> aborting_{ false };
    HRESULT finalHr_ = S_OK;
};
