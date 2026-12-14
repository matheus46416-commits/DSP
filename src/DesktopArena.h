#pragma once
#include "ArenaCatalog.h"
#include <QApplication>
#include <QCloseEvent>
#include <QGuiApplication>
#include <QElapsedTimer>
#include <QImage>
#include <QLibrary>
#include <QPainter>
#include <QScreen>
#include <QRandomGenerator>
#include <QTimer>
#include <QWidget>
#include <algorithm>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace dsp {

class DesktopArena final : public QWidget {
    struct AnimationLayer {
        ArenaTimeline timeline;
        qsizetype index = 0;
        QRect rect;
    };
    QList<AnimationLayer> layers;
    ArenaTimeline background;
    qsizetype backgroundIndex=0;
    QElapsedTimer animationClock;
    QImage cachedBackdrop;
    QImage stage;
    static constexpr int fadeDurationMs = 450;
    bool fadingOut = false;
    qreal opacity = 0.;
    qreal fadeFrom = 0.;
    QElapsedTimer elapsed;
    bool fadeFrameDelivered = false;
    qreal fadeInitialProgress = 0.;
    QTimer refresh;
#ifdef Q_OS_WIN
    HWND host = nullptr;
    HWND icons = nullptr;
    HWND iconHost = nullptr;
#endif

public:
    explicit DesktopArena(const ArenaDefinition &arena)
        : QWidget(nullptr, Qt::FramelessWindowHint | Qt::Tool | Qt::WindowDoesNotAcceptFocus |
            Qt::WindowTransparentForInput
#ifndef Q_OS_WIN
            | Qt::WindowStaysOnBottomHint
#endif
        ) {
        setAttribute(Qt::WA_ShowWithoutActivating);
        setAttribute(Qt::WA_OpaquePaintEvent);
        setAttribute(Qt::WA_NativeWindow);
        setProperty("dspArenaId",arena.id);
        if (!arena.background.gif.isEmpty() || !arena.background.sheet.isEmpty()) {
            background=decodeArenaAnimation(arena.background);
            if (!background.frames.isEmpty()) stage=background.frames.first();
        } else {
            stage.load(arena.image);
        }
        for (const auto &definition : arena.animations) {
            AnimationLayer layer;
            layer.rect=definition.animationRect;
            layer.timeline=decodeArenaAnimation(definition);
            if (!layer.timeline.frames.isEmpty()) layers.append(layer);
            else qWarning()<<"DSP arena: animation decode failed"<<arena.id;
        }
        refresh.setTimerType(Qt::PreciseTimer);
        refresh.setInterval(16);
        connect(&refresh, &QTimer::timeout, this, [this] {
            if (!attached()) {
                hide();
                refresh.stop();
                return;
            }
            if (animationClock.isValid()) {
                bool changed=false;
                const auto now=animationClock.elapsed();
                if (!background.frames.isEmpty()) {
                    const auto index=background.indexAt(now);
                    if (index!=backgroundIndex) {
                        backgroundIndex=index;
                        stage=background.frames.at(index);
                        cachedBackdrop=QImage();
                        changed=true;
                    }
                }
                for (auto &layer : layers) {
                    const auto index=layer.timeline.indexAt(now);
                    if (index!=layer.index) {
                        layer.index=index;
                        changed=true;
                    }
                }
                if (changed) update();
            }
            if (!fadingOut && opacity >= 1.) return;
            // Anchor the remaining transition to the first delivered frame,
            // not to a deadline that may already have expired while the GUI
            // thread was busy. A late first frame must remain visible long
            // enough for the compositor to present it.
            if (!fadeFrameDelivered) {
                fadeInitialProgress = std::clamp(elapsed.elapsed() / qreal(fadeDurationMs), .1, .5);
                fadeFrameDelivered = true;
                elapsed.restart();
            }
            constexpr qint64 firstFrameHoldMs = 64;
            const qreal progress = std::clamp(
                fadeInitialProgress + std::max(qint64(0), elapsed.elapsed() - firstFrameHoldMs) /
                    qreal(fadeDurationMs), fadeInitialProgress, 1.);
            const qreal eased = progress * progress * (3. - 2. * progress);
            applyOpacity(fadeFrom + ((fadingOut ? 0. : 1.) - fadeFrom) * eased);
            if (progress >= 1.) {
                if (fadingOut) {
                    hide();
                    refresh.stop();
                } else {
                    if (layers.isEmpty() && background.frames.size()<=1)
                        refresh.stop();
                }
            }
        });
    }

    ~DesktopArena() override {
        refresh.stop();
        hide();
    }

    void fadeOut() {
        if (!isVisible() || fadingOut)
            return;
        fadingOut = true;
        fadeFrom = opacity;
        refresh.setInterval(16);
        fadeFrameDelivered = false;
        elapsed.restart();
        refresh.start();
    }

    bool attach() {
        auto *screen = QGuiApplication::primaryScreen();
        if (!screen || stage.isNull())
            return false;
#ifdef Q_OS_WIN
        const HWND desktop = FindWindowW(L"Progman", nullptr);
        if (!desktop)
            return false;
        findLayers();
        if (!host) {
            DWORD_PTR ignored = 0;
            SendMessageTimeoutW(desktop, 0x052C, 0xD, 1, SMTO_ABORTIFHUNG, 150, &ignored);
            findLayers();
        }
        if (!host || !IsWindow(icons))
            return false;
        const HWND window = reinterpret_cast<HWND>(winId());
        SetWindowLongPtrW(window, GWL_STYLE, WS_CHILD | WS_CLIPSIBLINGS);
        SetWindowLongPtrW(window, GWL_EXSTYLE, WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE |
                                                WS_EX_TRANSPARENT | WS_EX_LAYERED);
        SetLastError(0);
        if (!SetParent(window, host) && GetLastError() != 0)
            return false;
        if (!SetLayeredWindowAttributes(window, 0, 0, LWA_ALPHA))
            return false;
        if (!fitWindowsDesktop() || !attached())
            return false;
        show();
        if (!fitWindowsDesktop() || !attached()) {
            hide();
            return false;
        }
#else
        if (QGuiApplication::platformName() != "xcb")
            return false;
        static QLibrary x11("X11", 6);
        using Lower = int (*)(void *, unsigned long);
        using Flush = int (*)(void *);
        const auto lowerWindow = reinterpret_cast<Lower>(x11.resolve("XLowerWindow"));
        const auto flush = reinterpret_cast<Flush>(x11.resolve("XFlush"));
        const auto *native = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
        if (!lowerWindow || !flush || !native || !native->display())
            return false;
        setAttribute(Qt::WA_X11NetWmWindowTypeDesktop);
        setGeometry(screen->virtualGeometry());
        connect(screen, &QScreen::virtualGeometryChanged, this, [this](const QRect &desktopArea) {
            setGeometry(desktopArea);
        });
        applyOpacity(0.);
        lowerWindow(native->display(), winId());
        show();
        lower();
        lowerWindow(native->display(), winId());
        flush(native->display());
#endif
        fadeFrameDelivered = false;
        elapsed.start();
        animationClock.start();
        refresh.start();
        return true;
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        if (cachedBackdrop.size() != size())
            cachedBackdrop = stage.scaled(size(), Qt::IgnoreAspectRatio);
        p.fillRect(rect(),Qt::black);
        p.drawImage(rect(), cachedBackdrop);
        if (!layers.isEmpty()) {
            p.scale(double(width()) / stage.width(), double(height()) / stage.height());
            for (const auto &layer : layers)
                p.drawImage(layer.rect, layer.timeline.frames.at(layer.index));
        }

    }

    void closeEvent(QCloseEvent *event) override { event->ignore(); }

private:
    void applyOpacity(qreal value) {
        opacity = value;
#ifdef Q_OS_WIN
        SetLayeredWindowAttributes(reinterpret_cast<HWND>(winId()), 0,
                                   BYTE(qRound(opacity * 255)), LWA_ALPHA);
#else
        setWindowOpacity(opacity);
#endif
    }

#ifdef Q_OS_WIN
    bool fitWindowsDesktop() {
        // Explorer's client rectangle and Qt widget geometry can use different
        // units at non-default scaling. Place the child in native coordinates.
        POINT origin{GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN)};
        const int width = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        const int height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
        RECT client{};
        if (width <= 0 || height <= 0 || !ScreenToClient(host, &origin) ||
            !GetClientRect(host, &client))
            return false;

        RECT target{origin.x, origin.y, origin.x + width, origin.y + height};
        RECT visible{};
        if (!IntersectRect(&visible, &target, &client))
            return false;

        const HWND behind = host == iconHost ? icons : HWND_BOTTOM;
        return SetWindowPos(reinterpret_cast<HWND>(winId()), behind, visible.left, visible.top,
                            visible.right - visible.left, visible.bottom - visible.top, SWP_NOACTIVATE);
    }

    static bool below(HWND upper, HWND lower) {
        for (auto window = GetWindow(upper, GW_HWNDNEXT); window; window = GetWindow(window, GW_HWNDNEXT))
            if (window == lower)
                return true;
        return false;
    }

    void findLayers() {
        EnumWindows([](HWND top, LPARAM data) -> BOOL {
            auto &self = *reinterpret_cast<DesktopArena *>(data);
            wchar_t name[24]{};
            GetClassNameW(top, name, 24);
            if (wcscmp(name, L"Progman") && wcscmp(name, L"WorkerW"))
                return TRUE;
            const auto view = FindWindowExW(top, nullptr, L"SHELLDLL_DefView", nullptr);
            if (!view)
                return TRUE;
            self.icons = view;
            self.iconHost = top;
            if (FindWindowExW(top, nullptr, L"WorkerW", nullptr)) {
                self.host = top;
                return FALSE;
            }
            const auto worker = FindWindowExW(nullptr, top, L"WorkerW", nullptr);
            if (worker && below(top, worker) &&
                !FindWindowExW(worker, nullptr, L"SHELLDLL_DefView", nullptr))
                self.host = worker;
            return FALSE;
        }, reinterpret_cast<LPARAM>(this));
    }
#endif

    bool attached() {
#ifdef Q_OS_WIN
        const auto handle = reinterpret_cast<HWND>(winId());
        if (!IsWindow(host) || !IsWindow(icons) || GetParent(handle) != host ||
            GetParent(icons) != iconHost)
            return false;
        return host == iconHost ? below(icons, handle) : below(iconHost, host);
#else
        return true;
#endif
    }
};
}
