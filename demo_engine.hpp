// Platform-independent sequencing and PCM generation.
// Video uses two tracker updates per refresh; the scroller uses one.
// Both tracker contexts remain independent during the 256-step crossfade.
// Preserve floating-point operation order and fixed reference gain.
#pragma once
#include "software_mixer.hpp"
#include "effects.hpp"
#include "starfield.hpp"
#include <memory>
#include <cstring>
class DemoEngine {
    Bytes data;
    array<unsigned,12> periods{
    };
    std::filesystem::path root;
    unique_ptr<Tracker> a,b;
    array<Scene,37> scenes{
    };
    array<Overlay,13> overlays{
    };
    unique_ptr<Starfield> star;
    int starTick=0,block=0,last=0,offset=0,st=5926;
    vector<int16_t> pending;
    bool anniversary=false;
    int total=0;
    float gain=0;
    static constexpr double vh=50.35,sh=49.851488;
    void next(){
        pending.clear();
        offset=0;
        if(block>=total*2+st)return;
        bool video=block<total*2;
        int k=video?block:block-total*2;
        a->update(video?100:50);
        if(!video)b->update(50);
        int pos=int(nearbyint(video?(k+1)*48000/100.7:(total/vh+(k+1)/sh)*48000));
        auto x=SoftwareMixer::mix(*a,pos-last);
        vector<array<double,2>> y;
        if(!video)y=SoftwareMixer::mix(*b,pos-last);
        int fade=min(256,k+1);
        double tail=min(1.,(st-k-1)/128.);
        for(int j=0;j<pos-last;j++)for(int c=0;c<2;c++){
            float v=video?float(x[j][c]*min(256,k+2)/256):float((x[j][c]*(256-fade)/256+y[j][c]*fade/256)*tail);
            pending.push_back(int16_t(int(clamp(v*gain,-32768.f,32767.f))));
        }
        last=pos;
        ++block;
    }
    public:
    explicit DemoEngine(const std::filesystem::path& path):data(read(path/"WM-FCT.EXE.FLAT")),root(path){
        if(data.size()!=7422992)throw runtime_error("Invalid flat image");
        for(int j=0;j<12;j++)periods[j]=u32(data,0x1816cc+4*j);
        memcpy(scenes.data(),data.data()+0x1103cc,sizeof(scenes));
        for(auto s:scenes)total+=s.count*s.interval;
        for(int j=1;j<=12;j++)overlays[j]=makeOverlay(data,j);
        reset(false);
    }
    void reset(bool edition){
        anniversary=edition;
        star.reset();
        starTick=0;
        block=last=offset=0;
        pending.clear();
        a=make_unique<Tracker>(root/"solflr_2_embedded.s3m",periods);
        b=make_unique<Tracker>(root/"endtune_embedded.s3m",periods);
        st=edition?6149:5926;
        gain=float(.85*32767/0x1.17a47ap+1);
    }
    void setGain(float g){
        gain=g;
    }
    size_t durationFrames()const{
        return size_t(nearbyint((total/vh+st/sh)*48000));
    }
    size_t renderAudio(int16_t* out,size_t frames){
        size_t n=0;
        while(n<frames*2){
            if(offset==int(pending.size()))next();
            if(pending.empty())break;
            size_t count=min(frames*2-n,pending.size()-offset);
            copy_n(pending.data()+offset,count,out+n);
            offset+=int(count);
            n+=count;
        }
        return n/2;
    }
    void renderVideo(size_t sample,array<uint32_t,128000>& pixels,int& height){
        double tick=sample*vh/48000;
        if(tick<total){
            star.reset();
            starTick=0;
            height=200;
            int t=int(tick),i=0;
            while(i<36&&t>=scenes[i].count*scenes[i].interval){
                t-=scenes[i].count*scenes[i].interval;
                ++i;
            }
            auto s=scenes[i];
            auto f=decode(data,s.start+s.direction*(t/s.interval),s.mode);
            composite(f,data,overlays.at(s.overlay));
            auto pal=paletteAt(data,scenes.data(),37,int(tick));
            for(size_t j=0;j<f.size();j++)pixels[j]=pal[f[j]];
        }
        else{
            height=400;
            int target=int((tick-total)*sh/vh)+1;
            if(!star||target<starTick){
                star=make_unique<Starfield>(data,anniversary);
                starTick=0;
            }
            while(starTick<target&&star->step())++starTick;
            star->render(pixels);
        }
    }
};
