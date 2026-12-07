#include "Service.h"
#include "SimulationPolicies.h"
#include "DesktopArena.h"
#include <QDialog>
#include <QPlainTextEdit>
#include <QDateTime>
#include <algorithm>

namespace dsp {
void Service::tick() {
    if (paused)
        return;
    PerformanceProbe::Sample sample(performanceProbe, "simulation");
    const auto now = simulationTime();
    const double dt = simulation::advanceTickTime(now, previous);
    advanceInstances(dt);
    advanceBattle();
    updateBattlePresentation(now);
    recoverInstances(dt);
    scheduleBattleTurn(dt);
    processReminders();
    tickDesktopInteractions(now, dt);
    if (!creeperInteraction.anyCharging()) {
#ifdef Q_OS_WIN
        // Controlled benchmark: no unrelated random spawns or encounters.
        if (qEnvironmentVariableIntValue("DSP_BENCHMARK_CONTROLLED") != 1) {
#endif
            tickHerobrine(now);
            randomEncounter(now);
#ifdef Q_OS_WIN
        }
#endif
    }
    tickWander(dt);
    syncWindows();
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
