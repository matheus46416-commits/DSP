#pragma once
#include "DesktopGround.h"
#include <QPointF>
#include <QSize>
#include <QRect>
#include <QString>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <glm/common.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace dsp {
// All vertices influenced by a bone are inside its local AABB. Linear
// skinning produces convex combinations of the transformed AABB corners.
struct SkinBounds {
    glm::vec3 low{}, high{};
    bool valid = false;
    void include(glm::vec3 p) {
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) return;
        if (!valid) { low=high=p; valid=true; }
        else { low=glm::min(low,p); high=glm::max(high,p); }
    }
    template<class F> void corners(F f) const {
        if (!valid) return;
        for (int k=0;k<8;++k) f(glm::vec3(k&1?high.x:low.x,k&2?high.y:low.y,k&4?high.z:low.z));
    }
};
// Bound all yaw angles, rather than just the facing direction at startup.
// Padding changes the framebuffer, never the base projection's pixel scale.
// Projection is derived from the original logical canvas, not from the
// latest window resize event. Its focal length in logical pixels is invariant.
inline glm::mat4 canvasProjection(QSize logical, QSize actual, float fieldOfView) {
    const float lw=float(std::max(1,logical.width())),lh=float(std::max(1,logical.height()));
    auto p=glm::perspective(glm::radians(fieldOfView),lw/lh,.1F,100.F);
    p[0][0]*=lw/std::max(1,actual.width());
    p[1][1]*=lh/std::max(1,actual.height());
    return p;
}
inline double animationExtentPadding(glm::vec3 p, QSize base, float scale=1.F) {
    p *= scale;
    const double radius=std::hypot(double(p.x),double(p.z));
    constexpr double camera=7.2, centerY=1.35;
    const double focal=base.height()/(2.*std::tan(21.*3.141592653589793/180.));
    const double depth=camera-radius;
    if (!std::isfinite(radius) || !std::isfinite(p.y) || depth<=.15) return 768.;
    const double x=focal*radius/std::sqrt(std::max(.0225,camera*camera-radius*radius));
    const double y=focal*std::abs(p.y-centerY)/depth;
    return std::max({0.,x-base.width()/2.+32.,y-base.height()/2.+80.});
}
inline int boundedCanvasPadding(double needed) {
    return int(std::clamp(std::ceil(needed),0.,768.));
}
// The vitals anchor is sampled in logical (unpadded) coordinates.
// Refresh on a genuine presentation change, not on the animated pose.
inline QPointF vitalsAnchor(QPointF sample, int width, int padding) {
    Q_UNUSED(width);
    return sample-QPointF(padding,padding);
}
inline bool hudReferenceChanged(bool hasAnchor, int sampledFacing, int facing,
                                QSize sampledCanvas, QSize canvas) {
    return !hasAnchor || sampledFacing != facing || sampledCanvas != canvas;
}
// Two 14px panels at 16px spacing occupy [textY-2,textY+27].
// The model must move up if its body and the panel cannot both fit.
inline constexpr int VitalsGap = 4;
inline constexpr int VitalsBelowBody = VitalsPanelDepth + 1;
inline int vitalsBodyLift(double bodyBottom, int visibleBottom) {
    if (!std::isfinite(bodyBottom)) return 0;
    return std::max(0, int(std::ceil(bodyBottom))+VitalsBelowBody-1-visibleBottom);
}
// Use signed available space: a compositor may move the native window up
// while its logical character position remains unchanged.
inline int stableVitalsRoot(int previousRoot, int actualRoot, double bodyBottom, int visibleBottom) {
    if (!std::isfinite(bodyBottom)) return previousRoot;
    const int room=visibleBottom-(int(std::ceil(bodyBottom))+VitalsBelowBody-1);
    const int highestAllowed=actualRoot+room;
    if (previousRoot<=highestAllowed) return previousRoot;
    return highestAllowed-12;
}
inline int vitalsTextBelow(double bodyBottom) {
    return int(std::ceil(bodyBottom))+VitalsGap+2;
}
// Legacy helper used by historical layout tests. The live renderer no longer
// clamps a panel upward over the model.
inline int vitalsTop(double feetY, QRect available) {
    const int wanted=qRound(feetY)+6;
    if(available.height()<28) return wanted;
    return std::clamp(wanted,available.top()+1,available.bottom()-26);
}
inline QPointF summonShift(QPointF base,QPointF seal,double release) {
    return (seal-base)*std::clamp(release,0.,1.);
}
inline bool synchronousAlpha(bool sprite,bool imported,bool seal,bool animated) {
    return sprite||imported||seal||animated;
}
inline bool idleHudName(const QString &action) {
    return action=="idle" || action=="idle_low_hp";
}
// Fixed lanes relative to the anatomical head, independent of other labels.
enum class HudLane { Name=16, Team=32, Move=48, Impact=70, Modifiers=92, Sleep=110 };
inline int hudLaneY(int head, HudLane lane, int top) {
    return std::max(top,head-int(lane));
}
inline std::optional<QPointF> projectedAnchor(const glm::mat4 &camera,glm::vec3 world,QSize canvas) {
    const auto p=camera*glm::vec4(world,1.F);
    if (!std::isfinite(p.w)||p.w<=.01F||!std::isfinite(p.x)||!std::isfinite(p.y)) return {};
    return QPointF((1.+p.x/p.w)*canvas.width()/2.,(1.-p.y/p.w)*canvas.height()/2.);
}
}
