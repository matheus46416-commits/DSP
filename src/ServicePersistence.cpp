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
        for (const auto &instance : config.values["instances"].toArray())
            if (availableSpecies().contains(instance.toObject()["species"].toString()) ||
                (instance.toObject()["species"] == "Zombie" && catalog.find("ZombieSMT")))
                available.append(instance);
        if (!manager.restore(available, error))
            return false;
    }
    return true;
}
} // namespace dsp
