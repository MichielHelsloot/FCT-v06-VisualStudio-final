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
    std::filesystem::path assetDirectory;
    unique_ptr<Tracker> introTracker,endTracker;
    array<Scene,37> scenes{
    };
    array<Overlay,13> overlays{
    };
    unique_ptr<Starfield> star;
    int starTick=0,updateIndex=0,previousSampleBoundary=0,pendingSampleOffset=0,starRefreshCount=originalStarRefreshCount;
    vector<int16_t> pending;
    bool anniversary=false;
    int videoRefreshCount=0;
    float gain=0;
    static constexpr double videoRefreshHz=50.35,starRefreshHz=49.851488;
    static constexpr int outputSampleRate = 48000;
    static constexpr int crossfadeUpdates = 256;
    static constexpr double endingFadeUpdates = 128.;
    static constexpr int originalStarRefreshCount = 5926;
    static constexpr int anniversaryStarRefreshCount = 6149;
    // Generate one tracker-update interval, then queue interleaved PCM.
    void generateAudioInterval(){
        pending.clear();
        pendingSampleOffset=0;
        if(updateIndex>=videoRefreshCount*2+starRefreshCount)return;
        bool video=updateIndex<videoRefreshCount*2;
        int sectionUpdateIndex=video?updateIndex:updateIndex-videoRefreshCount*2;
        introTracker->update(video?100:50);
        if(!video)endTracker->update(50);
        int sampleBoundary=int(nearbyint(video?(sectionUpdateIndex+1)*outputSampleRate/100.7:(videoRefreshCount/videoRefreshHz+(sectionUpdateIndex+1)/starRefreshHz)*outputSampleRate));
        auto introAudio=SoftwareMixer::mix(*introTracker,sampleBoundary-previousSampleBoundary);
        vector<array<double,2>> endAudio;
        if(!video)endAudio=SoftwareMixer::mix(*endTracker,sampleBoundary-previousSampleBoundary);
        int crossfadeStep=min(crossfadeUpdates,sectionUpdateIndex+1);
        double endingFade=min(1.,(starRefreshCount-sectionUpdateIndex-1)/endingFadeUpdates);
        for(int j=0;j<sampleBoundary-previousSampleBoundary;j++)for(int c=0;c<2;c++){
            float v=video?float(introAudio[j][c]*min(crossfadeUpdates,sectionUpdateIndex+2)/crossfadeUpdates):float((introAudio[j][c]*(crossfadeUpdates-crossfadeStep)/crossfadeUpdates+endAudio[j][c]*crossfadeStep/crossfadeUpdates)*endingFade);
            pending.push_back(int16_t(int(clamp(v*gain,-32768.f,32767.f))));
        }
        previousSampleBoundary=sampleBoundary;
        ++updateIndex;
    }
    public:
    explicit DemoEngine(const std::filesystem::path& path):data(read(path/"WM-FCT.EXE.FLAT")),assetDirectory(path){
        if(data.size()!=7422992)throw runtime_error("Invalid flat image");
        for(int j=0;j<12;j++)periods[j]=u32(data,0x1816cc+4*j);
        memcpy(scenes.data(),data.data()+0x1103cc,sizeof(scenes));
        for(auto s:scenes)videoRefreshCount+=s.count*s.interval;
        for(int j=1;j<=12;j++)overlays[j]=makeOverlay(data,j);
        reset(false);
    }
    void reset(bool edition){
        anniversary=edition;
        star.reset();
        starTick=0;
        updateIndex=previousSampleBoundary=pendingSampleOffset=0;
        pending.clear();
        introTracker=make_unique<Tracker>(assetDirectory/"solflr_2_embedded.s3m",periods);
        endTracker=make_unique<Tracker>(assetDirectory/"endtune_embedded.s3m",periods);
        starRefreshCount=edition?anniversaryStarRefreshCount:originalStarRefreshCount;
        gain=float(.85*32767/0x1.17a47ap+1);
    }
    void setGain(float g){
        gain=g;
    }
    size_t durationFrames()const{
        return size_t(nearbyint((videoRefreshCount/videoRefreshHz+starRefreshCount/starRefreshHz)*outputSampleRate));
    }
    size_t renderAudio(int16_t* out,size_t frames){
        size_t n=0;
        while(n<frames*2){
            if(pendingSampleOffset==int(pending.size()))generateAudioInterval();
            if(pending.empty())break;
            size_t count=min(frames*2-n,pending.size()-pendingSampleOffset);
            copy_n(pending.data()+pendingSampleOffset,count,out+n);
            pendingSampleOffset+=int(count);
            n+=count;
        }
        return n/2;
    }
    void renderVideo(size_t sample,array<uint32_t,128000>& pixels,int& height){
        double tick=sample*videoRefreshHz/outputSampleRate;
        if(tick<videoRefreshCount){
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
            int target=int((tick-videoRefreshCount)*starRefreshHz/videoRefreshHz)+1;
            if(!star||target<starTick){
                star=make_unique<Starfield>(data,anniversary);
                starTick=0;
            }
            while(starTick<target&&star->step())++starTick;
            star->render(pixels);
        }
    }
};
