#pragma once

#include <QRect>
#include <algorithm>

namespace dsp {
inline int approachGround(int y,int ground,double dt) {
    if(y<=ground) return y;
    return std::max(ground,y-std::max(1,int(180.*dt)));
}
inline int hudSafeGround(QRect bounds, int workAreaBottom, int logicalFoot) {
    constexpr int vitalsClearance = 40;
    if (logicalFoot < 0) return bounds.bottom();
    return std::max(bounds.top(), std::min(bounds.bottom(),
        workAreaBottom - logicalFoot - vitalsClearance));
}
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
