#pragma once
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef __SSE2__
#include <emmintrin.h>
#endif
#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <utility>

namespace dsp {
// Native presentation resource, independent of Qt's backing HWND.
// GUI-thread ownership; callers must route input and manage visibility.
class WindowsLayeredSurface {
public:
    using Input = std::function<std::optional<LRESULT>(HWND, UINT, WPARAM, LPARAM)>;
    static constexpr const wchar_t *ClassName = L"DSPIndependentLayeredSurface";
    // Source is bottom-up and already premultiplied; do not multiply alpha twice.
    static void copyPixels(const unsigned char *rgba, unsigned char *bgra, int width, int height) {
        for (int y = 0; y < height; ++y) {
            const auto *src = rgba + std::size_t(height-1-y)*width*4;
            auto *dst = bgra + std::size_t(y)*width*4;
            int x=0;
#ifdef __SSE2__
            for (; x+4<=width; x+=4,src+=16,dst+=16) {
                const auto p=_mm_loadu_si128(reinterpret_cast<const __m128i*>(src));
                const auto a=_mm_srli_epi32(p,24);
                const auto aa=_mm_or_si128(a,_mm_slli_epi32(a,8));
                const auto limit=_mm_or_si128(aa,_mm_slli_epi32(aa,16));
                const auto rb=_mm_and_si128(p,_mm_set1_epi32(0x00ff00ff));
                const auto swapped=_mm_or_si128(_mm_slli_epi32(rb,16),_mm_srli_epi32(rb,16));
                const auto bgraPixel=_mm_or_si128(swapped,_mm_andnot_si128(_mm_set1_epi32(0x00ff00ff),p));
                _mm_storeu_si128(reinterpret_cast<__m128i*>(dst),_mm_min_epu8(bgraPixel,limit));
            }
#endif
            for (; x < width; ++x, src += 4, dst += 4) {
                dst[0] = std::min(src[2], src[3]); dst[1] = std::min(src[1], src[3]);
                dst[2] = std::min(src[0], src[3]); dst[3] = src[3];
            }
        }
    }
private:
    Input input_;
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        if (msg == WM_NCCREATE) {
            auto *create = reinterpret_cast<CREATESTRUCTW *>(lp);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        }
        auto *self = reinterpret_cast<WindowsLayeredSurface *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCDESTROY) {
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            return DefWindowProcW(hwnd, msg, wp, lp);
        }
        if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
        if (self && self->input_) {
            // Nested Qt menus can destroy the owner: keep a local callback copy.
            const auto callback = self->input_;
            if (auto result = callback(hwnd, msg, wp, lp)) return *result;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    static bool registered() {
        static const bool ok = [] {
            WNDCLASSEXW wc{};
            wc.cbSize = sizeof(wc); wc.style = CS_DBLCLKS; wc.lpfnWndProc = windowProc;
            wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = ClassName;
            wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
            return RegisterClassExW(&wc) != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
        }();
        return ok;
    }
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
        input_ = {};
        if (window_) DestroyWindow(window_);
        releaseBuffer();
    }
    HWND handle() const { return window_; }
    void setInput(Input input) { input_ = std::move(input); }
    bool pointerOver() const { POINT p{}; return window_ && GetCursorPos(&p) && WindowFromPoint(p) == window_; }
    void hide() {
        if (!window_) return;
        if (GetCapture() == window_) ReleaseCapture();
        ShowWindow(window_, SW_HIDE);
    }
    void raise() {
        if (window_) SetWindowPos(window_, HWND_TOPMOST, 0,0,0,0,
                                  SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    bool present(const unsigned char *rgba, int width, int height, POINT position) {
        if (!rgba || width <= 0 || height <= 0) return false;
        if (!window_) {
            if (!registered()) return false;
            window_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW |
                WS_EX_TOPMOST | WS_EX_NOACTIVATE, ClassName, L"DSP", WS_POPUP,
                position.x, position.y, width, height, nullptr, nullptr,
                GetModuleHandleW(nullptr), this);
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
        copyPixels(rgba, bits_, width, height);
        POINT origin{};
        SIZE size{width,height};
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        const bool ok = UpdateLayeredWindow(window_,screen,&position,&size,dc_,&origin,0,&blend,ULW_ALPHA);
        ReleaseDC(nullptr,screen);
        if (ok) { if (!IsWindowVisible(window_)) ShowWindow(window_, SW_SHOWNOACTIVATE); }
        else hide();
        return ok;
    }
};
}
#endif
