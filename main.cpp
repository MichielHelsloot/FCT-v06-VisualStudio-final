// Windows presentation and input adapter for the reconstructed demo.
// Anniversary is the default; F3 restarts in the alternate edition.
// Audio playback position drives visual timing independently of repaint rate.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <chrono>
#include <cstring>
#include <iterator>
#include "effects.hpp"
#include "starfield.hpp"
#include <memory>
#include "audio.hpp"
static_assert(sizeof(Scene)==28);
std::vector<B> demoData;
std::array<Scene,37> scenes;
std::array<uint32_t,128000> pixels{};
int imageHeight=200;
bool anniversary=true;
constexpr double videoHz=50.35, starHz=49.851488;
std::unique_ptr<Starfield> star;
int starTick=0;
bool seekPending=false, editionPending=false, pausePending=false;
bool paused=false;
double tick=0;
int total=0;
bool fullscreen=false;
WINDOWPLACEMENT savedPlacement{sizeof(WINDOWPLACEMENT)};

// Switch between windowed and fullscreen display.
void toggleFullscreen(HWND h) {
    if (!fullscreen) {
        MONITORINFO mi{sizeof(MONITORINFO)};
        if (!GetWindowPlacement(h,&savedPlacement)||!GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi))return;
        SetWindowLongPtrW(h,GWL_STYLE,WS_POPUP|WS_VISIBLE);
        SetWindowPos(h,HWND_TOP,mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right-mi.rcMonitor.left,mi.rcMonitor.bottom-mi.rcMonitor.top,SWP_FRAMECHANGED);
        fullscreen=true;
    } else {
        SetWindowLongPtrW(h,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);
        SetWindowPlacement(h,&savedPlacement);
        SetWindowPos(h,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);
        fullscreen=false;
    }
    InvalidateRect(h,nullptr,FALSE);
}

// Window messages, keyboard controls and double-buffered painting.
LRESULT CALLBACK wnd(HWND h,UINT m,WPARAM w,LPARAM l) {
    if (m==WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    if (m==WM_KEYDOWN) {
        switch (w) {
            case VK_F11:toggleFullscreen(h);
            break;
            case VK_ESCAPE:DestroyWindow(h);
            break;
            case VK_SPACE:paused=!paused;
            pausePending=true;
            break;
            case 'R':tick=0;
            seekPending=true;
            break;
            case VK_F2:tick=total;
            seekPending=true;
            break;
            case VK_F3:anniversary=!anniversary;
            star.reset();
            tick=0;
            editionPending=true;
            seekPending=true;
            SetWindowTextW(h,anniversary?L"F.C. TWENTE - v0.6 Anniversary":L"F.C. TWENTE - v0.6 Original");
            break;
            case VK_LEFT:tick-=5*50.35;
            seekPending=true;
            break;
            case VK_RIGHT:tick+=5*50.35;
            seekPending=true;
            break;
        }
        return 0;
    }
    if (m==WM_SIZE) {
        InvalidateRect(h,nullptr,FALSE);
        return 0;
    }
    if (m==WM_ERASEBKGND)return 1;
    if (m==WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(h,&ps);
        RECT r;
        GetClientRect(h,&r);
        int width=r.right,height=width*3/4;
        if (height>r.bottom) {
            height=r.bottom;
            width=height*4/3;
        }
        if (imageHeight==200 && height>=200) {
            height=(height/200)*200;
            width=height*4/3;
        }
        if (width<=0||height<=0) {
            EndPaint(h,&ps);
            return 0;
        }
        HDC mem=CreateCompatibleDC(dc);
        HBITMAP bmp=CreateCompatibleBitmap(dc,r.right,r.bottom);
        if (!mem||!bmp) {
            if (mem)DeleteDC(mem);
            if (bmp)DeleteObject(bmp);
            EndPaint(h,&ps);
            return 0;
        }
        auto old=SelectObject(mem,bmp);
        FillRect(mem,&r,(HBRUSH)GetStockObject(BLACK_BRUSH));
        BITMAPINFO bi{};
        bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth=320;
        bi.bmiHeader.biHeight=-imageHeight;
        bi.bmiHeader.biPlanes=1;
        bi.bmiHeader.biBitCount=32;
        SetStretchBltMode(mem,imageHeight==200 && height<200?HALFTONE:COLORONCOLOR);
        StretchDIBits(mem,(r.right-width)/2,(r.bottom-height)/2,width,height,0,0,320,imageHeight,pixels.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
        BitBlt(dc,0,0,r.right,r.bottom,mem,0,0,SRCCOPY);
        SelectObject(mem,old);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(h,&ps);
        return 0;
    }
    return DefWindowProcW(h,m,w,l);
}

// Load original assets and run the audio-clock-driven demo.
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int show) {
    try {
        wchar_t path[32768];
        DWORD len=GetModuleFileNameW(nullptr,path,32768);
        if (!len||len>=32768)throw std::runtime_error("Cannot resolve executable path");
        std::ifstream in(std::filesystem::path(path).parent_path()/L"assets"/L"WM-FCT.EXE.FLAT",std::ios::binary);
        demoData.assign(std::istreambuf_iterator<char>(in),{});
        if (demoData.size()!=7422992)throw std::runtime_error("Missing or invalid assets/WM-FCT.EXE.FLAT");
        std::memcpy(scenes.data(),demoData.data()+0x1103cc,sizeof(scenes));
        for (auto s:scenes) {
            if (s.count<=0||s.interval<=0||s.mode<0||s.mode>2||s.start<0||s.start>=2886||s.start+(s.count-1)*s.direction<0||s.start+(s.count-1)*s.direction>=2886)throw std::runtime_error("Invalid scene table");
            total+=s.count*s.interval;
        }
        WNDCLASSW wc{};
        wc.lpfnWndProc=wnd;
        wc.hInstance=inst;
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        wc.lpszClassName=L"FCTv02";
        RegisterClassW(&wc);
        HWND h=CreateWindowW(wc.lpszClassName,L"F.C. TWENTE - v0.6 Anniversary",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,960,750,nullptr,nullptr,inst,nullptr);
        if (!h)throw std::runtime_error("Window creation failed");
        ShowWindow(h,show);
        Audio audio;
        auto assetPath=std::filesystem::path(path).parent_path()/L"assets";
        auto loadAudio=[&] {
            audio.load(assetPath,anniversary);
        };
        loadAudio();
        int lastTick=-1;
        std::array<Overlay,13> overlays{};
        for (int j=1;j<=12;++j)overlays[j]=makeOverlay(demoData,j);
        audio.seek(0,false);
        for (;;) {
            MSG msg;
            while (PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
                if (msg.message==WM_QUIT)return 0;
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            if (editionPending) {
                loadAudio();
                editionPending=false;
            }
            if (seekPending) {
                tick=std::clamp(tick,0.0,audio.duration()*videoHz);
                audio.seek(tick/videoHz,paused);
                seekPending=false;
                lastTick=-1;
            }
            if (pausePending) {
                audio.pause(paused);
                pausePending=false;
            }
            audio.pump();
            tick=audio.position()*videoHz;
            if (tick<total) {
                if (star) {
                    star.reset();
                    starTick=0;
                    lastTick=-1;
                }
                imageHeight=200;
                int t=int(tick),i=0;
                while (i<36&&t>=scenes[i].count*scenes[i].interval) {
                    t-=scenes[i].count*scenes[i].interval;
                    ++i;
                }
                auto s=scenes[i];
                int n=s.start+s.direction*(t/s.interval);
                if (int(tick)!=lastTick) {
                    auto f=decode(demoData,n,s.mode);
                    composite(f,demoData,overlays.at(s.overlay));
                    auto pal=paletteAt(demoData,scenes.data(),37,int(tick));
                    for (size_t j=0;j<f.size();++j)pixels[j]=pal[f[j]];
                    lastTick=int(tick);
                    InvalidateRect(h,nullptr,FALSE);
                }
            } else {
                int target=int((tick-total)*starHz/videoHz)+1;
                bool changed=false;
                if (!star||target<starTick) {
                    star=std::make_unique<Starfield>(demoData,anniversary);
                    starTick=0;
                    changed=true;
                }
                while (starTick<target) {
                    if (!star->step()) {
                        DestroyWindow(h);
                        return 0;
                    }
                    ++starTick;
                    changed=true;
                }
                if (changed||imageHeight!=400) {
                    imageHeight=400;
                    star->render(pixels);
                    InvalidateRect(h,nullptr,FALSE);
                }
            }
            if (audio.position()>=audio.duration()) {
                DestroyWindow(h);
                return 0;
            }
            Sleep(2);
        }
    } catch (const std::exception& e) {
        MessageBoxA(nullptr,e.what(),"FCT error",MB_ICONERROR);
        return 1;
    }
}
