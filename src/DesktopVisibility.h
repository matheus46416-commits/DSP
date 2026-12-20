#pragma once
#include <QWidget>

namespace dsp {
// isVisible() alone is not enough: an iconified top-level QWidget may
// remain logically visible while the window manager hides its native surface.
inline bool ensureDesktopWindowVisible(QWidget &window, bool wanted) {
    if (!wanted) {
        if (window.isVisible()) window.hide();
        return false;
    }
    if (window.isMinimized()) {
        window.showNormal();
        window.raise();
        window.update();
        return true;
    }
    if (!window.isVisible()) {
        window.show();
        window.update();
        return true;
    }
    return false;
}
}
