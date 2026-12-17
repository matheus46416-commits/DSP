#pragma once
#include "Motion.h"

namespace dsp {
inline MotionInteraction aliceInteraction(InteractionManager &manager) {
    constexpr int cursorRadius = 60, burstRadius = 240;
    constexpr double burstTime = 4.5;
    return {"Alice", 20000, 5.3, interactionTrigger::cursorNear(cursorRadius),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            if (now < burstTime && !interactionTrigger::cursorNear(cursorRadius)(ctx, actor))
                return;
            const auto center = actor.body.center();
            if (now < burstTime && int(before * before * ctx.intensity / 2) != int(now * now * ctx.intensity / 2)) {
                manager.spawnOriginal({InteractionParticle::Kind::Aura, center, {}, .5, 0x99ff91d8,
                               int(24 + 86 * now / burstTime)});
                InteractionParticle note{InteractionParticle::Kind::Spark, center,
                                         QPointF(ctx.randomInclusive(-15,15),-40), 1.5};
                note.sprite = {"note", 0, 1, 2};
                note.sprite.tint = ctx.randomInclusive(0,1) ? 0xffff91d8 : 0xff211423;
                manager.spawnOriginal(note);
            }
            if (before >= burstTime || now < burstTime || !interactionTrigger::cursorNear(cursorRadius)(ctx, actor))
                return;
            // TODO_SPRITE: pose específica de cantar e apontar o ursinho.
            ctx.applyEffect({InteractionEffect::PlayAttack, actor.id});
            // Ponto de extensão para áudio sincronizado com a explosão.
            for (const auto &target : ctx.demons) {
                if (!target.available || target.dragging || target.id == actor.id ||
                    (target.body.center() - center).manhattanLength() > burstRadius)
                    continue;
                ctx.applyEffect({InteractionEffect::Faint, target.id, 0, 0, ctx.randomInclusive(3000,4000)/1000.});
                InteractionParticle soul{InteractionParticle::Kind::Spark,target.body.center(),QPointF(7,-58),1.2};
                soul.sprite = {"soul",0,1,2};
                soul.sprite.tint = 0xffe79aff;
                manager.spawnOriginal(soul);
                for (int i = 0, n = std::clamp(qRound(ctx.randomInclusive(1,3)*ctx.intensity),1,3); i < n; ++i) {
                    const auto roll = ctx.randomInclusive(1,10);
                    const QString variant = roll <= 6 ? "lavanda" : roll <= 8 ? "rosa" : "escuro";
                    InteractionParticle bear{InteractionParticle::Kind::Spark, target.body.center(),
                                             QPointF(ctx.randomInclusive(-24,24),-42), 2.};
                    bear.sprite = {"bear-"+variant+"-float", 0, 6, 2};
                    bear.sprite.opacity = .7;
                    bear.sprite.loop = true;
                    bear.sprite.ending = "bear-"+variant+"-fade";
                    manager.spawnOriginal(bear);
                }
            }
        }, interactionTrigger::cursorNear(cursorRadius), burstTime};
}
}
