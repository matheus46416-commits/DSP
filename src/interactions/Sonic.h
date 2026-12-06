#pragma once
#include "../InteractionManager.h"
#include <QMap>

namespace dsp {
class SonicInteraction final : public DemonInteraction {
    struct Run { QPoint destination; double elapsed = 0; double trail = 0; };
    QMap<QString, Run> runs;
    InteractionManager &manager;
public:
    explicit SonicInteraction(InteractionManager &manager, QString species = "Sonic") : manager(manager) {
        id = characterId = std::move(species);
        cooldownMs = 6500;
    }
    bool canTrigger(const InteractionContext &ctx, const InteractionDemon &actor) const override {
        return ctx.cursorSpeed >= 850. && interactionTrigger::cursorNear(190)(ctx, actor);
    }
    void start(const InteractionContext &ctx, const InteractionDemon &actor) override {
        const auto area = std::find_if(ctx.workAreas.begin(), ctx.workAreas.end(),
                                      [&](const QRect &r) { return r.contains(actor.body.center()); });
        if (area == ctx.workAreas.end())
            return;
        const int margin = std::min(actor.body.width() / 2, (area->width() - 1) / 2);
        const int x = std::clamp(ctx.cursor.x(), area->left() + margin, area->right() - margin);
        runs.insert(actor.id, {{x, actor.body.center().y()}});
    }
    InteractionPhase update(const InteractionContext &ctx, const InteractionDemon &actor,
                            InteractionPhase, double dt) override {
        auto run = runs.find(actor.id);
        if (run == runs.end())
            return InteractionPhase::Cooldown;
        run->elapsed += dt;
        run->trail += dt;
        const QPoint center = actor.body.center();
        const int delta = run->destination.x() - center.x();
        if (std::abs(delta) <= 2 || run->elapsed >= .85)
            return InteractionPhase::Cooldown;
        if (run->trail >= .034) {
            ctx.applyEffect({InteractionEffect::Afterimage, actor.id});
            manager.spawn({InteractionParticle::Kind::Trail, center, {}, .25,
                           characterId == "Shadow" ? 0xfffa332d : 0xff3a9fff});
            run->trail = 0;
        }
        const int maxStep = std::max(0, qRound(dt * 750));
        ctx.applyEffect({InteractionEffect::Teleport, actor.id, 0, 0, 0,
                         QPoint(std::clamp(delta, -maxStep, maxStep), 0)});
        return InteractionPhase::Running;
    }
    void end(const QString &actor) override { runs.remove(actor); }
    void cancel(const QString &actor, InteractionCancel) override { end(actor); }
};
}
