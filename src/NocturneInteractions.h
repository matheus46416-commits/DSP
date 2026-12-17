#pragma once
#include "BattleStrike.h"
#include "InteractionManager.h"
#include "NocturneVfx.h"
#include "OriginalParticles.h"
#include <cmath>
namespace dsp::nocturne {
using Kind = InteractionParticle::Kind;
inline QString particleKey(Kind kind) {
    switch (kind) {
    case Kind::Pixel:
        return "physical";
    case Kind::Smoke:
        return "fog breath";
    case Kind::Fragment:
        return "blight";
    case Kind::Spark:
        return "starlight";
    case Kind::Ray:
        return "divine shot";
    case Kind::Aura:
        return "focus";
    case Kind::Trail:
        return "mirage";
    case Kind::Shockwave:
        return "earthquake";
    case Kind::Ice:
        return "bufula";
    case Kind::Flame:
        return "fire breath";
    case Kind::Web:
        return "binding cry";
    case Kind::Bubble:
        return "wet wind";
    case Kind::Crate:
        return "stone gaze";
    case Kind::Alert:
        return "beast eye";
    case Kind::SplitCube:
        return "soul divide";
    case Kind::Snow:
        return "bufu";
    case Kind::Lightning:
        return "zio";
    case Kind::SlimePool:
        return "toxic cloud";
    }
    return "physical";
}
// Keep travel, collision geometry and lifespan under the interaction manager.
inline void paintParticle(QPainter &p, const InteractionParticle &part, QPointF center) {
    if (part.remaining <= 0)
        return;
    if (part.originalVisual) {
        paintOriginalParticle(p, part, center.toPoint());
        return;
    }
    const auto &spec = part.sprite;
    const bool ending = !spec.ending.isEmpty() && part.remaining <= .75;
    auto key = sprite(ending ? spec.ending : spec.id);
    if (key.isEmpty())
        key = particleKey(part.kind);
    const double life = std::max(.001, part.age + part.remaining);
    const double t = std::clamp(part.age / life, 0., 1.);
    const double age = ending ? .75 - part.remaining : part.age;
    double phase = .12 + .71 * t;
    if (life > 1.5 || spec.loop)
        phase = .18 + .21 * (1 - std::cos(age * 5.));
    if (ending)
        phase = .25 + .7 * age / .75;
    double d =
        part.size > 0 ? std::clamp(2. * part.size, 12., 240.) : 24. * std::clamp(spec.scale, 1, 4);
    if (!part.snapshot.isNull())
        d = std::max(part.snapshot.height(), part.snapshot.width());
    if (key == "tetrakarn" || key == "tentarafoo" || key == "bufula")
        d = std::max(80., d);
    QSizeF dimensions(d, d);
    if (part.kind == Kind::Shockwave)
        dimensions = QSizeF(30. + 108 * t, 18. + 70 * t);
    if (part.kind == Kind::SlimePool)
        dimensions = QSizeF(d * 1.25, 16);
    if (part.kind == Kind::Lightning) {
        p.save();
        p.translate(center - QPointF(0, part.size));
        drawBattleBolt(p, {0., double(part.size)}, int(part.age * 1000), 3);
        p.restore();
        return;
    }
    p.save();
    p.translate(center);
    p.rotate(spec.angle);
    const double fade = spec.fade ? std::min(1., part.remaining / std::min(.2, life * .32)) : 1.;
    p.setOpacity(std::clamp(spec.opacity * fade, 0., 1.));
    sample(p, key, {}, dimensions, phase);
    p.restore();
}
inline QString projectileKey(const InteractionProjectile &shot) {
    const QString name = sprite(shot.sprite.id);
    if (!name.isEmpty())
        return name;
    using E = InteractionProjectile::Element;
    if (shot.element == E::Fire)
        return "agi";
    if (shot.element == E::Water)
        return "wet wind";
    return "divine shot";
}
inline void paintProjectile(QPainter &p, const InteractionProjectile &shot, QPointF center) {
    const auto &spec = shot.sprite;
    double d = 32. * std::clamp(spec.scale, 1, 3);
    p.save();
    p.translate(center);
    p.rotate(spec.angle);
    p.setOpacity(std::clamp(spec.opacity, 0., 1.));
    sample(p, projectileKey(shot), {}, QSizeF(d, d), .24 + .16 * (1 - std::cos(shot.age * 11.)));
    p.restore();
}
} // namespace dsp::nocturne
