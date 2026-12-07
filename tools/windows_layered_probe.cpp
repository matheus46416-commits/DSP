// Standalone Windows composition experiment; no Qt window ownership conflicts.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cmath>
#include <chrono>
int main() {
    constexpr int w=240,h=240;
    HWND windows[8]{};
    HDC screen=GetDC(nullptr), dc=CreateCompatibleDC(screen);
    BITMAPINFO info{};
    info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=w; info.bmiHeader.biHeight=-h;
    info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32;
    info.bmiHeader.biCompression=BI_RGB;
    void* bits=nullptr;
    HBITMAP bitmap=CreateDIBSection(screen,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!dc || !bitmap || !bits) return 1;
    auto old=SelectObject(dc,bitmap);
    for(int i=0;i<8;++i) {
        windows[i]=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,
            L"STATIC",L"DSP composition probe",WS_POPUP,0,0,w,h,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!windows[i]) { std::printf("CreateWindow error %lu\n",GetLastError()); return 2; }
    }
    POINT src{0,0}; SIZE size{w,h}; BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    auto start=std::chrono::steady_clock::now();
    unsigned frames=0;
    while(std::chrono::steady_clock::now()-start<std::chrono::seconds(30)) {
        auto tick=std::chrono::steady_clock::now();
        MSG msg; while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        if(GetAsyncKeyState(VK_ESCAPE)&0x8000) break;
        int cx=120+int(35*std::sin(frames*.08));
        auto p=static_cast<unsigned long*>(bits);
        for(int y=0;y<h;++y) for(int x=0;x<w;++x) {
            int dx=x-cx,dy=y-120;
            p[y*w+x]=(dx*dx+dy*dy<65*65)?0xff4080e0UL:0;
        }
        for(int i=0;i<8;++i) {
            POINT dst{20+(i%4)*170,60+(i/4)*190};
            if(!UpdateLayeredWindow(windows[i],screen,&dst,&size,dc,&src,0,&blend,ULW_ALPHA)){
                std::printf("UpdateLayeredWindow error %lu\n",GetLastError());return 3;
            }
            if(!frames) ShowWindow(windows[i],SW_SHOWNOACTIVATE);
        }
        ++frames;
        auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-tick).count();
        if(ms<16) Sleep(DWORD(16-ms));
    }
    double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::printf("frames=%u seconds=%.3f updates_per_window_hz=%.3f\n",frames,seconds,frames/seconds);
    for(auto hwnd:windows) DestroyWindow(hwnd);
    SelectObject(dc,old); DeleteObject(bitmap); DeleteDC(dc); ReleaseDC(nullptr,screen);
}
