#pragma once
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
    QList<QImage> animationFrames;
    int animationIndex = 0;
    QRect animationRect;
    int animationIntervalMs = 100;
    QPixmap cachedBackdrop;
    QImage stage;
    static constexpr int fadeDurationMs = 450;
    bool fadingOut = false;
    qreal opacity = 0.;
    qreal fadeFrom = 0.;
    QElapsedTimer elapsed;
    QTimer refresh;
#ifdef Q_OS_WIN
    HWND host = nullptr;
    HWND icons = nullptr;
    HWND iconHost = nullptr;
#endif

public:
    static const QList<QPair<QString, QString>> &choices() {
        static const QList<QPair<QString, QString>> arenas{
            {"temple", "Templo"}, {"cemetery", "Cemitério"}, {"tower", "Torre"},
            {"pit", "Poço"}, {"rooftop", "Telhado"}, {"sanctuary", "Santuário"},
            {"vortex", "Vórtice laranja"}, {"cavern", "Caverna"}, {"bridge", "Cidade"},
            {"desert", "Deserto"}, {"throne", "Salão do Trono"},
            {"waterfront", "Margem da Cidade"}, {"blue-vortex", "Vórtice azul"},
            {"inferno", "Inferno"}};
        return arenas;
    }

    explicit DesktopArena(QString arena = {}, const QStringList &extra = {})
        : QWidget(nullptr, Qt::FramelessWindowHint | Qt::Tool | Qt::WindowDoesNotAcceptFocus |
            Qt::WindowTransparentForInput
#ifndef Q_OS_WIN
            | Qt::WindowStaysOnBottomHint
#endif
        ) {
        setAttribute(Qt::WA_ShowWithoutActivating);
        setAttribute(Qt::WA_OpaquePaintEvent);
        setAttribute(Qt::WA_NativeWindow);
        if (arena.isEmpty())
            arena = drawBattleArena(extra);
        stage.load(":/vfx/arena/" + arena + (arena.startsWith("boss-") ? ".jpg" : ".png"));
        if (arena == "temple")
            loadAnimation("flame", 12, QRect(381, 84, 39, 75), 100);
        else if (arena == "desert")
            loadAnimation("cyrax", 5, QRect(111, 142, 40, 40), 160);
        else if (arena == "waterfront")
            loadAnimation("water", 16, QRect(0, 161, stage.width(), 50), 100);
        refresh.setInterval(16);
        connect(&refresh, &QTimer::timeout, this, [this] {
            if (!attached()) {
                hide();
                refresh.stop();
                return;
            }
            if (!fadingOut && opacity >= 1.) {
                if (!animationFrames.isEmpty()) {
                    animationIndex = (animationIndex + 1) % animationFrames.size();
                    update();
                }
                return;
            }
            const qreal progress = std::clamp(elapsed.elapsed() / qreal(fadeDurationMs), 0., 1.);
            const qreal eased = progress * progress * (3. - 2. * progress);
            applyOpacity(fadeFrom + ((fadingOut ? 0. : 1.) - fadeFrom) * eased);
            if (progress >= 1.) {
                if (fadingOut) {
                    hide();
                    refresh.stop();
                } else {
                    if (animationFrames.isEmpty())
                        refresh.stop();
                    else
                        refresh.setInterval(animationIntervalMs);
                }
            }
        });
    }

    void fadeOut() {
        if (!isVisible() || fadingOut)
            return;
        fadingOut = true;
        fadeFrom = opacity;
        refresh.setInterval(16);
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
        elapsed.start();
        refresh.start();
        return true;
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        if (cachedBackdrop.size() != size())
            cachedBackdrop = QPixmap::fromImage(stage.scaled(size(), Qt::IgnoreAspectRatio));
        p.drawPixmap(rect(), cachedBackdrop);
        if (!animationFrames.isEmpty()) {
            p.scale(double(width()) / stage.width(), double(height()) / stage.height());
            p.drawImage(animationRect, animationFrames[animationIndex]);
        }

    }

    void closeEvent(QCloseEvent *event) override { event->ignore(); }

private:
    static QString drawBattleArena(const QStringList &extra) {
        static QStringList remaining;
        static QString lastArena;
        static QStringList previousExtra;
        if (previousExtra != extra) {
            remaining.clear();
            previousExtra = extra;
        }
        if (remaining.isEmpty()) {
            for (const auto &choice : choices())
                remaining.append(choice.first);
            remaining.append(extra);
        }
        auto *random = QRandomGenerator::global();
        int index = random->bounded(int(remaining.size()));
        if (remaining.size() > 1 && remaining[index] == lastArena)
            index = (index + 1 + random->bounded(int(remaining.size()) - 1)) % remaining.size();
        lastArena = remaining.takeAt(index);
        return lastArena;
    }

    void loadAnimation(const QString &name, int count, const QRect &area, int intervalMs) {
        animationRect = area;
        animationIntervalMs = intervalMs;
        for (int i = 0; i < count; ++i) {
            QImage frame(QString(":/vfx/arena/%1-%2.png").arg(name).arg(i, 2, 10, QChar('0')));
            if (!frame.isNull())
                animationFrames.append(frame);
        }
    }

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
