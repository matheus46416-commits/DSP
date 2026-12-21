#pragma once
#include <QRect>
#include <algorithm>
#include <optional>

namespace dsp {
// The lower edge is the physical monitor, not the work area reserved by a
// dock or panel. Keep the work area's other edges for spawning/wandering.
inline QRect desktopGroundArea(QRect workArea, QRect monitor) {
    if (monitor.isValid() && workArea.isValid())
        workArea.setBottom(monitor.bottom());
    return workArea;
}
// HP and SP use 5x2 pixel glyphs, two rows 16px apart, and 2px panel
// padding. The last opaque SP panel pixel is ceil(bodyBottom) + 33.
inline constexpr int VitalsPanelDepth = 33;
inline QPoint capHudOrigin(QPoint origin, QRect panel, int monitorBottom) {
    if (panel.isValid())
        origin.ry() -= std::max(0, origin.y() + panel.bottom() - monitorBottom);
    return origin;
}
// For autonomous motion, reserve the calibrated locomotion envelope
// plus the small pose/rounding allowance used before the desktop-floor
// change. Dragged characters use the physical foot reference instead.
// The old 40px motion reserve exceeded the old 35px raster
// envelope by five pixels. Keep that proven motion-only allowance
// after aligning the actual HUD depth with the physical floor.
inline constexpr int MotionRasterAllowance = 5;
inline constexpr int ModelMotionReserve = 24 + MotionRasterAllowance;
inline constexpr int SampledMotionReserve = 16 + MotionRasterAllowance;
inline int groundFootWithReserve(double foot, int reserve) {
    return std::max(0, int(foot) + reserve);
}
// Keep the presentation root stationary through changing idle silhouettes.
// A new logical position or monitor starts a new placement; an ongoing
// drag uses the actual frozen frame without inheriting a previous lift.
struct StableHudFloor {
    std::optional<int> logicalY;
    QRect monitor;
    int lift = 0;
    // When a shallower pose follows a deeper one at the floor, move only
    // the HUD down into the reserved space. The body root must not follow it.
    int panelBottom(int naturalBottom, QPoint rawOrigin, int wantedY,
                    QRect display, bool dragging) const {
        if (dragging || !logicalY || *logicalY!=wantedY || monitor!=display || lift<=0)
            return naturalBottom;
        return std::max(naturalBottom,display.bottom()-rawOrigin.y()+lift);
    }
    QPoint cap(QPoint rawOrigin, QRect panel, int wantedY, QRect display, bool dragging) {
        if (dragging) {
            logicalY.reset();
            lift=0;
            return capHudOrigin(rawOrigin,panel,display.bottom());
        }
        if (!logicalY || *logicalY!=wantedY || monitor!=display) {
            logicalY=wantedY; monitor=display; lift=0;
        }
        if (panel.isValid())
            lift=std::max(lift,rawOrigin.y()+panel.bottom()-display.bottom());
        return rawOrigin-QPoint(0,lift);
    }
};
// QRect uses an inclusive bottom; QRectF's falling bounds use an exclusive
// lower edge. Align the last item pixel with the very same monitor pixel.
inline double itemLandingLine(QRect area) { return double(area.bottom()) + 1.; }
}
