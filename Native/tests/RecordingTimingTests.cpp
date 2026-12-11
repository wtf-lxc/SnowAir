#include "../Src/Win/RecordingTiming.h"
#include "../Src/Win/PcmTimeline.h"
#include <iostream>
#include <stdexcept>
static void check(bool value) { if(!value) throw std::runtime_error("recording timing regression"); }
int main() {
    for (unsigned fps : {10u,15u,24u,30u,60u}) for(unsigned ticks : {100u,1000u}) {
        uint64_t total=0;
        for(uint64_t i=0;i<fps*600;i++) {
            auto delay=RecordingTiming::frameDelay(i,fps,ticks);
            check(delay>0);
            total+=delay;
            check(total == ((i+1)*ticks+fps/2)/fps);
        }
        check(total==ticks*600);
    }
    // A source vanishes for 3.89s while video is running, then returns.
    RecordingAudio::Endpoint endpoint;
    const int rate = 44100;
    const int64_t resumed = RecordingAudio::frameAt(38900000, rate);
    int16_t stereo[] = {100, -100, 200, -200, 300, -300};
    endpoint.push(0, stereo, 3, 2, rate);
    endpoint.push(resumed, stereo, 3, 2, rate);
    std::vector<int32_t> pcm(2 * (resumed + 1), 0);
    endpoint.mix(0, resumed + 1, 2, pcm);
    check(pcm[1] == -100 && pcm[4] == 300 && pcm[resumed * 2] == 100);
    for (size_t i = 6; i < resumed * 2; ++i) check(pcm[i] == 0);
    pcm.assign(4, 0);
    endpoint.mix(resumed + 1, 2, 2, pcm);
    check(pcm[0] == 200 && pcm[3] == -300);
    using RecordingTiming::silenceFramesUntil;
    check(silenceFramesUntil(333333,0,48000)==1600);
    check(silenceFramesUntil(400000,0,48000)==1920);
    check(silenceFramesUntil(400000,0,44100)==1764);
    check(silenceFramesUntil(100,101,48000)==0);
    check(silenceFramesUntil(100,100,48000)==0);
    check(silenceFramesUntil(100,0,0)==0);
    for(unsigned rate : {44100u,48000u}) for(unsigned fps : {15u,25u,30u,60u}) {
        uint64_t audioEnd=0;
        for(uint64_t i=1;i<=fps*600;i++) {
            const uint64_t videoEnd=i*10000000/fps;
            auto samples=silenceFramesUntil(videoEnd,audioEnd,rate);
            check(samples <= (rate+fps-1)/fps+1);
            while(samples) {
                const auto chunk=std::min<uint64_t>(samples,rate/100);
                audioEnd+=chunk*10000000/rate; samples-=chunk;
            }
            check(audioEnd+10 >= videoEnd);
            check(audioEnd <= videoEnd+10000000/rate+1);
        }
    }
    std::cout << "PASS: silence duration and 10-minute A/V drift at 8 rate/fps combinations\n";
}
