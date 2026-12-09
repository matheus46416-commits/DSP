#pragma once
#include <QJsonObject>
#include <QSizeF>
#include <QRectF>
#include <QPointF>
#include <cmath>
#include <algorithm>
namespace dsp {
inline double visualNumber(const QJsonObject &o, const QString &key, double fallback, double low, double high) {
    const auto v = o.value(key);
    const double n = v.toDouble(fallback);
    return v.isDouble() && std::isfinite(n) && n >= low && n <= high ? n : fallback;
}
// One uniform scale: fit the reference silhouette to the requested height,
 // monitor height, width and occupied-area budgets. Smaller monitors can
 // reduce the nominal 48px minimum. Limits are in logical pixels.
inline double desktopHeightScale(QSizeF natural, double requested, double global, QSizeF screen) {
    if (natural.width()<=0 || natural.height()<=0 || requested<=0) return 1.;
    if (screen.width()<=0 || screen.height()<=0) screen=QSizeF(1920,1080);
    const double height=std::min({requested*std::clamp(global,.8,1.2),260.,screen.height()*.28});
    const double width=screen.width()*.45;
    const double area=screen.width()*screen.height()*.10;
    return std::min({height/natural.height(),width/natural.width(),
                     std::sqrt(area/(natural.width()*natural.height()))});
}
inline QSizeF visualSpriteSize(QSizeF base, const QJsonObject &visual, const QString &action, double characterSize=1.) {
    const auto overrides = visual.value("animationOverrides").toObject().value(action).toObject();
    const double w = visualNumber(visual,"width",0,1,2000), h = visualNumber(visual,"height",0,1,2000);
    if (w > 0 || h > 0) {
        if (visual.value("preserveAspectRatio").toBool(true)) {
            const double factor = w > 0 && h > 0 ? std::min(w/base.width(),h/base.height()) : w > 0 ? w/base.width() : h/base.height();
            base *= factor;
        } else {
            base = QSizeF(w > 0 ? w : base.width(), h > 0 ? h : base.height());
        }
    }
    return base * visualNumber(visual,"scale",1,.1,4) * visualNumber(overrides,"scale",1,.1,4) * characterSize;
}
inline QJsonObject visualAction(const QJsonObject &v, const QString &action) {
    return v.value("animationOverrides").toObject().value(action).toObject();
}
// Presentation cadence only: never changes clip time or simulation speed.
inline int visualRenderFps(const QJsonObject &v, const QString &action, int globalOverride = 0) {
    const auto valid = [](double n) { return std::isfinite(n) && n >= 15 && n <= 60 && std::floor(n) == n; };
    if (valid(globalOverride)) return globalOverride;
    const auto requested = [&](const QJsonObject &o) {
        const auto value = o.value("renderFps");
        return value.isDouble() && valid(value.toDouble()) ? value.toInt() : 0;
    };
    const int local = requested(visualAction(v, action));
    return local ? local : requested(v);
}
inline double visualPlaybackRate(const QJsonObject &v, const QString &action) {
    return visualNumber(v,"animationSpeed",1,.25,4) * visualNumber(visualAction(v,action),"animationSpeed",1,.25,4);
}
// Optional short reaction derived from the beginning of a longer embedded clip.
// Return to its first pose rather than abruptly cutting away mid-reaction.
inline double importedReactionHalf(const QJsonObject &v, const QString &action, double clipDuration) {
    return visualNumber(visualAction(v,action),"reactionHalfSeconds",0.,.05,clipDuration/2.);
}
inline double importedReactionDuration(const QJsonObject &v, const QString &action, double clipDuration) {
    const double half = importedReactionHalf(v,action,clipDuration);
    return half > 0. ? 2.*half : visualNumber(visualAction(v,action),"clipEndSeconds",clipDuration,.05,clipDuration);
}
inline double importedReactionTime(const QJsonObject &v, const QString &action, double seconds, double clipDuration) {
    const double half = importedReactionHalf(v,action,clipDuration);
    if (half <= 0.) return std::min(seconds,importedReactionDuration(v,action,clipDuration));
    const double t = std::clamp(seconds,0.,2.*half);
    return t <= half ? t : 2.*half-t;
}
inline int animationCanvasPadding(const QJsonObject &v) {
    return int(std::ceil(visualNumber(v,"canvasPadding",0.,0.,512.)));
}
inline double visualMotionTime(const QJsonObject &v, const QString &action, double seconds) {
    return seconds * visualPlaybackRate(v, action);
}
inline double visualFrameExtent(QSizeF size, QPointF offset) {
    return 2 * std::hypot(size.width(), size.height()) + std::hypot(offset.x(), offset.y());
}
inline QPointF visualEffectOffset(const QJsonObject &v) {
    const auto e = v.value("effectOffset").toObject();
    return {visualNumber(e,"x",0,-500,500),visualNumber(e,"y",0,-500,500)};
}
inline QPointF visualModelOffset(const QJsonObject &v, const QString &action) {
    const auto a = visualAction(v,action);
    return {visualNumber(v,"offsetX",0,-500,500)+visualNumber(a,"offsetX",0,-500,500),
            visualNumber(v,"groundOffsetY",0,-500,500)+visualNumber(a,"offsetY",0,-500,500)};
}
inline QRectF visualHitbox(const QJsonObject &v, const QRectF &body) {
    const auto h = v.value("hitbox").toObject();
    const double w = visualNumber(h,"width",0,1,2000), height = visualNumber(h,"height",0,1,2000);
    if (w == 0 || height == 0) return {};
    const QPointF center = body.center()+QPointF(visualNumber(h,"offsetX",0,-500,500),visualNumber(h,"offsetY",0,-500,500));
    return QRectF(center-QPointF(w/2,height/2), QSizeF(w,height));
}
// Opt-in bounded symmetric padding; keep the original logical canvas unchanged.
inline int visualPadding(const QJsonObject &v, QSizeF base) {
    if (!v.value("autoExpand").toBool(false)) return 0;
    double extent = 0;
    const auto consider = [&](const QString &action) {
        const auto size = visualSpriteSize(base,v,action);
        const auto offset = visualModelOffset(v,action);
        extent = std::max(extent, std::max(size.width()-base.width(),size.height()-base.height()) + 2*std::max(std::abs(offset.x()),std::abs(offset.y())));
    };
    consider("idle");
    const auto actions = v.value("animationOverrides").toObject();
    for(auto it=actions.begin();it!=actions.end();++it) consider(it.key());
    const auto e = visualEffectOffset(v);
    extent += 2*std::max(std::abs(e.x()),std::abs(e.y()));
    return int(std::clamp(std::ceil(extent),0.,768.));
}
}
