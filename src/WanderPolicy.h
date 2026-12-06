#pragma once

#include <QRect>
#include <algorithm>

namespace dsp {
struct WanderPolicy {
    QRect bounds;
    bool update;
    bool blocked;
    bool walk;
};

inline WanderPolicy wanderPolicy(QRect bounds, QPoint position, bool airborne,
                                 bool placed, bool dragging, bool motionOwned,
                                 bool walkingBlocked, bool walkingEnabled) {
    const bool falling = !airborne && position.y() < bounds.bottom();
    if (placed && falling && bounds.isValid()) {
        bounds.setLeft(std::min(bounds.left(), position.x()));
        bounds.setRight(std::max(bounds.right(), position.x()));
        bounds.setTop(std::min(bounds.top(), position.y()));
    }
    return {bounds, !dragging && (!placed || falling),
            motionOwned || (!falling && walkingBlocked), walkingEnabled && !placed};
}
}
