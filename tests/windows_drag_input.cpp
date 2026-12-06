// Test-only helper: sends documented Win32 mouse input to the two DSP windows
// on the isolated test desktop. No hooks, keyboard capture, or process memory access.
#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <vector>
#include <string>
#include <iostream>
struct Window {HWND hwnd;RECT rect;};
static BOOL CALLBACK collect(HWND hwnd,LPARAM data) {
    wchar_t title[512];GetWindowTextW(hwnd,title,512);
    if(IsWindowVisible(hwnd)&&std::wstring(title).starts_with(L"DSP \u00b7 ")) {
        RECT r;GetWindowRect(hwnd,&r);reinterpret_cast<std::vector<Window>*>(data)->push_back({hwnd,r});
    }
    return TRUE;
}
static bool button(DWORD flags) {INPUT input{};input.type=INPUT_MOUSE;input.mi.dwFlags=flags;return SendInput(1,&input,sizeof(INPUT))==1;}
int main() {
    SetProcessDPIAware();std::vector<Window> windows;EnumWindows(collect,reinterpret_cast<LPARAM>(&windows));
    if(windows.size()!=2){std::cerr<<"Expected two DSP windows, found "<<windows.size()<<'\n';return 2;}
    for(auto &window:windows) {
        const auto old=window.rect;const int x=old.left+145,y=old.top+242;
        if(!SetCursorPos(x,y)||!button(MOUSEEVENTF_LEFTDOWN))return 3;
        Sleep(100);
        for(int i=1;i<=8;++i){SetCursorPos(x+80*i/8,y-56*i/8);Sleep(30);}
        if(!button(MOUSEEVENTF_LEFTUP))return 4;
        Sleep(150);RECT current;GetWindowRect(window.hwnd,&current);
        if(current.left!=old.left+80||current.top!=old.top-56){std::cerr<<"Drag failed: "<<old.left<<','<<old.top<<" -> "<<current.left<<','<<current.top<<'\n';return 5;}
    }
    std::cout<<"PASS: two DSP windows moved by real Win32 SendInput mouse events\n";
}
