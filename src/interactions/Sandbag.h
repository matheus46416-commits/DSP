#pragma once
#include "../InteractionManager.h"
#include <QMap>
#include <cmath>

namespace dsp {
class SandbagInteraction final : public DemonInteraction {
    struct Kick {
        QPointF center, velocity;
        QRect bounds;
        int bounces = 0;
        int nextSide = 1;
    };
    QMap<QString, Kick> kicks;
    InteractionManager &manager;
    static constexpr double gravity = 980., rebound = .47, friction = .72;
    static constexpr int launchSpeed = 210, launchLift = 740;
    static constexpr int maxBounces = 3;
    static constexpr double maxLift = 1060.;

    void launch(const InteractionContext &ctx, Kick &kick) {
        kick.velocity.setX(kick.nextSide * launchSpeed);
        kick.nextSide = -kick.nextSide;
        kick.velocity.setY(-std::min(maxLift, launchLift + std::max(0., -kick.velocity.y()) * .45));
        kick.bounces = 0;
        InteractionParticle hit{InteractionParticle::Kind::Spark, ctx.cursor, {}, .26};
        hit.sprite = {"flash", 0, 1, 2};
        manager.spawn(hit);
    }
public:
    explicit SandbagInteraction(InteractionManager &manager) : manager(manager) {
        id = characterId = "Sandbag";
        cooldownMs = 0;
    }
    bool canTrigger(const InteractionContext &ctx, const InteractionDemon &actor) const override {
        return !actor.body.isEmpty() && interactionTrigger::event(InteractionEventType::Click)(ctx, actor);
    }
    void start(const InteractionContext &ctx, const InteractionDemon &actor) override {
        const auto center = actor.body.center();
        const auto screen = std::find_if(ctx.workAreas.begin(), ctx.workAreas.end(),
                                         [&](const QRect &area) { return area.contains(center); });
        if (screen == ctx.workAreas.end())
            return;
        const QRect bounds = screen->adjusted(center.x() - actor.body.left(), center.y() - actor.body.top(),
                                              center.x() - actor.body.right(), center.y() - actor.body.bottom());
        if (!bounds.isValid())
            return;
        auto kick = kicks.insert(actor.id, {center, {}, bounds});
        launch(ctx, kick.value());
    }
    InteractionPhase update(const InteractionContext &ctx, const InteractionDemon &actor,
                            InteractionPhase phase, double dt) override {
        auto kick = kicks.find(actor.id);
        if (kick == kicks.end())
            return InteractionPhase::Cooldown;
        const bool clicked = canTrigger(ctx, actor);
        if (clicked)
            launch(ctx, kick.value());
        if (phase == InteractionPhase::Armed || clicked)
            ctx.applyEffect({InteractionEffect::PlayAttack, actor.id, 0, 0, 0., {}, false, "hurt"});
        const int steps = std::max(1, int(std::ceil(dt / .008)));
        const double step = dt / steps;
        for (int i = 0; i < steps; ++i) {
            kick->velocity.ry() += gravity * step;
            kick->center += kick->velocity * step;
            if (kick->center.x() < kick->bounds.left() || kick->center.x() > kick->bounds.right()) {
                kick->center.setX(std::clamp(kick->center.x(), double(kick->bounds.left()),
                                            double(kick->bounds.right())));
                kick->velocity.rx() *= -friction;
            }
            if (kick->center.y() < kick->bounds.top()) {
                kick->center.setY(kick->bounds.top());
                kick->velocity.setY(std::max(0., kick->velocity.y()));
                break;
            }
            if (kick->center.y() >= kick->bounds.bottom() && kick->velocity.y() > 0.) {
                kick->center.setY(kick->bounds.bottom());
                kick->velocity.ry() *= -rebound;
                kick->velocity.rx() *= friction;
                ++kick->bounces;
                manager.spawn({InteractionParticle::Kind::Shockwave,
                               kick->center + QPointF(0,actor.body.bottom()-actor.body.center().y()),
                               {}, .22, 0xffeee1ce});
                if (kick->bounces >= maxBounces)
                    break;
            }
        }
        ctx.applyEffect({InteractionEffect::Teleport, actor.id, 0, 0, 0.,
                         kick->center.toPoint() - actor.body.center(), false, "sandbag-kick"});
        return kick->bounces >= maxBounces ? InteractionPhase::Cooldown : InteractionPhase::Running;
    }
    void reset() override { kicks.clear(); }
    void end(const QString &id) override { kicks.remove(id); }
    void cancel(const QString &id, InteractionCancel) override { end(id); }
};
}
