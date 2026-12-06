#pragma once
#include "ImmediateInteraction.h"

namespace dsp {
inline bool platoonSpecies(const QString &id) {
    return id == "Chaingunner" || id == "ShotgunGuy" || id == "Zombieman";
}

inline ImmediateInteraction doomPlatoon(InteractionManager &manager, QString species) {
    auto rule = ImmediateInteraction{std::move(species), 11000,
        [](const auto &ctx, const auto &actor) {
            const QRect area = actor.body.adjusted(-350, -180, 350, 180);
            unsigned members = 0;
            for (const auto &d : ctx.demons) {
                if (!d.available || !area.intersects(d.body))
                    continue;
                members |= d.species == "Chaingunner" ? 1u : d.species == "ShotgunGuy" ? 2u :
                           d.species == "Zombieman" ? 4u : 0u;
            }
            return members == 7;
        },
        [&manager](const auto &ctx, const auto &actor) {
            for (const auto &soldier : ctx.demons) {
                if (soldier.id != actor.id || !platoonSpecies(soldier.species))
                    continue;
                const QPointF origin = soldier.body.center();
                const QPointF line = ctx.cursor - soldier.body.center();
                for (int i = 0; i < 16; ++i)
                    manager.spawn({InteractionParticle::Kind::Ray, origin + line * (i / 16.), {}, .2, 0xffffc35b});
            }
        }};
    rule.id += ".Platoon";
    return rule;
}
}
