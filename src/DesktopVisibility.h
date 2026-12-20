#pragma once

#include <QWidget>
#include <QTimer>

namespace dsp {

inline bool ensureDesktopWindowVisible(
    QWidget &window, bool wanted
) {
    if (!wanted) {
        if (window.isVisible())
            window.hide();

        return false;
    }

    const bool minimized = window.isMinimized();
    const bool hidden = !window.isVisible();

    if (!minimized && !hidden)
        return false;

    if (minimized)
        window.showNormal();
    else
        window.show();

    window.raise();
    window.update();

    if (window.windowFlags().testFlag(
            Qt::WindowStaysOnTopHint)) {

        const auto restoreStacking = [&window]() {
            if (window.isVisible() &&
                !window.isMinimized()) {
                window.raise();
                window.update();
            }
        };

        QTimer::singleShot(
            0, &window, restoreStacking
        );

        QTimer::singleShot(
            100, &window, restoreStacking
        );

        QTimer::singleShot(
            250, &window, restoreStacking
        );
    }

    return true;
}

}