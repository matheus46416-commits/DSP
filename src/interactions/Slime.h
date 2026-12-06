#pragma once
#include "Motion.h"
#include <cmath>
namespace dsp {
inline MotionInteraction slimeInteraction(InteractionManager &manager, QString species) {
    const bool magma = species == "MagmaCube";
    return {std::move(species), 8000, 1.8,
        interactionTrigger::cursorIdle(2.),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager, magma, tracks = QMap<QString,QPoint>()](const auto &ctx, const auto &actor, const auto &, double before, double now) mutable {
            const auto center = actor.body.center();
            moveTowards(ctx, actor, center + QPoint(magma || actor.facesRight ? 40 : -40, magma ? (now < .68 ? -80 : 85) : 0), (now - before) * 95.);
            if (!magma) {
                const QPoint feet(center.x(),actor.body.bottom());
                if (before == 0. || (feet-tracks.value(actor.id)).manhattanLength() >= 12 ||
                    (before < 1.65 && now >= 1.65)) {
                    // TODO_SPRITE: poça procedural de gosma.
                    manager.spawn({InteractionParticle::Kind::SlimePool,feet,{},7.,0xff61aa54,18});
                    tracks.insert(actor.id, feet);
                }
                for (auto it = tracks.begin(); it != tracks.end();)
                    if (!ctx.find(it.key())) it = tracks.erase(it); else ++it;
            }
            if (magma && int(now * 12) != int(before * 12))
                manager.spawn({InteractionParticle::Kind::Flame, actor.body.bottomLeft(), {}, .36, 0xfff77932});
        }};
}
inline MotionInteraction slimeSplit(InteractionManager &manager, QString species) {
    const unsigned color = species == "MagmaCube" ? 0xffb94727u : 0xff61aa54u;
    MotionInteraction split{std::move(species), 5000, 1.2, interactionTrigger::event(InteractionEventType::Click),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager, color](const auto &, const auto &actor, const auto &, double before, double now) {
            if (int(before * 30.) == int(now * 30.))
                return;
            // Os fragmentos se separam e voltam para o centro do corpo.
            const int size = std::max(8, std::min(actor.body.width(), actor.body.height()) / 2);
            const double span = size * 1.8 * std::sin(now / 1.2 * 3.141592653589793);
            for (int side : {-1, 1})
                manager.spawn({InteractionParticle::Kind::SplitCube,
                               QPointF(actor.body.center()) + QPointF(side * span, 0.),
                               {}, .045, color, size});
        }};
    split.id += ".Split";
    split.priority = 30;
    return split;
}
}
