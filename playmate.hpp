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
    int lo=0,hi=0,vol=0,c4=0;
    bool loop=false;
};
struct Voice{
    int ins=0,vol=0,pan=0,period=0,target=0;
    double pos=0;
    bool on=false;
    array<int,256> mem{
    };
    Event ev;
};
struct Tracker{
    vector<Sample> samples;
    vector<array<array<Event,32>,64>> patterns;
    vector<int> orders;
    vector<Voice> voices;
    array<unsigned,12> periods;
    int acc=0,tick=0,row=0,order=0,speed,bpm,jump=-1,loops=0;
    bool done=false,fast;
    Tracker(const std::filesystem::path& path,array<unsigned,12> pp):periods(pp){
        auto b=read(path);
        int o=u16(b,32),i=u16(b,34),p=u16(b,36);
        speed=b.at(49);
        bpm=b.at(50);
        fast=u16(b,38)&64;
        for(int j=0;j<o;j++)orders.push_back(b.at(96+j));
        samples.resize(i+1);
        for(int j=0;j<i;j++){
            size_t a=u16(b,96+o+2*j)*16;
            if(b.at(a)!=1)continue;
            auto &s=samples[j+1];
            size_t ptr=((unsigned(b.at(a+13))<<16)|u16(b,a+14))*16,n=u32(b,a+16);
            s.lo=u32(b,a+20);
            s.hi=u32(b,a+24);
            s.loop=b.at(a+31)&1;
            s.vol=b.at(a+28);
            s.c4=u32(b,a+32);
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
        for(int j=0;j<count;j++)voices[j].pan=b.at(64+j)<8?3:12;
    }
    void trigger(Voice& c,Event e,int offset=0,bool porta=false){
        if(e.i&&!samples.at(e.i).s.empty()){
            c.ins=e.i;
            c.vol=samples[c.ins].vol;
        }
        if(e.v<=64)c.vol=e.v;
        if(e.n==254){
            c.on=false;
            return;
        }
        if(e.n==255||!c.ins)return;
        auto &s=samples[c.ins];
        int per=((periods.at(e.n&15)<<4)>>(e.n>>4))*8363/s.c4;
        if(porta&&c.on){
            c.target=per;
            return;
        }
        c.period=c.target=per;
        c.pos=offset;
        c.on=true;
    }
    void effect(Voice& c){
        auto e=c.ev;
        int x=e.x;
        if(x)c.mem[e.e]=x;
        if(!x&&(e.e==4||e.e==6||e.e==7||e.e==15||e.e==17))x=c.mem[e.e];
        if(!tick&&!(e.e==19&&(x>>4)==13))trigger(c,e,e.e==15?x*256:0,e.e==7);
        if(e.e==19&&(x>>4)==13&&tick==(x&15))trigger(c,e);
        if(e.e==24&&!tick)c.pan=clamp(x/8-1,0,15);
        if(e.e==7&&tick&&c.target)c.period=c.period<c.target?min(c.period+x*4,c.target):max(c.period-x*4,c.target);
        if(e.e==6){
            if(tick&&x<224)c.period=max(1,c.period-x*4);
            else if(!tick&&(x>>4)==14)c.period=max(1,c.period-(x&15));
            else if(!tick&&(x>>4)==15)c.period=max(1,c.period-(x&15)*4);
        }
        if(e.e==17){
            int interval=x&15;
            if(tick&&interval&&tick%interval==0&&c.ins){
                c.pos=0;
                c.on=true;
                int m=x>>4;
                int d[]={
                    0,-1,-2,-4,-8,-16,0,0,0,1,2,4,8,16,0,0
                };
                c.vol=clamp(m==6?c.vol*160/256:m==7?c.vol/2:m==14?c.vol*384/256:m==15?c.vol*2:c.vol+d[m],0,64);
            }
        }
        if(e.e==4){
            int h=x>>4,l=x&15,d=0;
            if(!tick&&l==15)d=h;
            else if(!tick&&h==15)d=-l;
            else if(tick||fast)d=l==0?h:h==0?-l:0;
            c.vol=clamp(c.vol+d,0,64);
        }
    }
    void update(int nominal){
        if(done)return;
        acc+=0x6666*bpm/nominal;
        if(acc<65536)return;
        acc-=65536;
        if(!tick){
            for(size_t j=0;j<voices.size();j++){
                auto &c=voices[j];
                c.ev=patterns.at(orders.at(order))[row][j];
                if(c.ev.e==1&&c.ev.x)speed=c.ev.x;
                if(c.ev.e==2)jump=c.ev.x;
            }
        }
        for(auto &c:voices)effect(c);
        if(++tick>=speed){
            tick=0;
            row++;
            if(jump>=0){
                if(jump<=order)loops++;
                order=jump;
                row=0;
                jump=-1;
            }
            else if(row==64){
                row=0;
                order++;
            }
            if(order>=int(orders.size())||orders[order]==255)done=true;
        }
    }
};
