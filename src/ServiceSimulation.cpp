#include "Service.h"
#include "SimulationPolicies.h"
#include "DesktopArena.h"
#include <QDialog>
#include <QPlainTextEdit>
#include <QDateTime>
#include <algorithm>

namespace dsp {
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
    const auto remaining = simulation::expireReminders(config.values["reminders"].toArray(),
        [] { return QDateTime::currentMSecsSinceEpoch(); },
        [this](const QString &text) { logEvent(text); });
    if (remaining) {
        config.values["reminders"] = *remaining;
        dirty = true;
    }
}

} // namespace dsp
