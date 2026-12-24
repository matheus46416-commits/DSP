#include "Service.h"
#include "SimulationPolicies.h"

namespace dsp {
QString Service::protagonistInstanceId() const {
    for (auto it = manager.instances.cbegin(); it != manager.instances.cend(); ++it)
        if (it->species == "DemiFiend" && !it->removing && it->stats.hp > 0)
            return it.key();
    return {};
}

int Service::protagonistLevel() const {
    const auto id = protagonistInstanceId();
    if (!id.isEmpty()) return manager.instances.value(id).stats.level;
    const auto *definition = catalog.find("DemiFiend");
    for (const auto &value : config.values["instances"].toArray()) {
        const auto snapshot = value.toObject();
        if (snapshot["species"].toString() == "DemiFiend") {
            const int base = definition ? definition->stats.level : 1;
            return std::clamp(base + snapshot["levelsGained"].toInt(), 1, 99);
        }
    }
    const auto checkpoint = config.values["checkpoint"].toObject();
    for (const auto &value : checkpoint["instances"].toArray()) {
        const auto snapshot = value.toObject();
        if (snapshot["species"].toString() == "DemiFiend")
            return std::clamp(snapshot["level"].toInt(1), 1, 99);
    }
    return definition ? std::clamp(definition->stats.level, 1, 99) : 1;
}

bool Service::protagonistWasDefeated() const {
    bool found = false;
    for (auto it = manager.instances.cbegin(); it != manager.instances.cend(); ++it)
        if (it->species == "DemiFiend") {
            found = true;
            if (it->stats.hp <= 0 || battle.wasDefeated(it.key())) return true;
        }
    return !found && !config.values["checkpoint"].toObject().isEmpty();
}

void Service::captureCampaignCheckpoint(const QString &boss) {
    QJsonArray roster;
    const auto temporary = temporaryBossIds();
    for (const auto &value : manager.json(false)) {
        auto snapshot = value.toObject();
        if (!temporary.contains(snapshot["id"].toString())) {
            const auto unit = manager.instances.constFind(snapshot["id"].toString());
            const auto *definition = catalog.find(snapshot["species"].toString());
            if (unit != manager.instances.cend() && unit->playerOwned && definition) {
                snapshot["hp"] = unit->maxHp(*definition);
                snapshot["mp"] = unit->maxMp(*definition);
            }
            roster.append(snapshot);
        }
    }
    if (roster.isEmpty() || protagonistInstanceId().isEmpty()) return;
    const int stage = simulation::campaignStageAfterBoss(
        config.values.value("campaignStage").toInt(0), boss);
    config.values["campaignStage"] = stage;
    config.values["checkpoint"] = QJsonObject{
        {"instances", roster},
        {"bossWins", config.values["bossWins"]},
        {"bossUnlocks", config.values["bossUnlocks"]},
        {"commonEnemyUnlocks", config.values["commonEnemyUnlocks"]},
        {"legacyCommonEnemyUnlocks", config.values["legacyCommonEnemyUnlocks"]},
        {"boss", boss},
        {"campaignStage", stage}};
    config.values["checkpointBoss"] = boss;
    dirty = true;
}

bool Service::restoreCampaignCheckpoint(QString *error) {
    const auto checkpoint = config.values["checkpoint"].toObject();
    const auto roster = checkpoint["instances"].toArray();
    bool hasProtagonist = false;
    for (const auto &value : roster)
        hasProtagonist = hasProtagonist ||
            (value.toObject()["species"].toString() == "DemiFiend" && value.toObject()["hp"].toInt() > 0);
    if (roster.isEmpty() || !hasProtagonist)
        return false;
    if (!manager.restore(roster, error)) return false;
    // Restore replaces the model instances but reuses desktop overlays keyed by
    // instance ID. Rebase both positions and each overlay's native-position
    // cache so a stale window cannot pin the restored character in a corner.
    for (auto it = manager.instances.begin(); it != manager.instances.end(); ++it) {
        const auto *definition = catalog.find(it->species);
        if (!definition) continue;
        it->position = OverlayWidget::constrainPosition(it->position, nullptr, definition->viewportScale);
        it->pet = {};
        it->wanderClip.clear();
        if (auto *window = windows.value(it.key()))
            window->resetDesktopPosition(it->position);
    }
    config.values["bossWins"] = checkpoint["bossWins"].isObject()
        ? checkpoint["bossWins"] : QJsonObject{};
    config.values["bossUnlocks"] = checkpoint["bossUnlocks"].isArray()
        ? checkpoint["bossUnlocks"] : QJsonArray{};
    config.values["commonEnemyUnlocks"] = checkpoint["commonEnemyUnlocks"].isArray()
        ? checkpoint["commonEnemyUnlocks"] : QJsonArray{};
    config.values["legacyCommonEnemyUnlocks"] = checkpoint.contains("legacyCommonEnemyUnlocks")
        ? checkpoint["legacyCommonEnemyUnlocks"].toBool()
        : config.values["legacyCommonEnemyUnlocks"].toBool();
    config.values["checkpointBoss"] = checkpoint["boss"].toString();
    const int storedStage = checkpoint.value("campaignStage").toInt(-1);
    const int migratedStage = storedStage >= 0 && storedStage <= 7
        ? storedStage : simulation::campaignStageAfterBoss(0, checkpoint["boss"].toString());
    config.values["campaignStage"] = migratedStage;
    config.values["bossStreaks"] = QJsonObject{};
    assignedTeams.clear();
    encounterBossId.clear();
    encounterBossSpecies.clear();
    encounterBossTeam.clear();
    encounterFirst.clear();
    encounterSecond.clear();
    encounterSpeciesById.clear();
    dirty = true;
    for (auto it = manager.instances.cbegin(); it != manager.instances.cend(); ++it)
        if (it->species == "Pixie" && !it->removing && it->stats.hp > 0)
            assignedTeams[it.key()] = 1;
    return true;
}

bool Service::ensureStarterPixie(QString *error) {
    const int stage = std::clamp(config.values.value("campaignStage").toInt(0), 0, 7);
    const bool progressed = stage > 0 || !config.values.value("checkpointBoss").toString().isEmpty();
    const bool alreadyGranted = config.values.value("starterPixieGranted").toBool();
    if (progressed || alreadyGranted) {
        if (!alreadyGranted) {
            config.values["starterPixieGranted"] = true;
            dirty = true;
        }
        for (auto it = manager.instances.cbegin(); it != manager.instances.cend(); ++it)
            if (it->species == "Pixie" && !it->removing && it->stats.hp > 0)
                assignedTeams[it.key()] = 1;
        return true;
    }

    QString pixieId;
    for (auto it = manager.instances.cbegin(); it != manager.instances.cend(); ++it) {
        if (it->species == "Pixie" && !it->removing) {
            pixieId = it.key();
            break;
        }
    }
    if (pixieId.isEmpty()) {
        pixieId = summonAtDefaultPosition("Pixie", error);
        if (pixieId.isEmpty()) return false;
    }
    const auto pixie = manager.instances.constFind(pixieId);
    if (pixie != manager.instances.cend() && pixie->stats.hp > 0)
        assignedTeams[pixieId] = 1;
    config.values["starterPixieGranted"] = true;
    dirty = true;
    captureCampaignCheckpoint({});
    return true;
}

bool Service::initializeCampaign(QString *error) {
    if (qEnvironmentVariableIntValue("DSP_BENCHMARK_CONTROLLED") == 1 || !catalog.find("DemiFiend"))
        return true;

    if (protagonistInstanceId().isEmpty()) {
        QString checkpointError;
        if (!restoreCampaignCheckpoint(&checkpointError)) {
            manager.instances.clear();
            config.values["bossWins"] = QJsonObject{};
            config.values["bossUnlocks"] = QJsonArray{};
            config.values["commonEnemyUnlocks"] = QJsonArray{};
            config.values["legacyCommonEnemyUnlocks"] = false;
            config.values["bossStreaks"] = QJsonObject{};
            config.values["checkpoint"] = QJsonObject{};
            config.values["checkpointBoss"] = QString{};
            config.values["campaignStage"] = 0;
            const auto id = summonAtDefaultPosition("DemiFiend", error);
            if (id.isEmpty()) return false;
            if (!ensureStarterPixie(error)) return false;
            captureCampaignCheckpoint({});
            return true;
        }
        return ensureStarterPixie(error);
    }

    if (!ensureStarterPixie(error)) return false;
    if (config.values["checkpoint"].toObject().isEmpty())
        captureCampaignCheckpoint({});
    return true;
}

bool Service::save(QString *error) {
    QJsonArray persistent;
    // Defeated members are persistent roster state; omit only temporary bosses.
    const auto active = manager.json(true);
    for (const auto &entry : active) {
        if (temporaryBossIds().contains(entry.toObject()["id"].toString()))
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
        // Persist the filtered active instances at the next normal save.
        // Do not rewrite the input snapshot during restore: locked bosses may
        // become available before that save, and failed restores stay atomic.
        if (available.size() != config.values["instances"].toArray().size())
            dirty = true;
    }
    return true;
}
} // namespace dsp
