// Reconstructed 320x400 starfield and scrolling bitmap text.
// The duplicated surface models VGA circular display addressing.
// Anniversary credits are a modern addition; original text remains unchanged.
#pragma once
#include <array>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <stdexcept>
#include <string>
// Software model of E806, E980, EB34, EC0C and ED53.
class Starfield {
    using B=uint8_t;
    const std::vector<B>& originalData;
    struct Star {
        int x=0,y=0,z=0,previousX=-1,previousY=-1;
    };
    std::array<Star,1500> stars{
    };
    // VGA planes represented as a linear 800-row surface (two copies of scroll area).
    std::array<B,320*800> vram{
    };
    std::array<B,320> scanline{
    };
    std::vector<std::string> lines;
    int coordinateIndexX=0,coordinateIndexY=1,scrollOffset=0,displayScroll=0,glyphRow=0;
    size_t textLine=0;
    bool ending=false,finished=false;
    unsigned word(size_t p) const {
        return originalData.at(p)|(unsigned(originalData.at(p+1))<<8);
    }
    int readCoordinate(int i) const {
        unsigned w=word(0x166b44+2*i);
        return 4*(w>=32768?int(w)-65536:int(w));
    }
    void generateLine(){
        scanline.fill(0);
        if(textLine>=lines.size())return;
        auto& s=lines[textLine];
        int width=0;
        for(unsigned char c:s)width+=word(0x166414+4*c);
        if(width>320)throw std::runtime_error("scroll line too wide");
        int x=(320-width)/2;
        for(unsigned char c:s){
            size_t g=0x166414+4*c;
            int w=word(g);
            size_t off=word(g+2);
            for(int j=0;j<w;++j)scanline.at(x++)=originalData.at(0x16f268+off+320*glyphRow+j);
        }
        if(++glyphRow==15){
            glyphRow=0;
            ++textLine;
        }
    }
    void spawn(){
        for(auto& s:stars)if(!s.z){
            s={
                readCoordinate(coordinateIndexX),readCoordinate(coordinateIndexY),4096,-1,-1
            };
            coordinateIndexX=(coordinateIndexX+1)%1500;
            if(++coordinateIndexY==1500){
                coordinateIndexY=0;
                if(++coordinateIndexX==1500)coordinateIndexX=0;
                if(coordinateIndexX==coordinateIndexY)++coordinateIndexX;
            }
            return;
        }
    }
    B& pixel(int x,int y){
        return vram.at(y*320+x);
    }
    int updateStars(){
        int active=0;
        for(auto& s:stars){
            if(!s.z)continue;
            ++active;
            if(s.previousX>=0){
                auto& p=pixel(s.previousX,s.previousY);
                if(p>=235)p=0;
            }
            if(s.z<2){
                s.z=0;
                continue;
            }
            int x=160+s.x*256/s.z,y=200+s.y*256/s.z;
            if(x<0||x>=319||y+scrollOffset<0||y>=399){
                s.z=1;
                continue;
            }
            y+=scrollOffset;
            s.previousX=x;
            s.previousY=y;
            auto& p=pixel(x,y);
            if(p==0||p>=235)p=B(239+(s.z>>8));
            s.z-=20;
            if(s.z<0)s.z=1;
        }
        return active;
    }
    public:
    explicit Starfield(const std::vector<B>& data, bool anniversary=false):originalData(data){
        std::string s;
        for(size_t p=0x16ec4c;originalData.at(p);++p){
            if(originalData[p]==13){
                lines.push_back(s);
                s.clear();
            }
            else s+=char(originalData[p]);
        }
        if(!s.empty())lines.push_back(s);
        if(anniversary){
            for(const char* t:{
                "","","WINDOWS 11 PORT","","BY","","CHATGPT","","AND","","MICHIEL HELSLOOT (MIG)","","(C) 2026","",""
            })lines.emplace_back(t);
        }
        generateLine();
    }
    bool step(){
        if(finished)return false;
        if(ending){
            if(!updateStars())finished=true;
            return !finished;
        }
        displayScroll=scrollOffset;
        std::copy(scanline.begin(),scanline.end(),vram.begin()+(398+scrollOffset)*320);
        if(scrollOffset>=2)std::copy(scanline.begin(),scanline.end(),vram.begin()+(scrollOffset-2)*320);
        if(textLine>=lines.size()){
            std::fill_n(vram.begin()+(399+scrollOffset)*320,320,0);
            ending=true;
            return true;
        }
        generateLine();
        std::copy(scanline.begin(),scanline.end(),vram.begin()+(399+scrollOffset)*320);
        if(scrollOffset>=1)std::copy(scanline.begin(),scanline.end(),vram.begin()+(scrollOffset-1)*320);
        for(int i=0;i<8;++i)spawn();
        updateStars();
        scrollOffset=(scrollOffset+1)%400;
        return true;
    }
    bool fading()const{
        return ending;
    }
    void render(std::array<uint32_t,128000>& out)const{
        for(int y=0;y<400;++y)for(int x=0;x<320;++x){
            size_t p=0x165f8c+3*vram[(y+displayScroll)*320+x];
            auto c=[](unsigned v){
                return (v<<2)|(v>>4);
            };
            out[y*320+x]=(c(originalData[p])<<16)|(c(originalData[p+1])<<8)|c(originalData[p+2]);
        }
    }
};
