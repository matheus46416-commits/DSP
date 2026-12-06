#pragma once
#include "ImmediateInteraction.h"
namespace dsp {
inline bool undead(const QString &species) {
    return species == "Ghoul" || species == "Zombie" || species == "ZombieSMT" || species == "ZombieDog" ||
           species == "ZombiePigman" || species == "ZombiePriest" || species == "Zombieman";
}

inline ImmediateInteraction undeadInteraction(QString species) {
    const bool priest = species == "ZombiePriest";
    const auto fallenNearby = [](const InteractionContext &ctx, const InteractionDemon &actor) {
        return std::find_if(ctx.fallen.begin(), ctx.fallen.end(), [&](const auto &target) {
            return undead(target.species) && actor.body.adjusted(-95, -95, 95, 95).contains(target.position);
        });
    };
    return {std::move(species), 4000,
        [priest, fallenNearby](const auto &ctx, const auto &actor) {
            return (priest && fallenNearby(ctx, actor) != ctx.fallen.end()) ||
                   interactionTrigger::nearby(priest ? 95 : 3)(ctx, actor);
        },
        [priest, fallenNearby](const InteractionContext &ctx, const InteractionDemon &actor) {
            if (priest) {
                const auto fallen = fallenNearby(ctx, actor);
                if (fallen != ctx.fallen.end())
                    ctx.applyEffect({InteractionEffect::Revive, fallen->id});
            }
            const int reach = priest ? 95 : 3;
            const auto area = actor.body.adjusted(-reach, -reach, reach, reach);
            for (const auto &target : ctx.demons) {
                if (target.id == actor.id || target.dragging || !area.intersects(target.body))
                    continue;
                if (priest && (undead(target.species) || target.infected)) {
                    if (target.available && target.weak)
                        ctx.applyEffect({InteractionEffect::Heal, target.id, 24, 24});
                } else if (target.available && target.weak && !target.infected && !undead(target.species)) {
                    ctx.applyEffect({InteractionEffect::Infection, target.id, 0, 0, 6.});
                }
            }
        }};
}
}
