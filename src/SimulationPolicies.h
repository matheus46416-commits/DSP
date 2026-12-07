#pragma once
#include "Core.h"

namespace dsp::simulation {
// Ports expose only the information and notifications needed by each policy.
using BattleMembership = std::function<bool(const QString &)>;
using RecoveryNotification = std::function<void(const QString &)>;
void recover(DemonManager &manager, const DemonCatalog &catalog, double dt,
             const BattleMembership &inBattle, const RecoveryNotification &onRecovery);
using Clock = std::function<qint64()>;
using ReminderNotification = std::function<void(const QString &)>;
std::optional<QJsonArray> expireReminders(const QJsonArray &reminders,
    const Clock &now, const ReminderNotification &notify);
// Advance the simulation clock once per tick. Delays above 200 ms are
// deliberately discarded, as in the original Service::tick.
double advanceTickTime(qint64 now, qint64 &previous);
bool turnDue(bool active, bool busy, double dt, double &elapsed);
}
