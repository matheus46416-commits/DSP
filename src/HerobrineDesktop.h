#pragma once
// Explicitly requested, Herobrine desktop reveal. Minimize
// application windows individually, never enter global Show Desktop mode
// (which can hide the newly created arena and character overlays).
#include <QDebug>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QLibrary>
#include <QList>
#include <QSet>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace dsp {
inline bool minimizeHerobrineWindows(const QSet<quintptr> &protectedWindows) {
#ifdef Q_OS_WIN
    const BOOL ok=EnumWindows([](HWND window, LPARAM context) -> BOOL {
        const auto &protectedWindows=*reinterpret_cast<const QSet<quintptr> *>(context);
        if (protectedWindows.contains(reinterpret_cast<quintptr>(window)) ||
            !IsWindowVisible(window) || IsIconic(window) ||
            window==GetShellWindow() || window==GetDesktopWindow())
            return TRUE;
        DWORD owner=0;
        GetWindowThreadProcessId(window,&owner);
        if (owner==GetCurrentProcessId()) return TRUE;
        const LONG_PTR style=GetWindowLongPtrW(window,GWL_STYLE);
        const LONG_PTR ex=GetWindowLongPtrW(window,GWL_EXSTYLE);
        if ((style&WS_CHILD) || (ex&WS_EX_TOOLWINDOW) ||
            !(style&WS_MINIMIZEBOX))
            return TRUE;
        ShowWindowAsync(window,SW_MINIMIZE);
        return TRUE;
    },reinterpret_cast<LPARAM>(&protectedWindows));
    return ok!=FALSE;
#elif defined(Q_OS_LINUX) && QT_CONFIG(xcb)
    if (QGuiApplication::platformName()!="xcb") {
        qWarning()<<"Herobrine: window minimization needs an X11 session";
        return false;
    }
    const auto *native=qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!native || !native->display()) return false;
    void *display=native->display();
    QLibrary x11("X11",6);
    using Atom=unsigned long;
    using Window=unsigned long;
    using Intern=Atom (*)(void *,const char *,int);
    using Root=Window (*)(void *);
    using Screen=int (*)(void *);
    using Property=int (*)(void *,Window,Atom,long,long,int,Atom,Atom *,
                           int *,unsigned long *,unsigned long *,unsigned char **);
    using Free=int (*)(void *);
    using Iconify=int (*)(void *,Window,int);
    using Sync=int (*)(void *,int);
    const auto intern=reinterpret_cast<Intern>(x11.resolve("XInternAtom"));
    const auto root=reinterpret_cast<Root>(x11.resolve("XDefaultRootWindow"));
    const auto screen=reinterpret_cast<Screen>(x11.resolve("XDefaultScreen"));
    const auto property=reinterpret_cast<Property>(x11.resolve("XGetWindowProperty"));
    const auto release=reinterpret_cast<Free>(x11.resolve("XFree"));
    const auto iconify=reinterpret_cast<Iconify>(x11.resolve("XIconifyWindow"));
    const auto sync=reinterpret_cast<Sync>(x11.resolve("XSync"));
    if (!intern || !root || !screen || !property || !release || !iconify || !sync)
        return false;
    auto read=[&](Window window,const char *name) {
        QList<unsigned long> values;
        Atom actual=0;
        int format=0;
        unsigned long count=0,remaining=0;
        unsigned char *bytes=nullptr;
        const Atom atom=intern(display,name,0);
        const int status=property(display,window,atom,0,65536,0,0,
            &actual,&format,&count,&remaining,&bytes);
        if (status==0 && format==32 && bytes) {
            const auto *words=reinterpret_cast<const unsigned long *>(bytes);
            for (unsigned long i=0;i<count;++i) values.append(words[i]);
        }
        if (bytes) release(bytes);
        return values;
    };
    const Window desktop=root(display);
    const auto clients=read(desktop,"_NET_CLIENT_LIST");
    if (clients.isEmpty()) {
        // An empty EWMH client list is also a valid, already clear desktop.
        return true;
    }
    const auto current=read(desktop,"_NET_CURRENT_DESKTOP");
    const Atom dock=intern(display,"_NET_WM_WINDOW_TYPE_DOCK",0);
    const Atom wallpaper=intern(display,"_NET_WM_WINDOW_TYPE_DESKTOP",0);
    const Atom hidden=intern(display,"_NET_WM_STATE_HIDDEN",0);
    bool ok=true;
    for (Window window : clients) {
        if (protectedWindows.contains(quintptr(window))) continue;
        const auto owner=read(window,"_NET_WM_PID");
        if (!owner.isEmpty() && owner.first()==static_cast<unsigned long>(QCoreApplication::applicationPid())) continue;
        const auto type=read(window,"_NET_WM_WINDOW_TYPE");
        if (type.contains(dock) || type.contains(wallpaper)) continue;
        const auto workspace=read(window,"_NET_WM_DESKTOP");
        if (!workspace.isEmpty() && !current.isEmpty() &&
            workspace.first()!=current.first() && workspace.first()!=0xffffffffUL)
            continue;
        if (read(window,"_NET_WM_STATE").contains(hidden)) continue;
        if (!iconify(display,window,screen(display))) ok=false;
    }
    sync(display,0);
    return ok;
#else
    qWarning()<<"Herobrine: desktop minimization unavailable on this backend";
    return false;
#endif
}
} // namespace dsp
