// Modern software replacement for Gravis Ultrasound GF1 voice playback.
// Linear interpolation, loop wrapping and stereo accumulation are approximations
// of hardware behaviour, not a cycle-accurate GF1 emulation.
#pragma once
#include "playmate.hpp"
struct SoftwareMixer {
    static constexpr double periodClock = 14317056.0;
    static constexpr int outputSampleRate = 48000;
    static constexpr int maximumVolume = 64;
    static constexpr int maximumPan = 15;
    static vector<array<double,2>> mix(Tracker& tracker,int frameCount){
        vector<array<double,2>> output(frameCount);
        for(auto &voice:tracker.voices){
            if(!voice.on||!voice.period||!voice.instrumentIndex)continue;
            auto &sample=tracker.samples[voice.instrumentIndex];
            double sampleIncrement=periodClock/voice.period/outputSampleRate;
            bool loop=sample.loop&&sample.loopEnd>sample.loopStart;
            // Interpolate within each voice, preserving the reference summation order.
            for(int frameIndex=0;frameIndex<frameCount;frameIndex++){
                double samplePosition=voice.samplePosition+frameIndex*sampleIncrement;
                if(loop&&samplePosition>=sample.loopEnd)samplePosition=sample.loopStart+fmod(samplePosition-sample.loopStart,sample.loopEnd-sample.loopStart);
                size_t sampleIndex=size_t(samplePosition);
                bool valid=sampleIndex<sample.s.size();
                sampleIndex=min(sampleIndex,sample.s.size()-1);
                size_t nextSampleIndex=sampleIndex+1;
                if(loop&&nextSampleIndex>=size_t(sample.loopEnd))nextSampleIndex=sample.loopStart;
                nextSampleIndex=min(nextSampleIndex,sample.s.size()-1);
                double amplitude=(sample.s[sampleIndex]+(sample.s[nextSampleIndex]-sample.s[sampleIndex])*(samplePosition-floor(samplePosition)))*valid*voice.volume/maximumVolume;
                output[frameIndex][0]+=amplitude*(maximumPan-voice.panPosition)/maximumPan;
                output[frameIndex][1]+=amplitude*voice.panPosition/maximumPan;
            }
            voice.samplePosition+=frameCount*sampleIncrement;
            if(loop&&voice.samplePosition>=sample.loopEnd)voice.samplePosition=sample.loopStart+fmod(voice.samplePosition-sample.loopStart,sample.loopEnd-sample.loopStart);
            else if(voice.samplePosition>=sample.s.size())voice.on=false;
        }
        return output;
    }
};
