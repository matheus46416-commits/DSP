#include "Service.h"
#include "SimulationPolicies.h"
#include "DesktopArena.h"
#include <QDialog>
#include <QPlainTextEdit>
#include <QDateTime>
#include <algorithm>

namespace dsp {
void Service::tick() {
    if (advanceHerobrineIntro()) {
        previous=simulationTime();
        return;
    }
    if (herobrineAudio && !battle.active()) stopHerobrineAudio();
    if (paused) {
        refreshSharedPresentation();
        return;
    }
    PerformanceProbe::Sample sample(performanceProbe, "simulation");
    const auto now = simulationTime();
    const double dt = simulation::advanceTickTime(now, previous);
    advanceInstances(dt);
    advanceInteractionDamage(now);
    advanceBattle();
    if (!battle.active() && !battle.busy() &&
        qEnvironmentVariableIntValue("DSP_BENCHMARK_CONTROLLED") != 1 && protagonistWasDefeated()) {
        const QString checkpointName = config.values["checkpointBoss"].toString();
        if (restoreCampaignCheckpoint()) {
            lastBattleReport = QString("Demi-Fiend foi derrotado. Retorno ao checkpoint %1.")
                                   .arg(checkpointName.isEmpty() ? QStringLiteral("inicial") : checkpointName);
            logEvent(lastBattleReport);
            if (panel)
                panel->findChild<QPlainTextEdit *>("latestBattle")->setPlainText(lastBattleReport);
            dirty = true;
        }
    }
    updateBattlePresentation(now);
    recoverInstances(dt);
    scheduleBattleTurn(dt);
    processReminders();
    tickDesktopInteractions(now, dt);
    // Controlled benchmark on every platform: no unrelated random spawns
    // or encounters. Normal desktop sessions retain their existing behavior.
    if (!creeperInteraction.anyCharging() &&
        qEnvironmentVariableIntValue("DSP_BENCHMARK_CONTROLLED") != 1) {
        tickHerobrine(now);
        if (!herobrineIntroParty.isEmpty()) {
            previous=simulationTime();
            return;
        }
        randomEncounter(now);
    }
    tickWander(dt);
    syncWindows();
    tickItems(dt);
    refreshPanel();
}

void Service::advanceInstances(double dt) {
    int before = manager.instances.size();
    manager.advance(dt);
    if (manager.instances.size() != before)
        dirty = true;
}

void Service::recoverInstances(double dt) {
    simulation::recover(manager, catalog, dt,
        [this](const QString &id) { return battle.displayTeam(id) != 0; },
        [this](const QString &id) {
            dirty = true;
            if (auto *window = windows.value(id))
                window->showBattleEffect("heal");
        });
}

void Service::processReminders() {
    const auto reminders = config.values["reminders"].toArray();
    if (reminders.isEmpty())
        return;
    const auto remaining = simulation::expireReminders(reminders,
        [] { return QDateTime::currentMSecsSinceEpoch(); },
        [this](const QString &text) { logEvent(text); });
    if (remaining) {
        config.values["reminders"] = *remaining;
        dirty = true;
    }
}

} // namespace dsp
