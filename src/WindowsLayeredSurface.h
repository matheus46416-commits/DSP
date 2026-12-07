#pragma once
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <cstddef>

namespace dsp {
// Native presentation resource, independent of Qt's backing HWND.
// GUI-thread ownership; callers must route input and manage visibility.
class WindowsLayeredSurface {
    HWND window_ = nullptr;
    HDC dc_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ previous_ = nullptr;
    unsigned char *bits_ = nullptr;
    int width_ = 0, height_ = 0;
    void releaseBuffer() {
        if (dc_ && previous_) SelectObject(dc_, previous_);
        if (bitmap_) DeleteObject(bitmap_);
        if (dc_) DeleteDC(dc_);
        dc_ = nullptr; bitmap_ = nullptr; previous_ = nullptr;
        bits_ = nullptr; width_ = height_ = 0;
    }
public:
    WindowsLayeredSurface() = default;
    WindowsLayeredSurface(const WindowsLayeredSurface&) = delete;
    WindowsLayeredSurface& operator=(const WindowsLayeredSurface&) = delete;
    ~WindowsLayeredSurface() {
        if (window_) DestroyWindow(window_);
        releaseBuffer();
    }
    HWND handle() const { return window_; }
    void hide() { if (window_) ShowWindow(window_, SW_HIDE); }
    bool present(const unsigned char *rgba, int width, int height, POINT position) {
        if (!rgba || width <= 0 || height <= 0) return false;
        if (!window_) {
            window_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW |
                WS_EX_TOPMOST | WS_EX_NOACTIVATE, L"STATIC", L"", WS_POPUP,
                position.x, position.y, width, height, nullptr, nullptr,
                GetModuleHandleW(nullptr), nullptr);
            if (!window_) return false;
        }
        HDC screen = GetDC(nullptr);
        if (!screen) { hide(); return false; }
        if (width != width_ || height != height_) {
            releaseBuffer();
            dc_ = CreateCompatibleDC(screen);
            BITMAPINFO info{};
            info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = width;
            info.bmiHeader.biHeight = -height;
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            info.bmiHeader.biCompression = BI_RGB;
            void *memory = nullptr;
            if (dc_) bitmap_ = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &memory, nullptr, 0);
            if (bitmap_ && memory) previous_ = SelectObject(dc_, bitmap_);
            if (!previous_ || previous_ == HGDI_ERROR) {
                previous_ = nullptr;
                releaseBuffer();
                ReleaseDC(nullptr, screen);
                hide();
                return false;
            }
            bits_ = static_cast<unsigned char*>(memory);
            width_ = width; height_ = height;
        }
        // Input is bottom-up RGBA with premultiplied color channels.
        for (int y = 0; y < height; ++y) {
            const auto *src = rgba + std::size_t(height-1-y)*width*4;
            auto *dst = bits_ + std::size_t(y)*width*4;
            for (int x = 0; x < width; ++x, src += 4, dst += 4) {
                dst[0] = std::min(src[2], src[3]);
                dst[1] = std::min(src[1], src[3]);
                dst[2] = std::min(src[0], src[3]);
                dst[3] = src[3];
            }
        }
        POINT origin{};
        SIZE size{width,height};
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        const bool ok = UpdateLayeredWindow(window_,screen,&position,&size,dc_,&origin,0,&blend,ULW_ALPHA);
        ReleaseDC(nullptr,screen);
        if (ok) ShowWindow(window_, SW_SHOWNOACTIVATE);
        else hide();
        return ok;
    }
};
}
#endif
