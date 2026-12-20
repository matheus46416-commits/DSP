#pragma once
#include <QRect>
#include <algorithm>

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
// QRect uses an inclusive bottom; QRectF's falling bounds use an exclusive
// lower edge. Align the last item pixel with the very same monitor pixel.
inline double itemLandingLine(QRect area) { return double(area.bottom()) + 1.; }
}
