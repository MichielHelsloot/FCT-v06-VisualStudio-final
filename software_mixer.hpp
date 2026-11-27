// Modern software replacement for Gravis Ultrasound GF1 voice playback.
// Linear interpolation, loop wrapping and stereo accumulation are approximations
// of hardware behaviour, not a cycle-accurate GF1 emulation.
#pragma once
#include "playmate.hpp"
struct SoftwareMixer {
    static vector<array<double,2>> mix(Tracker& t,int n){
        vector<array<double,2>> out(n);
        for(auto &c:t.voices){
            if(!c.on||!c.period||!c.ins)continue;
            auto &s=t.samples[c.ins];
            double step=14317056.0/c.period/48000;
            bool loop=s.loop&&s.hi>s.lo;
            for(int k=0;k<n;k++){
                double pos=c.pos+k*step;
                if(loop&&pos>=s.hi)pos=s.lo+fmod(pos-s.lo,s.hi-s.lo);
                size_t idx=size_t(pos);
                bool valid=idx<s.s.size();
                idx=min(idx,s.s.size()-1);
                size_t next=idx+1;
                if(loop&&next>=size_t(s.hi))next=s.lo;
                next=min(next,s.s.size()-1);
                double y=(s.s[idx]+(s.s[next]-s.s[idx])*(pos-floor(pos)))*valid*c.vol/64;
                out[k][0]+=y*(15-c.pan)/15;
                out[k][1]+=y*c.pan/15;
            }
            c.pos+=n*step;
            if(loop&&c.pos>=s.hi)c.pos=s.lo+fmod(c.pos-s.lo,s.hi-s.lo);
            else if(c.pos>=s.s.size())c.on=false;
        }
        return out;
    }
};
