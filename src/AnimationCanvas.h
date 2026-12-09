#pragma once
#include <QPointF>
#include <QSize>
#include <QString>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <glm/common.hpp>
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
// The vitals anchor is sampled once in logical (unpadded) coordinates.
inline QPointF vitalsAnchor(QPointF sample, int width, int padding) {
    return QPointF(width/2.0-padding,sample.y()-padding);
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
