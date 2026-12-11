#include <type_traits>
#include <stdexcept>
#include <iostream>
#include "../Src/Win/MediaWriter.h"

class CountingSink final : public IMFSinkWriter {
    std::atomic<ULONG> refs_{1};
public:
    std::atomic<int> writes{0}, finalizes{0};
    bool failWrite{false}, failFinalize{false};
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (id != __uuidof(IUnknown) && id != __uuidof(IMFSinkWriter)) return E_NOINTERFACE;
        *out = static_cast<IMFSinkWriter*>(this); AddRef(); return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs_; }
    ULONG STDMETHODCALLTYPE Release() override { auto n=--refs_; if(!n)delete this; return n; }
    HRESULT STDMETHODCALLTYPE AddStream(IMFMediaType*, DWORD*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetInputMediaType(DWORD,IMFMediaType*,IMFAttributes*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE BeginWriting() override { return S_OK; }
    HRESULT STDMETHODCALLTYPE WriteSample(DWORD,IMFSample*) override { ++writes; return failWrite ? E_FAIL : S_OK; }
    HRESULT STDMETHODCALLTYPE SendStreamTick(DWORD,LONGLONG) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PlaceMarker(DWORD,LPVOID) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE NotifyEndOfSegment(DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE Flush(DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE Finalize() override { ++finalizes; return failFinalize ? E_FAIL : S_OK; }
    HRESULT STDMETHODCALLTYPE GetServiceForStream(DWORD,REFGUID,REFIID,LPVOID*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetStatistics(DWORD,MF_SINK_WRITER_STATISTICS*) override { return E_NOTIMPL; }
};
static void check(bool v) { if(!v)throw std::runtime_error("writer lifecycle regression"); }
int main() {
    check(SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)));
    check(SUCCEEDED(MFStartup(MF_VERSION)));
    {
        CComPtr<CountingSink> sink; sink.Attach(new CountingSink);
        MediaWriter writer; check(writer.Start(sink,0,1,nullptr)); writer.Abort();
        check(sink->finalizes==0); // Zero-frame cancellation must not call the MP4 finalizer.
    }
    {
        VideoFramePool pool;
        check(pool.Init(64, 1));
        const int first = pool.Acquire();
        check(first == 0);
        CComPtr<IMFSample> retained = pool.Sample(first);
        CComPtr<IMFMediaBuffer> retainedBuffer = pool.Buffer(first);
        pool.Release(first);
        const int next = pool.Acquire();
        check(next == first);
        check(pool.Sample(next) != retained && pool.Buffer(next) != retainedBuffer);
        pool.Release(next);
    }
    for(int mode=0;mode<3;mode++) {
        CComPtr<CountingSink> sink; sink.Attach(new CountingSink);
        sink->failWrite=mode==1; sink->failFinalize=mode==2;
        CComPtr<IMFSample> sample; check(SUCCEEDED(MFCreateSample(&sample)));
        MediaWriter writer; check(writer.Start(sink,0,1,nullptr));
        check(writer.WriteAudio(sample,4));
        check(writer.Finish()==(mode==0));
        check(sink->writes==1); check(sink->finalizes==(mode==1?0:1));
        check(writer.Failed()==(mode!=0));
    }
    MFShutdown(); CoUninitialize();
    std::cout << "PASS: abort skips finalize, finish drains, write/finalize failures propagate\n";
}
