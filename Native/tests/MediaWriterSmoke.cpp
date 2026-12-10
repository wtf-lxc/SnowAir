#include <algorithm>
#include <type_traits>
#include <iostream>
#include <stdexcept>
#include <mferror.h>
#include "../Src/Win/MediaWriter.h"
#include "../Src/Win/RecordingTiming.h"
static void ok(HRESULT hr) { if(FAILED(hr)) { std::cerr << std::hex << hr << "\n"; throw std::runtime_error("Media Foundation failure"); } }
int main() {
    ok(CoInitializeEx(nullptr,COINIT_MULTITHREADED)); ok(MFStartup(MF_VERSION));
    {
        CComPtr<IMFSinkWriter> sink;
        ok(MFCreateSinkWriterFromURL(L"recording-silent-smoke.mp4",nullptr,nullptr,&sink));
        CComPtr<IMFMediaType> videoOut,videoIn,audioOut,audioIn;
        DWORD video=0,audio=0;
        ok(MFCreateMediaType(&videoOut));
        videoOut->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video); videoOut->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_H264);
        videoOut->SetUINT32(MF_MT_AVG_BITRATE,400000); videoOut->SetUINT32(MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive);
        MFSetAttributeSize(videoOut,MF_MT_FRAME_SIZE,64,64); MFSetAttributeRatio(videoOut,MF_MT_FRAME_RATE,25,1); MFSetAttributeRatio(videoOut,MF_MT_PIXEL_ASPECT_RATIO,1,1);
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
        ok(sink->BeginWriting()); MediaWriter writer; if(!writer.Start(sink,video,audio,nullptr))return 2;
        auto sample=[](DWORD bytes,LONGLONG pts,LONGLONG duration,BYTE fill) {
            CComPtr<IMFMediaBuffer> b; ok(MFCreateMemoryBuffer(bytes,&b)); BYTE* p=nullptr; ok(b->Lock(&p,nullptr,nullptr));
            memset(p,fill,bytes); ok(b->Unlock()); ok(b->SetCurrentLength(bytes)); CComPtr<IMFSample> s; ok(MFCreateSample(&s));
            ok(s->AddBuffer(b)); ok(s->SetSampleTime(pts)); ok(s->SetSampleDuration(duration)); return s;
        };
        uint64_t audioEnd=0;
        for(int i=0;i<50;i++) {
            auto v=sample(64*64*4,i*400000ll,400000,(BYTE)(i*4)); if(!writer.WriteVideo(v,-1,64*64*4))return 3;
            auto frames=RecordingTiming::silenceFramesUntil((i+1)*400000ll,audioEnd,48000);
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
            if(sample) ++frames;
            if(flags & MF_SOURCE_READERF_ENDOFSTREAM)break;
        }
        if(frames!=50)throw std::runtime_error("MP4 did not decode all 50 recorded frames");
        std::cout << "PASS: decoded all 50 video frames from finalized MP4\n";
    }
    MFShutdown(); CoUninitialize();
}
