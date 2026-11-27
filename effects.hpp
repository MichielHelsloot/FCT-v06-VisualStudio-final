// Original scene records, palette transitions and indexed-pixel overlays.
// Scene layout must remain seven consecutive 32-bit integers (28 bytes).
// Palette effect: source and target nibbles, duration exponent, delay in ticks.
#pragma once
#include "decoder.hpp"
struct Scene {
    int32_t count,start,direction,interval,mode,overlay,effect;
};
using Palette=std::array<uint32_t,256>;
using Overlay=std::array<B,10240>;
inline unsigned word(const std::vector<B>& m,size_t p){
    return m.at(p)|(unsigned(m.at(p+1))<<8);
}
inline unsigned dword(const std::vector<B>& m,size_t p){
    return word(m,p)|(word(m,p+2)<<16);
}
inline uint32_t rgb(const B* p){
    auto c=[](unsigned v){
        return (v<<2)|(v>>4);
    };
    return (c(p[0])<<16)|(c(p[1])<<8)|c(p[2]);
}
inline Overlay makeOverlay(const std::vector<B>& m,int index){
    Overlay out{
    };
    if(!index)return out;
    if(index<1||index>12)throw std::runtime_error("overlay index");
    size_t p=dword(m,0x182158+4*(index-1));
    if(!p)return out;
    unsigned width=0;
    for(size_t q=p;m.at(q)!=13;++q)width+=word(m,0x181a58+4*m.at(q));
    if(width>320)throw std::runtime_error("overlay width");
    unsigned x=(320-width)/2;
    for(;m.at(p)!=13;++p){
        size_t g=0x181a58+4*m.at(p);
        unsigned w=word(m,g),off=word(m,g+2);
        for(unsigned y=0;y<32;++y)for(unsigned j=0;j<w;++j)out.at(y*320+x+j)=m.at(0x182230+off+y*320+j);
        x+=w;
    }
    return out;
}
inline void composite(Frame& f,const std::vector<B>& m,const Overlay& o){
    for(int y=0;y<13;++y)std::copy_n(m.begin()+0x712f40+y*49,49,f.begin()+0x4c9+y*320);
    for(size_t j=0;j<o.size();++j)if(o[j])f[0xc580+j]=o[j];
}
inline Palette paletteAt(const std::vector<B>& m,const Scene* scenes,int count,int tick){
    Palette p{
    };
    for(int j=0;j<32;++j)p[j]=rgb(&m[0x1100cc+3*j]);
    for(int j=0;j<16;++j){
        p[224+j]=rgb(&m[0x712f10+3*j]);
        p[240+j]=rgb(&m[0x182128+3*j]);
    }
    // E02F/E788: update palette independently of decoded video frames.
    int elapsed=0;
    for(int i=0;i<count&&elapsed<=tick;++i){
        auto s=scenes[i];
        unsigned e=s.effect;
        int local=tick-elapsed;
        int duration=s.count*s.interval;
        int delay=e>>16;
        int shift=(e>>8)&15;
        int steps=1<<shift;
        if(e&&local>=delay){
            int k=std::min(steps,std::min(local,duration-1)-delay);
            if(k>=0){
                for(int j=0;j<32;++j){
                    B v[3];
                    for(int c=0;c<3;++c){
                        int a=m[0x1100cc+96*(e&15)+3*j+c],b=m[0x1100cc+96*((e>>4)&15)+3*j+c];
                        int n=(b-a)*k;
                        v[c]=B(a+(n>=0?n/steps:-((-n+steps-1)/steps)));
                    }
                    p[j]=rgb(v);
                }
            }
        }
        elapsed+=duration;
    }
    return p;
}
