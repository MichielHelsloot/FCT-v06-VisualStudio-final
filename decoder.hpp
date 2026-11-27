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
constexpr size_t videoDataOffset=0x191c30, horizontalLookupOffset=0x1107ec;
constexpr int videoWidth = 320;
constexpr int videoHeight = 200;
constexpr int packedFrameBytes = 2000;
constexpr unsigned videoFrameCount = 2886;
constexpr size_t videoDataEnd = 0x712f10;
using Frame = std::array<B, videoWidth * videoHeight>;
inline Frame decode(const std::vector<B>& originalData,unsigned frameIndex,unsigned mode){
    if(frameIndex>=videoFrameCount || originalData.size()<videoDataEnd) throw std::runtime_error("invalid image/frame");
    Frame frame{};
    size_t sourceOffset=videoDataOffset+packedFrameBytes*frameIndex;
    // Expand the packed source into every fourth output scanline.
    for(int y=0;y<50;y++) for(int x=0;x<40;x++){
        unsigned packedByte=originalData[sourceOffset], adjacentNibbles=(packedByte>>4)|(unsigned(originalData[sourceOffset+1]&15)<<4);
        ++sourceOffset;
        auto destination=frame.begin()+y*1280+2+x*8;
        std::copy_n(originalData.begin()+horizontalLookupOffset+4*packedByte,4,destination);
        if(x!=39) std::copy_n(originalData.begin()+horizontalLookupOffset+4*adjacentNibbles,4,destination+4);
    }
    // Interpolate between neighbouring expanded scanlines.
    for(int y=0;y<49;y++) for(int x=0;x<320;x++) frame[y*1280+640+x]=(frame[y*1280+x]+frame[y*1280+1280+x])/2;
    // Fill alternate scanlines using the selected original display mode.
    for(int y=0;y<100;y++) for(int x=0;x<320;x++) frame[y*640+320+x]=mode==2?frame[y*640+319-x]:mode==0?frame[y*640+x]/2:frame[y*640+x];
    return frame;
}
