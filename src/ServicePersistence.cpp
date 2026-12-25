#include "Service.h"
#include "SimulationPolicies.h"
#include <QDateTime>
#include <QFile>
#include <QFileInfo>

namespace dsp {
namespace {
QJsonObject itemEffectJson(const ItemEffect &effect) {
    return {{"kind", effect.kind}, {"resource", effect.resource}, {"percent", effect.percent},
            {"amount", effect.amount}, {"nextBattle", effect.nextBattle}, {"personal", effect.personal},
            {"stat", effect.stat}, {"condition", effect.condition}, {"target", effect.target},
            {"turns", effect.turns}, {"stages", effect.stages},
            {"durationSeconds", effect.durationSeconds}, {"scale", effect.scale}};
}

bool itemEffectFromJson(const QJsonObject &json, ItemEffect *effect) {
    if (!effect || !json.value("kind").isString() || !json.value("resource").isString() ||
        !json.value("percent").isDouble() || !json.value("amount").isDouble() ||
        !json.value("nextBattle").isBool() || !json.value("personal").isBool() ||
        !json.value("stat").isString() || !json.value("condition").isString() ||
        !json.value("target").isString() || !json.value("turns").isDouble() ||
        !json.value("stages").isDouble() || !json.value("durationSeconds").isDouble() ||
        !json.value("scale").isDouble())
        return false;
    ItemEffect parsed;
    parsed.kind = json.value("kind").toString();
    parsed.resource = json.value("resource").toString();
    parsed.percent = json.value("percent").toInt();
    parsed.amount = json.value("amount").toInt();
    parsed.nextBattle = json.value("nextBattle").toBool();
    parsed.personal = json.value("personal").toBool();
    parsed.stat = json.value("stat").toString();
    parsed.condition = json.value("condition").toString();
    parsed.target = json.value("target").toString();
    parsed.turns = json.value("turns").toInt();
    parsed.stages = json.value("stages").toInt();
    parsed.durationSeconds = json.value("durationSeconds").toInt();
    parsed.scale = json.value("scale").toDouble();
    const bool resource = parsed.kind == "resource" &&
        (parsed.resource == "hp" || parsed.resource == "sp") &&
        ((parsed.amount != 0 && parsed.amount >= -10000 && parsed.amount <= 10000) ||
         (parsed.amount == 0 && parsed.percent != 0 && parsed.percent >= -100 && parsed.percent <= 100)) &&
        (parsed.target == "self" || parsed.target == "allies");
    const bool scale = parsed.kind == "scale" && parsed.scale >= .5 && parsed.scale <= 2. &&
        parsed.durationSeconds >= 1 && parsed.durationSeconds <= 300;
    const bool stage = parsed.kind == "stage" &&
        QStringList{"attack", "defense", "accuracy", "magic", "evasion"}.contains(parsed.stat) &&
        parsed.stages != 0 && std::abs(parsed.stages) <= 4;
    const bool condition = parsed.kind == "condition" && parsed.nextBattle &&
        QStringList{"charm", "sleep", "poison", "shock", "freeze", "panic", "mute", "fear", "burn", "curse", "berserk"}
            .contains(parsed.condition) &&
        QStringList{"self", "allies", "enemies", "everyone"}.contains(parsed.target) &&
        parsed.turns >= 1 && parsed.turns <= 10;
    const bool encounter = parsed.kind == "encounter" && !parsed.nextBattle;
    if (!resource && !scale && !stage && !condition && !encounter) return false;
    *effect = parsed;
    return true;
}

QJsonObject pendingItemsJson(const PendingItems &pending, const QSet<QString> &savedInstances) {
    QJsonObject result;
    for (auto it = pending.cbegin(); it != pending.cend(); ++it) {
        if (!savedInstances.contains(it.key()) || it.value().isEmpty()) continue;
        QJsonArray items;
        for (const auto &item : it.value())
            items.append(QJsonObject{{"name", item.name}, {"effect", itemEffectJson(item.effect)}});
        result.insert(it.key(), items);
    }
    return result;
}
} // namespace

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

bool Service::captureCampaignCheckpoint(const QString &boss, QString *error) {
    QJsonArray roster;
    QJsonArray exorcised;
    const auto temporary = temporaryBossIds();
    for (const auto &value : manager.json(true)) {
        auto snapshot = value.toObject();
        const auto id = snapshot["id"].toString();
        const auto unit = manager.instances.constFind(id);
        if (unit != manager.instances.cend() && unit->playerOwned && !temporary.contains(id))
            roster.append(snapshot);
    }
    for (const auto &unit : exorcisedPlayerInstances)
        if (unit.playerOwned && unit.species != "DemiFiend")
            exorcised.append(unit.json());
    if (roster.isEmpty() || protagonistInstanceId().isEmpty()) {
        if (error) *error = "Não foi possível criar checkpoint sem Demi-Fiend ativo.";
        return false;
    }
    QSet<QString> savedInstances;
    for (const auto &snapshot : roster)
        savedInstances.insert(snapshot.toObject().value("id").toString());
    const auto savedPendingItems = pendingItemsJson(pendingItems, savedInstances);
    const int stage = simulation::campaignStageAfterBoss(
        config.values.value("campaignStage").toInt(0), boss);
    QJsonObject savedTeams;
    for (auto it = assignedTeams.cbegin(); it != assignedTeams.cend(); ++it) {
        const auto unit = manager.instances.constFind(it.key());
        if (unit != manager.instances.cend() && unit->playerOwned && it.value() >= 1 && it.value() <= 2)
            savedTeams.insert(it.key(), it.value());
    }
    const auto oldValues = config.values;
    config.values["campaignStage"] = stage;
    config.values["checkpoint"] = QJsonObject{
        {"version", 2},
        {"instances", roster},
        {"exorcisedInstances", exorcised},
        {"assignedTeams", savedTeams},
        {"pendingItems", savedPendingItems},
        {"bossWins", config.values["bossWins"]},
        {"bossUnlocks", config.values["bossUnlocks"]},
        {"commonEnemyUnlocks", config.values["commonEnemyUnlocks"]},
        {"legacyCommonEnemyUnlocks", config.values["legacyCommonEnemyUnlocks"]},
        {"bossStreaks", config.values["bossStreaks"]},
        {"herobrineSightings", config.values["herobrineSightings"]},
        {"starterPixieGranted", config.values["starterPixieGranted"]},
        {"boss", boss},
        {"campaignStage", stage}};
    config.values["checkpointBoss"] = boss;
    dirty = true;
    if (save(error)) return true;
    config.values = oldValues;
    dirty = true;
    return false;
}

bool Service::restoreCampaignCheckpoint(QString *error) {
    const auto checkpoint = config.values["checkpoint"].toObject();
    const auto roster = checkpoint["instances"].toArray();
    if (!checkpoint.value("version").isDouble() || checkpoint.value("version").toInt() != 2) {
        if (error) *error = "Checkpoint legado não contém o snapshot completo exigido; save preservado para decisão de migração.";
        return false;
    }
    const auto requiredType = [&](const char *key, QJsonValue::Type type) {
        return checkpoint.contains(QLatin1String(key)) && checkpoint.value(QLatin1String(key)).type() == type;
    };
    if (!requiredType("instances", QJsonValue::Array) ||
        !requiredType("exorcisedInstances", QJsonValue::Array) ||
        !requiredType("assignedTeams", QJsonValue::Object) ||
        !requiredType("pendingItems", QJsonValue::Object) ||
        !requiredType("bossWins", QJsonValue::Object) ||
        !requiredType("bossUnlocks", QJsonValue::Array) ||
        !requiredType("commonEnemyUnlocks", QJsonValue::Array) ||
        !requiredType("legacyCommonEnemyUnlocks", QJsonValue::Bool) ||
        !requiredType("bossStreaks", QJsonValue::Object) ||
        !requiredType("herobrineSightings", QJsonValue::Double) ||
        !requiredType("starterPixieGranted", QJsonValue::Bool) ||
        !requiredType("boss", QJsonValue::String) ||
        !requiredType("campaignStage", QJsonValue::Double) ||
        checkpoint.value("campaignStage").toInt(-1) < 0 || checkpoint.value("campaignStage").toInt(-1) > 7 ||
        checkpoint.value("herobrineSightings").toInt(-1) < 0) {
        if (error) *error = "Checkpoint v2 incompleto ou inválido; save preservado e não carregado.";
        return false;
    }
    bool hasProtagonist = false;
    QSet<QString> snapshotIds;
    const auto validateRows = [&](const QJsonArray &rows, bool active) {
        for (const auto &value : rows) {
            if (!value.isObject()) return false;
            const auto row = value.toObject();
            const auto id = row.value("id").toString();
            const auto species = row.value("species").toString();
            const auto *definition = catalog.find(species);
            if (id.isEmpty() || snapshotIds.contains(id) || !definition ||
                !row.value("playerOwned").isBool() || !row.value("playerOwned").toBool() ||
                !row.value("level").isDouble() || !row.value("hp").isDouble() ||
                !row.value("mp").isDouble() || !row.value("levelsGained").isDouble() ||
                !row.value("experience").isDouble() || row.value("level").toInt() < definition->stats.level ||
                row.value("hp").toInt() < 0 || row.value("hp").toInt() > 100000 ||
                row.value("mp").toInt() < 0 || row.value("mp").toInt() > 100000 ||
                row.value("levelsGained").toInt() < 0 || row.value("experience").toInt() < 0)
                return false;
            snapshotIds.insert(id);
            if (active && species == "DemiFiend" && row.value("hp").toInt() > 0)
                hasProtagonist = true;
        }
        return true;
    };
    if (roster.isEmpty() || roster.size() > DemonManager::MaxActive ||
        !validateRows(roster, true) ||
        !validateRows(checkpoint["exorcisedInstances"].toArray(), false) || !hasProtagonist) {
        if (error) *error = "Checkpoint v2 contém instâncias inválidas ou não possui Demi-Fiend vivo; save preservado.";
        return false;
    }
    const auto savedTeams = checkpoint.value("assignedTeams").toObject();
    for (auto it = savedTeams.begin(); it != savedTeams.end(); ++it) {
        if (!snapshotIds.contains(it.key()) || !it.value().isDouble() ||
            (it.value().toInt() != 1 && it.value().toInt() != 2)) {
            if (error) *error = "Checkpoint v2 contém atribuição de equipe incompatível; save preservado.";
            return false;
        }
    }
    const auto savedPendingItems = checkpoint.value("pendingItems").toObject();
    for (auto it = savedPendingItems.begin(); it != savedPendingItems.end(); ++it) {
        if (!snapshotIds.contains(it.key()) || !it.value().isArray()) {
            if (error) *error = "Checkpoint v2 contém itens pendentes sem dono válido; save preservado.";
            return false;
        }
        for (const auto &value : it.value().toArray()) {
            const auto row = value.toObject();
            ItemEffect effect;
            if (!value.isObject() || !row.value("name").isString() || row.value("name").toString().isEmpty() ||
                !row.value("effect").isObject() || !itemEffectFromJson(row.value("effect").toObject(), &effect)) {
                if (error) *error = "Checkpoint v2 contém item pendente inválido; save preservado.";
                return false;
            }
        }
    }
    if (!manager.restore(roster, error)) return false;
    pendingItems.clear();
    itemScales.clear();
    itemEncounterRequested = false;
    fallingItems.clear();
    itemCountdown = 300.;
    for (auto it = savedPendingItems.begin(); it != savedPendingItems.end(); ++it)
        for (const auto &value : it.value().toArray()) {
            const auto row = value.toObject();
            ItemEffect effect;
            if (itemEffectFromJson(row.value("effect").toObject(), &effect))
                pendingItems[it.key()].append({row.value("name").toString(), effect});
        }
    exorcisedPlayerInstances.clear();
    const auto archived = checkpoint["exorcisedInstances"].toArray();
    for (qsizetype offset = 0; offset < archived.size(); offset += DemonManager::MaxActive) {
        QJsonArray batch;
        for (qsizetype index = offset;
             index < archived.size() && index < offset + DemonManager::MaxActive; ++index)
            batch.append(archived.at(index));
        DemonManager decoder(catalog);
        decoder.limit = DemonManager::MaxActive;
        if (!decoder.restore(batch, error)) return false;
        for (auto it = decoder.instances.cbegin(); it != decoder.instances.cend(); ++it) {
            auto restored = it.value();
            if (manager.instances.contains(restored.id) || exorcisedPlayerInstances.contains(restored.id))
                restored.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
            restored.playerOwned = true;
            exorcisedPlayerInstances.insert(restored.id, restored);
        }
    }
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
    config.values["bossStreaks"] = checkpoint["bossStreaks"].isObject()
        ? checkpoint["bossStreaks"] : QJsonObject{};
    config.values["herobrineSightings"] = checkpoint["herobrineSightings"].toInt();
    config.values["starterPixieGranted"] = checkpoint["starterPixieGranted"].toBool();
    config.values["checkpointBoss"] = checkpoint["boss"].toString();
    const int storedStage = checkpoint.value("campaignStage").toInt(-1);
    const int migratedStage = storedStage >= 0 && storedStage <= 7
        ? storedStage : simulation::campaignStageAfterBoss(0, checkpoint["boss"].toString());
    config.values["campaignStage"] = migratedStage;
    assignedTeams.clear();
    for (auto it = savedTeams.begin(); it != savedTeams.end(); ++it) {
        const int team = it.value().toInt();
        const auto unit = manager.instances.constFind(it.key());
        if (unit != manager.instances.cend() && unit->playerOwned && team >= 1 && team <= 2)
            assignedTeams.insert(it.key(), team);
    }
    encounterBossId.clear();
    encounterBossSpecies.clear();
    encounterBossTeam.clear();
    encounterFirst.clear();
    encounterSecond.clear();
    encounterSpeciesById.clear();
    dirty = true;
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
    return captureCampaignCheckpoint({}, error);
}

bool Service::initializeCampaign(QString *error) {
    if (qEnvironmentVariableIntValue("DSP_BENCHMARK_CONTROLLED") == 1 || !catalog.find("DemiFiend"))
        return true;

    if (!config.values["checkpoint"].toObject().isEmpty()) {
        if (protagonistInstanceId().isEmpty()) {
            if (error) *error = "O checkpoint salvo não contém um Demi-Fiend vivo; o save foi preservado.";
            return false;
        }
        return ensureStarterPixie(error);
    }

    const bool hasLegacyCampaign = !config.values["instances"].toArray().isEmpty() ||
        !config.values["assignedTeams"].toObject().isEmpty() ||
        !config.values["bossWins"].toObject().isEmpty() ||
        !config.values["bossUnlocks"].toArray().isEmpty() ||
        !config.values["commonEnemyUnlocks"].toArray().isEmpty() ||
        config.values["legacyCommonEnemyUnlocks"].toBool() ||
        !config.values["pendingItems"].toObject().isEmpty() ||
        config.values["campaignStage"].toInt() != 0 ||
        config.values["starterPixieGranted"].toBool() ||
        !config.values["checkpointBoss"].toString().isEmpty() ||
        config.values["herobrineSightings"].toInt() != 0;
    if (hasLegacyCampaign) {
        if (error) *error = "Este save não contém snapshot de checkpoint; ele foi preservado sem migração automática.";
        return false;
    }

    if (protagonistInstanceId().isEmpty()) {
        QString checkpointError;
        manager.instances.clear();
        const auto id = summonAtDefaultPosition("DemiFiend", error);
        if (id.isEmpty()) return false;
        if (!ensureStarterPixie(error)) return false;
        return !config.values["checkpoint"].toObject().isEmpty();
    }

    if (!ensureStarterPixie(error)) return false;
    return captureCampaignCheckpoint({}, error);
}

bool Service::save(QString *error) {
    const auto checkpoint = config.values["checkpoint"].toObject();
    if (checkpoint["instances"].toArray().isEmpty()) {
        if (error) *error = "Não existe checkpoint válido para persistir a campanha.";
        return false;
    }
    const auto runtimeValues = config.values;
    config.values["instances"] = checkpoint["instances"];
    for (const auto &key : {"bossWins", "bossUnlocks", "commonEnemyUnlocks", "legacyCommonEnemyUnlocks",
                            "bossStreaks", "herobrineSightings", "starterPixieGranted", "campaignStage"})
        if (checkpoint.contains(QLatin1String(key)))
            config.values[QLatin1String(key)] = checkpoint.value(QLatin1String(key));
    config.values["checkpointBoss"] = checkpoint["boss"].toString();
    config.values["assignedTeams"] = checkpoint["assignedTeams"].toObject();
    bool saved = config.save(error);
    config.values = runtimeValues;
    if (saved)
        dirty = false;
    return saved;
}
bool Service::restoreSnapshots(QString *error) {
    const auto checkpoint = config.values["checkpoint"].toObject();
    if (checkpoint.value("version").toInt() == 2 &&
        !checkpoint["instances"].toArray().isEmpty())
        return restoreCampaignCheckpoint(error);

    const bool hasPreviousCampaign = !checkpoint.isEmpty() ||
        !config.values["instances"].toArray().isEmpty() ||
        !config.values["assignedTeams"].toObject().isEmpty() ||
        !config.values["pendingItems"].toObject().isEmpty() ||
        !config.values["bossWins"].toObject().isEmpty() ||
        !config.values["bossUnlocks"].toArray().isEmpty() ||
        !config.values["commonEnemyUnlocks"].toArray().isEmpty() ||
        config.values["legacyCommonEnemyUnlocks"].toBool() ||
        config.values["campaignStage"].toInt() != 0 ||
        config.values["starterPixieGranted"].toBool() ||
        !config.values["checkpointBoss"].toString().isEmpty() ||
        config.values["herobrineSightings"].toInt() != 0;
    if (hasPreviousCampaign) {
        const QString path = dataPath() + "/config.json";
        QString backupPath;
        if (QFileInfo::exists(path)) {
            const QString stamp = QDateTime::currentDateTimeUtc().toString("yyyyMMdd'T'HHmmsszzz'Z'");
            backupPath = path + ".pre-checkpoint-v2-" + stamp + ".bak";
            if (!QFile::copy(path, backupPath)) {
                if (error) *error = "Não foi possível criar backup do save antigo; ele não foi alterado.";
                return false;
            }
        }
        // A legacy checkpoint lacks enough history to reproduce the newly
        // required snapshot. Start a clean campaign, keeping preferences and
        // the byte-for-byte backup of the old file.
        manager.instances.clear();
        exorcisedPlayerInstances.clear();
        assignedTeams.clear();
        pendingItems.clear();
        itemScales.clear();
        itemEncounterRequested = false;
        fallingItems.clear();
        itemCountdown = 300.;
        config.values["instances"] = QJsonArray{};
        config.values["bossWins"] = QJsonObject{};
        config.values["bossUnlocks"] = QJsonArray{};
        config.values["commonEnemyUnlocks"] = QJsonArray{};
        config.values["legacyCommonEnemyUnlocks"] = false;
        config.values["bossStreaks"] = QJsonObject{};
        config.values["checkpoint"] = QJsonObject{};
        config.values["checkpointBoss"] = QString{};
        config.values["campaignStage"] = 0;
        config.values["starterPixieGranted"] = false;
        config.values["herobrineSightings"] = 0;
        config.values["assignedTeams"] = QJsonObject{};
        config.values["pendingItems"] = QJsonObject{};
        dirty = true;
        const QString notice = backupPath.isEmpty()
            ? QStringLiteral("Save de campanha incompatível detectado; nova campanha limpa iniciada.")
            : QStringLiteral("Save de campanha incompatível arquivado em %1; nova campanha limpa iniciada.").arg(backupPath);
        qWarning().noquote() << notice;
        logEvent(notice);
    }
    return true;
}
} // namespace dsp
