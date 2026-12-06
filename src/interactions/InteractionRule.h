#pragma once

#include "ImmediateInteraction.h"
#include <variant>
#include <type_traits>

namespace dsp {
struct HealBehavior { int amount; };
struct StatusBehavior { InteractionEffect effect; double duration; };
struct ParticleBehavior {
    InteractionParticle::Kind kind;
    QPointF velocity;
    double duration;
    unsigned color;
};
struct DisplaceBehavior { int pixels; }; // Negative repels, positive attracts.

struct HorizontalPushBehavior { int horizontal, vertical; };
struct ActorBurstBehavior {
    InteractionParticle::Kind kind;
    int count, minX, maxX, minY, maxY;
    double duration;
    unsigned color;
};
struct CursorTrailBehavior { unsigned color; };
struct WorkAreaSnowBehavior {};
struct NearestTarget { int exclusiveDistance; };
struct IceMarkerBehavior { unsigned color; };
struct ActorSnowBehavior { unsigned color; };

using InteractionBehavior = std::variant<HealBehavior, StatusBehavior, ParticleBehavior,
                                         DisplaceBehavior, HorizontalPushBehavior>;

struct InteractionRule {
    QString species;
    double cooldownMs;
    InteractionTrigger trigger;
    int targetPadding;
    std::vector<InteractionBehavior> behaviors;
    int verticalPadding = -1;
    bool includeActor = false;
    bool excludeDragging = false;
    std::vector<std::variant<ActorBurstBehavior, CursorTrailBehavior, WorkAreaSnowBehavior, IceMarkerBehavior, ActorSnowBehavior>> afterTargets;
    std::optional<NearestTarget> nearest;

};

inline ImmediateInteraction composeRule(InteractionManager &manager, InteractionRule rule) {
    auto [species, cooldown, trigger, padding, behaviors, verticalPadding, includeActor, excludeDragging, afterTargets, nearest] = std::move(rule);
    return {std::move(species), cooldown, std::move(trigger),
        [&manager, padding, verticalPadding, includeActor, excludeDragging, nearest, behaviors = std::move(behaviors), afterTargets = std::move(afterTargets)](
            const InteractionContext &ctx, const InteractionDemon &actor) {
            const int y = verticalPadding < 0 ? padding : verticalPadding;
            const QRect reach = actor.body.adjusted(-padding, -y, padding, y);
            const auto eligible = [&](const InteractionDemon &target) {
                return target.available && (includeActor || target.id != actor.id) &&
                    (!excludeDragging || !target.dragging);
            };
            const InteractionDemon *closest = nullptr;
            if (nearest) {
                int distance = nearest->exclusiveDistance;
                for (const auto &target : ctx.demons) {
                    if (!eligible(target)) continue;
                    const int gap = (target.body.center() - actor.body.center()).manhattanLength();
                    if (gap < distance) {
                        closest = &target;
                        distance = gap;
                    }
                }
            }
            for (const auto &target : ctx.demons) {
                if (behaviors.empty()) break;
                if (!eligible(target) || (nearest ? &target != closest : !reach.intersects(target.body)))
                    continue;
                for (const auto &behavior : behaviors)
                    std::visit([&](const auto &step) {
                        using Step = std::decay_t<decltype(step)>;
                        if constexpr (std::is_same_v<Step, HealBehavior>) {
                            ctx.applyEffect({InteractionEffect::Heal, target.id, step.amount, step.amount});
                        } else if constexpr (std::is_same_v<Step, StatusBehavior>) {
                            ctx.applyEffect({step.effect, target.id, 0, 0, step.duration});
                        } else if constexpr (std::is_same_v<Step, ParticleBehavior>) {
                            manager.spawn({step.kind, target.body.center(), step.velocity, step.duration, step.color});
                        } else if constexpr (std::is_same_v<Step, HorizontalPushBehavior>) {
                            const int side = target.body.center().x() < actor.body.center().x() ? -1 : 1;
                            ctx.applyEffect({InteractionEffect::Teleport, target.id, 0, 0, 0,
                                QPoint(step.horizontal * side, step.vertical)});
                        } else {
                            const QPoint delta = actor.body.center() - target.body.center();
                            const int distance = delta.manhattanLength();
                            if (distance)
                                ctx.applyEffect({InteractionEffect::Teleport, target.id, 0, 0, 0.,
                                    delta * (std::min(step.pixels, distance) / double(distance))});
                        }
                    }, behavior);
            }
            for (const auto &behavior : afterTargets)
                std::visit([&](const auto &step) {
                    using Step = std::decay_t<decltype(step)>;
                    if constexpr (std::is_same_v<Step, ActorBurstBehavior>) {
                        for (int i = 0; i < step.count; ++i)
                            manager.spawn({step.kind, actor.body.center(),
                                QPointF(ctx.randomInclusive(step.minX, step.maxX),
                                        ctx.randomInclusive(step.minY, step.maxY)),
                                step.duration, step.color});
                    } else if constexpr (std::is_same_v<Step, CursorTrailBehavior>) {
                        const QPointF origin = actor.body.center();
                        const QPointF direction = ctx.cursor - actor.body.center();
                        for (int i = 0; i < 9; ++i)
                            manager.spawn({InteractionParticle::Kind::Smoke, origin + direction * (i / 8.),
                                QPointF((i % 2 ? 1 : -1) * 21, -20), .7, step.color});
                    } else if constexpr (std::is_same_v<Step, IceMarkerBehavior>) {
                        const QPoint center = closest ? closest->body.center() : ctx.cursor;
                        InteractionParticle ice{InteractionParticle::Kind::Ice, center, {}, 1., step.color, 120};
                        ice.sprite = {"ice",0,8,1};
                        manager.spawn(ice);
                    } else if constexpr (std::is_same_v<Step, ActorSnowBehavior>) {
                        for (int i = 0, n = qRound(12*ctx.intensity); i < n; ++i) {
                            InteractionParticle snow{InteractionParticle::Kind::Snow,
                                actor.body.center()+QPoint(ctx.randomInclusive(-45,45),-45), QPointF(0,40), 1.1};
                            snow.sprite = {"snowflake",ctx.randomInclusive(0,7),1,2};
                            snow.sprite.tint = step.color;
                            manager.spawn(snow);
                        }
                    } else {
                        const auto area = std::find_if(ctx.workAreas.begin(), ctx.workAreas.end(),
                            [&](const QRect &bounds) { return bounds.contains(actor.body.center()); });
                        if (area == ctx.workAreas.end() || area->height() < 70) return;
                        for (int i = 0; i < 36; ++i) {
                            const QPointF start(ctx.randomInclusive(area->left(), area->right()),
                                ctx.randomInclusive(area->bottom() - 65, area->bottom() - 30));
                            manager.spawn({InteractionParticle::Kind::Snow, start,
                                QPointF(0., ctx.randomInclusive(10, 20)), 1.4, 0xffecf9ff});
                        }
                    }
                }, behavior);
        }};
}
}
