#include <algorithm>
#include <type_traits>
#include <iostream>
#include <stdexcept>
#include <mferror.h>
#include "../Src/Win/MediaWriter.h"
#include "../Src/Win/MagnifierDraw.h"
#include "../Src/Win/RecordingTiming.h"
static void ok(HRESULT hr) { if(FAILED(hr)) { std::cerr << std::hex << hr << "\n"; throw std::runtime_error("Media Foundation failure"); } }
constexpr unsigned width = 2560, height = 1392, fps = 60, frameCount = 120;
constexpr DWORD frameBytes = width * height * 4;
constexpr unsigned markerWidth = 16;
static LONGLONG pts(unsigned frame) { return frame * 10000000ll / fps; }

int main() {
    ok(CoInitializeEx(nullptr,COINIT_MULTITHREADED)); ok(MFStartup(MF_VERSION));
    {
        CComPtr<IMFSinkWriter> sink;
        ok(MFCreateSinkWriterFromURL(L"recording-silent-smoke.mp4",nullptr,nullptr,&sink));
        CComPtr<IMFMediaType> videoOut,videoIn,audioOut,audioIn;
        DWORD video=0,audio=0;
        ok(MFCreateMediaType(&videoOut));
        videoOut->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video); videoOut->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_H264);
        videoOut->SetUINT32(MF_MT_AVG_BITRATE,18000000); videoOut->SetUINT32(MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive);
        MFSetAttributeSize(videoOut,MF_MT_FRAME_SIZE,width,height); MFSetAttributeRatio(videoOut,MF_MT_FRAME_RATE,fps,1); MFSetAttributeRatio(videoOut,MF_MT_PIXEL_ASPECT_RATIO,1,1);
        ok(sink->AddStream(videoOut,&video)); ok(MFCreateMediaType(&videoIn)); ok(videoOut->CopyAllItems(videoIn));
        videoIn->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_RGB32); ok(sink->SetInputMediaType(video,videoIn,nullptr));
        ok(MFCreateMediaType(&audioOut)); audioOut->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio); audioOut->SetGUID(MF_MT_SUBTYPE,MFAudioFormat_AAC);
        audioOut->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,2); audioOut->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,48000);
        audioOut->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16); audioOut->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,16000);
        ok(sink->AddStream(audioOut,&audio)); ok(MFCreateMediaType(&audioIn));
        audioIn->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio); audioIn->SetGUID(MF_MT_SUBTYPE,MFAudioFormat_PCM);
        audioIn->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,2); audioIn->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,48000);
        audioIn->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16); audioIn->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT,4);
        audioIn->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,192000); ok(sink->SetInputMediaType(audio,audioIn,nullptr));
        ok(sink->BeginWriting());
        VideoFramePool pool;
        if (!pool.Init(frameBytes)) return 2;
        MediaWriter writer;
        if (!writer.Start(sink, video, audio, &pool)) return 2;
        auto sample=[](DWORD bytes,LONGLONG pts,LONGLONG duration,BYTE fill) {
            CComPtr<IMFMediaBuffer> b; ok(MFCreateMemoryBuffer(bytes,&b)); BYTE* p=nullptr; ok(b->Lock(&p,nullptr,nullptr));
            memset(p,fill,bytes); ok(b->Unlock()); ok(b->SetCurrentLength(bytes)); CComPtr<IMFSample> s; ok(MFCreateSample(&s));
            ok(s->AddBuffer(b)); ok(s->SetSampleTime(pts)); ok(s->SetSampleDuration(duration)); return s;
        };
        uint64_t audioEnd=0;
        for (unsigned i = 0; i < frameCount; ++i) {
            int slot = pool.Acquire();
            if (slot < 0) return 3;
            IMFMediaBuffer* buffer = pool.Buffer(slot);
            BYTE* pixels = nullptr;
            ok(buffer->Lock(&pixels, nullptr, nullptr));
            memset(pixels, 0, frameBytes);
            for (unsigned y = 0; y < height; ++y)
                memset(pixels + (size_t(y) * width + i * markerWidth) * 4, 255, markerWidth * 4);
            if (i >= 30 && i < 42) {
                MagnifierDraw::ClickOverlayFrame click;
                click.enabled = click.ripple = true;
                click.color = 0xffffffff;
                click.clicks.push_back({ { 2200, height / 2 }, GetTickCount64() - (i - 30) * 16 });
                MagnifierDraw::drawClickOverlay({pixels, frameBytes}, width, height, 0, 0, click);
            }
            ok(buffer->Unlock());
            ok(buffer->SetCurrentLength(frameBytes));
            IMFSample* frame = pool.Sample(slot);
            ok(frame->SetSampleTime(pts(i)));
            ok(frame->SetSampleDuration(pts(i + 1) - pts(i)));
            if (!writer.WriteVideo(frame, slot, frameBytes)) return 3;
            auto frames = RecordingTiming::silenceFramesUntil(pts(i + 1),audioEnd,48000);
            while(frames) { auto count=std::min<uint64_t>(frames,480); auto dur=count*10000000/48000;
                auto a=sample((DWORD)count*4,audioEnd,dur,0); if(!writer.WriteAudio(a,count*4))return 4;
                audioEnd+=dur; frames-=count;
            }
        }
        if(!writer.Finish())return 5;
        std::cout << "PASS: finalized 2-second MP4 with silent AAC audio\n";
    }
    {
        CComPtr<IMFSourceReader> reader;
        ok(MFCreateSourceReaderFromURL(L"recording-silent-smoke.mp4",nullptr,&reader));
        ok(reader->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS,FALSE));
        ok(reader->SetStreamSelection(MF_SOURCE_READER_FIRST_VIDEO_STREAM,TRUE));
        CComPtr<IMFMediaType> decoded;
        ok(MFCreateMediaType(&decoded)); decoded->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video);
        decoded->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_NV12);
        ok(reader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM,nullptr,decoded));
        unsigned frames=0;
        for(;;) {
            DWORD flags=0; CComPtr<IMFSample> sample;
            ok(reader->ReadSample(MF_SOURCE_READER_FIRST_VIDEO_STREAM,0,nullptr,&flags,nullptr,&sample));
            if (sample) {
                CComPtr<IMFMediaBuffer> decodedBuffer;
                ok(sample->ConvertToContiguousBuffer(&decodedBuffer));
                BYTE* pixels = nullptr;
                DWORD length = 0;
                ok(decodedBuffer->Lock(&pixels, nullptr, &length));
                if (length < width * height || frames >= frameCount) return 6;
                for (unsigned slot = 0; slot < frameCount; ++slot) {
                    const BYTE y = pixels[slot * markerWidth + markerWidth / 2];
                    if ((y > 128) != (slot == frames))
                        throw std::runtime_error("decoded frame marker missing or out of sequence");
                }
                // NV12 luma rows from a DX surface may have a larger pitch.
                CComPtr<IMFMediaType> output;
                ok(reader->GetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM, &output));
                UINT32 stride = width;
                output->GetUINT32(MF_MT_DEFAULT_STRIDE, &stride);
                if (!stride || size_t(stride) * height > length) return 7;
                int visible = 0;
                for (unsigned y = height / 2 - 40; y < height / 2 + 40; ++y)
                    for (unsigned x = 2160; x < 2240; ++x)
                        if (pixels[size_t(y) * stride + x] > 50) ++visible;
                ok(decodedBuffer->Unlock());
                if ((visible > 12) != (frames >= 30 && frames < 42))
                    throw std::runtime_error("click ripple missing or present on wrong frame");
                LONGLONG time = 0;
                ok(sample->GetSampleTime(&time));
                if (std::abs(time - pts(frames)) > 1000) return 8;
                ++frames;
            }
            if(flags & MF_SOURCE_READERF_ENDOFSTREAM)break;
        }
        if(frames!=frameCount)throw std::runtime_error("MP4 did not decode all recorded frames");
        std::cout << "PASS: verified 120 ordered markers, 60 FPS timing and 12 ripple frames at 2560x1392\n";
    }
    MFShutdown(); CoUninitialize();
}
