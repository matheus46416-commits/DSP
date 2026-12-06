#pragma once
#include "InteractionRule.h"
#include <QSet>

namespace dsp {
inline bool choirMember(const QString &id) {
    static const QSet<QString> members{"Angel", "Archangel", "Metatron", "Camael", "Haniel",
        "Kushiel", "Raguel", "Ramiel", "Sariel", "Principality", "Dominion", "Virtue", "Power",
        "Zakifiel", "Ofanim"};
    return members.contains(id);
}

inline ImmediateInteraction angelChoir(InteractionManager &manager, QString species, unsigned color) {
    return composeRule(manager, {std::move(species), 8500,
        [](const InteractionContext &ctx, const InteractionDemon &actor) {
            const QRect area = actor.body.adjusted(-200, -140, 200, 140);
            return std::count_if(ctx.demons.begin(), ctx.demons.end(), [&](const auto &d) {
                return d.available && choirMember(d.species) && area.intersects(d.body);
            }) >= 3;
        },
        145, {StatusBehavior{InteractionEffect::Defense, 4.}}, 110, true, false,
        {ActorBurstBehavior{InteractionParticle::Kind::Aura, 12, -60, 60, -75, -20, .7, color}}});
}
}
