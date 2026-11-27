// PLAYMATE 32! behavioural reconstruction: S3M loading, tracker state and
// voice control. This is not the original source and does not mix PCM.
// The supported effects cover the two embedded songs, not arbitrary S3Ms.
// The 0x6666 timing scale and single-tick accumulator test are intentional.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <vector>
#include <string>
#include <stdexcept>
using namespace std;
using Bytes=vector<uint8_t>;
Bytes read(const std::filesystem::path& p){
    ifstream f(p,ios::binary);
    if(!f)throw runtime_error("Cannot open asset");
    return Bytes(istreambuf_iterator<char>(f),{
    });
}
unsigned u16(const Bytes& b,size_t p){
    return b.at(p)|(unsigned(b.at(p+1))<<8);
}
unsigned u32(const Bytes& b,size_t p){
    return u16(b,p)|(u16(b,p+2)<<16);
}
struct Event{
    int n=255,i=0,v=255,e=0,x=0;
};
struct Sample{
    vector<double> s;
    int loopStart=0,loopEnd=0,volume=0,referenceSampleRate=0;
    bool loop=false;
};
struct Voice{
    int instrumentIndex=0,volume=0,panPosition=0,period=0,target=0;
    double samplePosition=0;
    bool on=false;
    array<int,256> effectMemory{
    };
    Event currentEvent;
};
struct Tracker {
    static constexpr int trackerTimingScale = 0x6666;
    static constexpr int trackerTickThreshold = 65536;
    static constexpr int rowsPerPattern = 64;
    static constexpr int endOfOrders = 255;
    // S3M command numbers (A=1, B=2, etc.).
    enum Effect { SetSpeed=1, OrderJump=2, VolumeSlide=4, PitchSlideUp=6,
                  TonePortamento=7, SampleOffset=15, Retrigger=17,
                  Extended=19, SetPan=24 };
    vector<Sample> samples;
    vector<array<array<Event,32>,64>> patterns;
    vector<int> orders;
    vector<Voice> voices;
    array<unsigned,12> periods;
    int tickAccumulator=0,tick=0,row=0,order=0,speed,beatsPerMinute,pendingOrderJump=-1,loops=0;
    bool finished=false,fastVolumeSlides;
    Tracker(const std::filesystem::path& path,array<unsigned,12> periodTable):periods(periodTable){
        auto b=read(path);
        int o=u16(b,32),i=u16(b,34),p=u16(b,36);
        speed=b.at(49);
        beatsPerMinute=b.at(50);
        fastVolumeSlides=u16(b,38)&64;
        for(int j=0;j<o;j++)orders.push_back(b.at(96+j));
        samples.resize(i+1);
        for(int j=0;j<i;j++){
            size_t a=u16(b,96+o+2*j)*16;
            if(b.at(a)!=1)continue;
            auto &s=samples[j+1];
            size_t ptr=((unsigned(b.at(a+13))<<16)|u16(b,a+14))*16,n=u32(b,a+16);
            s.loopStart=u32(b,a+20);
            s.loopEnd=u32(b,a+24);
            s.loop=b.at(a+31)&1;
            s.volume=b.at(a+28);
            s.referenceSampleRate=u32(b,a+32);
            for(size_t k=0;k<n;k++)s.s.push_back((double(b.at(ptr+k))-128)/128);
        }
        patterns.resize(p);
        for(int j=0;j<p;j++){
            size_t a=u16(b,96+o+2*i+2*j)*16+2;
            for(int r=0;r<64;){
                int t=b.at(a++);
                if(!t){
                    r++;
                    continue;
                }
                Event e;
                if(t&32){
                    e.n=b.at(a++);
                    e.i=b.at(a++);
                }
                if(t&64)e.v=b.at(a++);
                if(t&128){
                    e.e=b.at(a++);
                    e.x=b.at(a++);
                }
                patterns[j][r][t&31]=e;
            }
        }
        int count=0;
        for(int j=0;j<32;j++)count+=b.at(64+j)<16;
        voices.resize(count);
        for(int j=0;j<count;j++)voices[j].panPosition=b.at(64+j)<8?3:12;
    }
    // Apply instrument and note events; portamento changes only the target period.
    void trigger(Voice& c,Event e,int offset=0,bool tonePortamento=false){
        if(e.i&&!samples.at(e.i).s.empty()){
            c.instrumentIndex=e.i;
            c.volume=samples[c.instrumentIndex].volume;
        }
        if(e.v<=64)c.volume=e.v;
        if(e.n==254){
            c.on=false;
            return;
        }
        if(e.n==255||!c.instrumentIndex)return;
        auto &s=samples[c.instrumentIndex];
        int notePeriod=((periods.at(e.n&15)<<4)>>(e.n>>4))*8363/s.referenceSampleRate;
        if(tonePortamento&&c.on){
            c.target=notePeriod;
            return;
        }
        c.period=c.target=notePeriod;
        c.samplePosition=offset;
        c.on=true;
    }
    // Process the subset of S3M effects used by the embedded modules.
    void effect(Voice& c){
        auto e=c.currentEvent;
        int x=e.x;
        if(x)c.effectMemory[e.e]=x;
        if(!x&&(e.e==VolumeSlide||e.e==PitchSlideUp||e.e==TonePortamento||e.e==SampleOffset||e.e==Retrigger))x=c.effectMemory[e.e];
        if(!tick&&!(e.e==Extended&&(x>>4)==13))trigger(c,e,e.e==SampleOffset?x*256:0,e.e==TonePortamento);
        if(e.e==Extended&&(x>>4)==13&&tick==(x&15))trigger(c,e);
        if(e.e==SetPan&&!tick)c.panPosition=clamp(x/8-1,0,15);
        if(e.e==TonePortamento&&tick&&c.target)c.period=c.period<c.target?min(c.period+x*4,c.target):max(c.period-x*4,c.target);
        if(e.e==PitchSlideUp){
            if(tick&&x<224)c.period=max(1,c.period-x*4);
            else if(!tick&&(x>>4)==14)c.period=max(1,c.period-(x&15));
            else if(!tick&&(x>>4)==15)c.period=max(1,c.period-(x&15)*4);
        }
        if(e.e==Retrigger){
            int interval=x&15;
            if(tick&&interval&&tick%interval==0&&c.instrumentIndex){
                c.samplePosition=0;
                c.on=true;
                int m=x>>4;
                int d[]={
                    0,-1,-2,-4,-8,-16,0,0,0,1,2,4,8,16,0,0
                };
                c.volume=clamp(m==6?c.volume*160/256:m==7?c.volume/2:m==14?c.volume*384/256:m==15?c.volume*2:c.volume+d[m],0,64);
            }
        }
        if(e.e==VolumeSlide){
            int h=x>>4,l=x&15,d=0;
            if(!tick&&l==15)d=h;
            else if(!tick&&h==15)d=-l;
            else if(tick||fastVolumeSlides)d=l==0?h:h==0?-l:0;
            c.volume=clamp(c.volume+d,0,64);
        }
    }
    // One hardware update can advance at most one tracker tick.
    void update(int updateFrequency){
        if(finished)return;
        tickAccumulator+=trackerTimingScale*beatsPerMinute/updateFrequency;
        if(tickAccumulator<trackerTickThreshold)return;
        tickAccumulator-=trackerTickThreshold;
        if(!tick){
            for(size_t j=0;j<voices.size();j++){
                auto &c=voices[j];
                c.currentEvent=patterns.at(orders.at(order))[row][j];
                if(c.currentEvent.e==SetSpeed&&c.currentEvent.x)speed=c.currentEvent.x;
                if(c.currentEvent.e==OrderJump)pendingOrderJump=c.currentEvent.x;
            }
        }
        for(auto &c:voices)effect(c);
        if(++tick>=speed){
            tick=0;
            row++;
            if(pendingOrderJump>=0){
                if(pendingOrderJump<=order)loops++;
                order=pendingOrderJump;
                row=0;
                pendingOrderJump=-1;
            }
            else if(row==rowsPerPattern){
                row=0;
                order++;
            }
            if(order>=int(orders.size())||orders[order]==endOfOrders)finished=true;
        }
    }
};
