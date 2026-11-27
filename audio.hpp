// Windows-only waveOut adapter. Queue eight blocks of 2048 stereo frames.
// The playback position, not the producer position, is the visual master clock.
// Seeking rebuilds tracker state from the beginning; no PCM recording is used.
#pragma once
#include <mmsystem.h>
#include <filesystem>
#include "demo_engine.hpp"
// Bounded queue, generated from tracker state, never from prerecorded PCM.
class Audio {
    static constexpr size_t framesPerBuffer=2048, bufferCount=8;
    struct Buffer {
        WAVEHDR header{
        };
        std::array<int16_t,framesPerBuffer*2> samples{
        };
        bool prepared=false;
    };
    std::array<Buffer,bufferCount> buffers{
    };
    HWAVEOUT device=nullptr;
    std::unique_ptr<DemoEngine> engine;
    uint64_t seekBaseFrame=0;
    bool edition=false, paused=false;
    size_t nextSlot=0;
    static void check(MMRESULT r){
        if(r!=MMSYSERR_NOERROR)throw std::runtime_error("Windows audio operation failed: "+std::to_string(r));
    }
    void clear(){
        if(device){
            waveOutReset(device);
            for(auto& b:buffers)if(b.prepared){
                waveOutUnprepareHeader(device,&b.header,sizeof(b.header));
                b.prepared=false;
            }
        }
        nextSlot=0;
    }
    public:
    ~Audio(){
        clear();
        if(device)waveOutClose(device);
    }
    void load(const std::filesystem::path& path,bool anniversaryMode){
        clear();
        edition=anniversaryMode;
        engine=std::make_unique<DemoEngine>(path);
        engine->reset(edition);
        seekBaseFrame=0;
        if(!device){
            WAVEFORMATEX fmt{
            };
            fmt.wFormatTag=WAVE_FORMAT_PCM;
            fmt.nChannels=2;
            fmt.nSamplesPerSec=48000;
            fmt.wBitsPerSample=16;
            fmt.nBlockAlign=4;
            fmt.nAvgBytesPerSec=192000;
            check(waveOutOpen(&device,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL));
        }
    }
    double duration()const{
        return engine->durationFrames()/48000.0;
    }
    void pump(){
        for(size_t i=0;i<bufferCount;++i){
            auto& b=buffers[nextSlot];
            if(b.prepared){
                if(!(b.header.dwFlags&WHDR_DONE))break;
                check(waveOutUnprepareHeader(device,&b.header,sizeof(b.header)));
                b.prepared=false;
            }
            size_t n=engine->renderAudio(b.samples.data(),framesPerBuffer);
            if(!n)break;
            b.header={
            };
            b.header.lpData=reinterpret_cast<char*>(b.samples.data());
            b.header.dwBufferLength=DWORD(n*4);
            check(waveOutPrepareHeader(device,&b.header,sizeof(b.header)));
            b.prepared=true;
            check(waveOutWrite(device,&b.header,sizeof(b.header)));
            nextSlot=(nextSlot+1)%bufferCount;
        }
    }
    void seek(double seconds,bool p){
        clear();
        engine->reset(edition);
        seekBaseFrame=uint64_t(std::clamp(seconds,0.0,duration())*48000);
        std::array<int16_t,framesPerBuffer*2> scratch{
        };
        uint64_t left=seekBaseFrame;
        while(left){
            auto n=engine->renderAudio(scratch.data(),size_t(std::min<uint64_t>(left,framesPerBuffer)));
            if(!n)throw std::runtime_error("Seek beyond audio");
            left-=n;
        }
        check(waveOutPause(device));
        paused=p;
        pump();
        if(!paused)check(waveOutRestart(device));
    }
    void pause(bool p){
        paused=p;
        check(p?waveOutPause(device):waveOutRestart(device));
    }
    double position()const{
        MMTIME t{
        };
        t.wType=TIME_SAMPLES;
        check(waveOutGetPosition(device,&t,sizeof(t)));
        uint64_t n=0;
        if(t.wType==TIME_SAMPLES)n=t.u.sample;
        else if(t.wType==TIME_BYTES)n=t.u.cb/4;
        else if(t.wType==TIME_MS)n=uint64_t(t.u.ms)*48;
        else throw std::runtime_error("Unsupported audio clock format");
        return std::min(duration(),(seekBaseFrame+n)/48000.0);
    }
};
