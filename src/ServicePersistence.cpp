#include "Service.h"

namespace dsp {
bool Service::save(QString *error) {
    QJsonArray persistent;
    const auto active = manager.json(false);
    for (const auto &entry : active) {
        if (entry.toObject()["id"].toString() == encounterBossId)
            continue;
        auto snapshot = entry.toObject();
        snapshot.remove("level");
        persistent.append(snapshot);
    }
    config.values["instances"] = persistent;
    bool saved = config.save(error);
    if (saved)
        dirty = false;
    return saved;
}
bool Service::restoreSnapshots(QString *error) {
    if (config.values["restore"].toBool()) {
        QJsonArray available;
        const auto activeIds = availableSpecies();
        for (const auto &instance : config.values["instances"].toArray()) {
            auto snapshot = instance.toObject();
            const auto id = snapshot["species"].toString();
            // An obsolete snapshot must not resurrect a missing character.
            // Preserve the legacy alias only while its target actually exists.
            const auto canonical = id == "Zombie" && activeIds.contains("ZombieSMT")
                ? QStringLiteral("ZombieSMT") : id;
            if (!activeIds.contains(canonical)) continue;
            snapshot["species"] = canonical;
            available.append(snapshot);
        }
        if (!manager.restore(available, error))
            return false;
        if (available.size() != config.values["instances"].toArray().size()) {
            config.values["instances"] = available;
            dirty = true;
        }
    }
    return true;
}
} // namespace dsp
