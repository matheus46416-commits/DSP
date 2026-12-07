#include "SimulationPolicies.h"
#include <algorithm>
namespace dsp::simulation {
void recover(DemonManager &manager, const DemonCatalog &catalog, double dt,
             const BattleMembership &inBattle, const RecoveryNotification &onRecovery) {
    for (auto &unit : manager.instances) {
        if (unit.recoverOutsideBattle(dt, inBattle(unit.id), *catalog.find(unit.species)))
            onRecovery(unit.id);
    }
}
std::optional<QJsonArray> expireReminders(const QJsonArray &reminders,
    const Clock &now, const ReminderNotification &notify) {
    QJsonArray remaining;
    bool changed = false;
    for (auto v : reminders) {
        auto j = v.toObject();
        if (j["due"].toDouble() <= now()) {
            notify(j["text"].toString());
            changed = true;
        } else
            remaining << v;
    }
    if (changed) return remaining;
    return std::nullopt;
}
double advanceTickTime(qint64 now, qint64 &previous) {
    const double dt = std::clamp((now - previous) / 1000., 0., .2);
    previous = now;
    return dt;
}
bool turnDue(bool active, bool busy, double dt, double &elapsed) {
    if (!active || busy) return false;
    elapsed += dt;
    if (elapsed >= .35) {
        elapsed = 0;
        return true;
    }
    return false;
}
}
