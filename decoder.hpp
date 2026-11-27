// Reconstructed video decoder (original routine 0xE5A8).
// Each source frame contains 2000 packed bytes. The original lookup table
// expands adjacent nibbles; interpolation and scanline modes produce 320x200.
// Modes: 0 half-intensity, 1 duplicate, 2 mirrored alternate scanlines.
#pragma once
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>
#include <algorithm>
#include <stdexcept>
using B=uint8_t;
constexpr size_t base=0x191c30, lut=0x1107ec;
using Frame=std::array<B,64000>;
inline Frame decode(const std::vector<B>& m,unsigned n,unsigned mode){
    if(n>=2886 || m.size()<0x712f10) throw std::runtime_error("invalid image/frame");
    Frame f{
    };
    size_t s=base+2000*n;
    for(int y=0;y<50;y++) for(int x=0;x<40;x++){
        unsigned a=m[s], b=(a>>4)|(unsigned(m[s+1]&15)<<4);
        ++s;
        auto d=f.begin()+y*1280+2+x*8;
        std::copy_n(m.begin()+lut+4*a,4,d);
        if(x!=39) std::copy_n(m.begin()+lut+4*b,4,d+4);
    }
    for(int y=0;y<49;y++) for(int x=0;x<320;x++) f[y*1280+640+x]=(f[y*1280+x]+f[y*1280+1280+x])/2;
    for(int y=0;y<100;y++) for(int x=0;x<320;x++) f[y*640+320+x]=mode==2?f[y*640+319-x]:mode==0?f[y*640+x]/2:f[y*640+x];
    return f;
}
