#include "Core.h"
#include "BossAppearancePolicy.h"
#include "SimulationPolicies.h"
#include "VisualSettings.h"
#include "MoveTiming.h"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <QDir>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QUuid>
#include <QRegularExpression>
#include <algorithm>
#include <cmath>
namespace dsp {
static bool fail(QString *e, const QString &m) {
    if (e)
        *e = m;
    return false;
}
static bool jsonIntegerInRange(const QJsonValue &value, int minimum, int maximum) {
    if (!value.isDouble()) return false;
    const double number = value.toDouble();
    return std::isfinite(number) && std::floor(number) == number &&
           number >= minimum && number <= maximum;
}
static bool jsonNumberInRange(const QJsonValue &value, double minimum, double maximum) {
    if (!value.isDouble()) return false;
    const double number = value.toDouble();
    return std::isfinite(number) && number >= minimum && number <= maximum;
}
static bool supportedSkillEffect(const QString &effect) {
    static const QSet<QString> supported{
        "damage", "passive", "status", "stage", "heal", "focus", "magicFocus", "death",
        "cleanse", "barrier", "tetraja", "revive", "clearPositive", "clearNegative",
        "summon", "summonLostSouls", "temporaryResistance", "copySkill", "drainMp",
        "extraTurn", "pressTurn", "berserk", "affinityShift", "flyTransformation", "phaseShift", "replicate"};
    return supported.contains(effect);
}
static bool revivesSpecies(const QJsonObject &skill, const QString &species) {
    const auto allowed = skill["reviveSpecies"].toArray();
    return allowed.isEmpty() || allowed.contains(species);
}
QJsonObject DemonSpecies::json() const {
    QJsonObject a, unlocks;
    for (auto it = unlockLevels.cbegin(); it != unlockLevels.cend(); ++it)
        unlocks.insert(it.key(), it.value());
    for (auto i = affinities.begin(); i != affinities.end(); ++i)
        a[i.key()] = i.value();
    return {{"id", id},
            {"name", name},
            {"description", description},
            {"lore", lore},
            {"portrait", portrait},
            {"spriteActions", spriteActions},
            {"visual", visual},
            {"size", size},
            {"targetHeightPx", targetHeightPx},
            {"renderSize", renderSize},
            {"viewportScale", viewportScale},
            {"moveAnimations", moveAnimations},
            {"model", model},
            {"race", race},
            {"sex", sex},
            {"airborne", airborne},
            {"alignment", alignment},
            {"pitch", pitch},
            {"yaw", yaw},
            {"animations", QJsonArray::fromStringList(animations)},
            {"animationClips", animationClips},
            {"skillAnimations", skillAnimations},
            {"skills", QJsonArray::fromStringList(skills)},
            {"skillDetails", skillDetails},
            {"minLevel", stats.level},
            {"unlockLevels", unlocks},
            {"elementalRules", elementalRules},
            {"affinities", a},
            {"hp", stats.hp},
            {"mp", stats.mp},
            {"attack", stats.attack},
            {"defense", stats.defense},
            {"speed", stats.speed},
            {"strength", stats.attack},
            {"vitality", stats.defense},
            {"agility", stats.speed},
            {"magic", stats.magic},
            {"luck", stats.luck},
            {"level", stats.level}};
}
bool DemonSpecies::skillUnlocked(const QString &name, int level) const {
    return skills.contains(name) && level >= unlockLevels.value(name, stats.level);
}
QStringList DemonSpecies::unlockedSkills(int level) const {
    QStringList result;
    for (const auto &name : skills)
        if (skillUnlocked(name, level))
            result.append(name);
    return result;
}
int DemonSpecies::gainLimit() const {
    return progressionCatalog ? 99 - stats.level : std::min(10, 99 - stats.level);
}
QJsonObject DemonSpecies::gearVisual(int level) const {
    QJsonObject visual;
    const auto next = gearProgression.upperBound(level);
    if (next != gearProgression.cbegin()) {
        const auto stage = std::prev(next).value();
        for (const auto &key : {"visualId", "model", "texture", "skin"})
            if (stage.value(key).isString())
                visual.insert(key, stage.value(key));
    }
    return visual;
}
bool DemonCatalog::load(const QString &file, QString *error) {
    // Production roster: the individual character files are authoritative.
    // demons.json is a historical import manifest, not a fallback roster.
    const bool individual = QFileInfo(file).fileName() == "demons.json";
    bool modern = true;
    QJsonArray definitions;
    if (!individual) {
        QFile f(file);
        if (!f.open(QIODevice::ReadOnly))
            return fail(error, f.errorString());
        QJsonParseError e;
        const auto doc = QJsonDocument::fromJson(f.readAll(), &e);
        modern = doc.isObject();
        const auto root = doc.object();
        if (e.error || (!doc.isArray() && (!modern || !root["demons"].isArray() || root["maxLevel"].toInt() != 99)))
            return fail(error, "Catálogo JSON inválido");
        definitions = modern ? root["demons"].toArray() : doc.array();
    }
    const QDir characterDir(QFileInfo(file).dir().filePath("characters"));
    if (individual) {
        if (characterDir.exists() && !QFileInfo(characterDir.absolutePath()).isReadable())
            return fail(error, "Diretório de personagens ilegível");
        for (const auto &name : characterDir.entryList({"*.json"}, QDir::Files, QDir::Name)) {
            QFile character(characterDir.filePath(name));
            if (!character.open(QIODevice::ReadOnly) || character.size() > 1048576)
                return fail(error, "Arquivo de personagem inválido: " + name);
            QJsonParseError parseError;
            const auto parsed = QJsonDocument::fromJson(character.readAll(), &parseError);
            const auto definition = parsed.object();
            if (parseError.error || !parsed.isObject() || !jsonIntegerInRange(definition.value("version"), 1, 1) ||
                definition["id"].toString() + ".json" != name)
                return fail(error, "Definição de personagem inválida: " + name);
            definitions.append(definition);
        }
    }
    QMap<QString, DemonSpecies> loaded;
    QSet<QString> loadedIds;
    QSet<QString> sourceMarkedIds;
    for (auto v : definitions) {
        auto j = v.toObject();
        DemonSpecies s;
        s.progressionCatalog = modern;
        s.id = j["id"].toString();
        if (j.value("nocturneSource").isObject()) sourceMarkedIds.insert(s.id);
        const auto role = j.value("catalogRole");
        if (!role.isUndefined() && (!role.isString() || role.toString() != "auxiliary"))
            return fail(error, "catalogRole inválido em " + s.id);
        s.combatEligible = role.toString() != "auxiliary";
        s.name = j["name"].toString();
        s.description = j["description"].toString();
        s.lore = j["lore"].toString();
        s.portrait = j["portrait"].toString();
        s.spriteActions = j["spriteActions"].toObject();
        s.visual = j.value("visual").toObject();
        s.moveAnimations = j["moveAnimations"].toObject();
        s.externalInteraction = j["externalInteraction"].toObject();
        s.model = j["model"].toString();
        const auto flight=j.value("airborne");
        if (!flight.isUndefined() && !flight.isBool())
            return fail(error, "airborne inválido em " + s.id + " (esperado true ou false)");
        s.airborne=flight.toBool(false);
        const auto sexValue=j.value("sex");
        if (!sexValue.isUndefined()) {
            auto value=sexValue.toString();
            // Read old files without exposing retired values in the catalog.
            if (value=="sexless" || value=="unspecified") value="object";
            if (!sexValue.isString() ||
                (value!="male" && value!="female" && value!="object"))
                return fail(error, "sex inválido em " + s.id + " (male, female, object)");
            s.sex=value;
        }
        s.race = j["race"].toString();
        s.alignment = j["alignment"].toString();
        s.progressionModel = j["progressionModel"].toString();
        s.clipPath = j["clipPath"].toString();
        s.animationClips = j["animationClips"].toObject();
        s.skillAnimations = j["skillAnimations"].toObject();
        const auto heightValue=j.value("targetHeightPx");
        if (!heightValue.isUndefined() && (!heightValue.isDouble() ||
            heightValue.toDouble()!=heightValue.toInt() || heightValue.toInt()<48 || heightValue.toInt()>260))
            return fail(error, "targetHeightPx inválido em " + s.id + " (inteiro de 48 a 260)");
        s.targetHeightPx=heightValue.toInt(0);
        const auto sizeValue=j.value("size");
        if (!sizeValue.isUndefined() && (!sizeValue.isDouble() ||
            !std::isfinite(sizeValue.toDouble()) || sizeValue.toDouble()<.25 || sizeValue.toDouble()>3.))
            return fail(error, "size inválido em " + s.id + " (esperado 0.25 a 3)");
        s.size=float(sizeValue.toDouble(1.));
        s.renderSize = float(j["renderSize"].toDouble());
        s.viewportScale = std::clamp(float(j["viewportScale"].toDouble(1)), .75F, 4.F);
        s.interaction = j["interaction"].toObject();
        s.skillDetails = j["skillDetails"].toObject();
        if (modern) {
            for (auto it = s.skillDetails.cbegin(); it != s.skillDetails.cend(); ++it) {
                const auto detail = it.value().toObject();
                static const QSet<QString> targets{"enemy", "enemies", "ally", "allies", "self", "random", "lowest"};
                static const QSet<QString> stringFields{
                    "target", "effect", "element", "secondaryElement", "status", "stage", "barrier", "summon",
                    "requiredStatus", "instantDefeatStatus"};
                static const QSet<QString> booleanFields{
                    "physical", "nocturneUnsupported", "provoke", "priorityRevive", "charge", "ignoreEvasion",
                    "ignoreResistance", "sacrifice", "elecChargeBoost", "lightBurn", "physicalResistBoost",
                    "teamIceProtect", "initiativeBonus", "openingFear", "victoryCry", "clear",
                    "deathIgnoresAffinity", "cleansesAll"};
                static const QSet<QString> arrayFields{
                    "statuses", "stages", "immunities", "secondaryStatuses", "reviveSpecies"};
                if (!it.value().isObject() ||
                    (detail.contains("cost") && !jsonIntegerInRange(detail.value("cost"), 0, 100000)) ||
                    (detail.contains("target") &&
                     (!detail.value("target").isString() || !targets.contains(detail.value("target").toString()))) ||
                    (detail.contains("effect") &&
                     (!detail.value("effect").isString() ||
                      !supportedSkillEffect(detail.value("effect").toString()))))
                    return fail(error, "skillDetails inválido em " + s.id + ": " + it.key());
                if (detail["nocturneUnsupported"].toBool() &&
                    detail["effect"].toString("damage") != "passive")
                    return fail(error, "skill marcada nocturneUnsupported deve ser passiva em " +
                                      s.id + ": " + it.key());
                for (const auto &key : stringFields)
                    if (detail.contains(key) && !detail.value(key).isString())
                        return fail(error, "skillDetails string inválida em " + s.id + ": " + it.key() + "/" + key);
                for (const auto &key : booleanFields)
                    if (detail.contains(key) && !detail.value(key).isBool())
                        return fail(error, "skillDetails boolean inválido em " + s.id + ": " + it.key() + "/" + key);
                for (const auto &key : arrayFields) {
                    if (!detail.contains(key)) continue;
                    if (!detail.value(key).isArray())
                        return fail(error, "skillDetails array inválido em " + s.id + ": " + it.key() + "/" + key);
                    for (const auto &value : detail.value(key).toArray())
                        if (!value.isString())
                            return fail(error, "skillDetails array deve conter strings em " + s.id + ": " + it.key() + "/" + key);
                }
                static const QMap<QString, QPair<int, int>> integerRanges{
                    {"chance", {0, 100}}, {"baseAccuracy", {0, 100}}, {"baseCritical", {0, 100}},
                    {"critical", {0, 100}}, {"hpPercent", {0, 100}}, {"deathChance", {0, 100}},
                    {"hpDamagePercent", {0, 100}},
                    {"leaveHp", {0, 100000}},
                    {"bossPhase", {0, 1}},
                    {"halfIcons", {1, 4}}, {"restoreSelfMp", {0, 100000}},
                    {"buffClearChance", {0, 100}}, {"delta", {-4, 4}}, {"hits", {1, 100}},
                    {"maxHits", {1, 100}}, {"duration", {1, 100}}, {"count", {1, 8}}};
                for (auto range = integerRanges.cbegin(); range != integerRanges.cend(); ++range)
                    if (detail.contains(range.key()) &&
                        !jsonIntegerInRange(detail.value(range.key()), range.value().first, range.value().second))
                        return fail(error, "skillDetails campo inválido em " + s.id + ": " + it.key() + "/" + range.key());
                static const QMap<QString, QPair<double, double>> numberRanges{
                    {"power", {0., 100.}}, {"heal", {0., 100.}}, {"mpDrain", {0., 1.}},
                    {"hpDrain", {0., 1.}}, {"reviveRate", {0., 1.}}, {"healOnDefeat", {0., 1.}},
                    {"lifeAid", {0., 1.}}, {"recoil", {0., 1.}}, {"deathBelowRatio", {0., 1.}},
                    {"deathChancePerLevel", {0., 100.}}};
                for (auto range = numberRanges.cbegin(); range != numberRanges.cend(); ++range)
                    if (detail.contains(range.key()) &&
                        !jsonNumberInRange(detail.value(range.key()), range.value().first, range.value().second))
                        return fail(error, "skillDetails campo inválido em " + s.id + ": " + it.key() + "/" + range.key());
            }
        }
        if (modern && !j.value("affinities").isObject())
            return fail(error, "affinities inválido em " + s.id);
        s.elementalRules = j[modern ? "affinities" : "elementalRules"].toObject();
        s.pitch = float(j["pitch"].toDouble());
        s.yaw = float(j["yaw"].toDouble());
        for (auto a : j["animations"].toArray())
            s.animations << a.toString();
        for (const auto &value : j["skills"].toArray()) {
            const auto rule = value.toObject();
            const auto name = modern ? rule["name"].toString() : value.toString();
            if (modern) {
                const int level = rule["unlockLevel"].toInt(-1);
                if (name.isEmpty() || !jsonIntegerInRange(rule.value("unlockLevel"), 1, 99) ||
                    level < 1 || level > 99 || s.unlockLevels.contains(name) ||
                    !s.skillDetails.value(name).isObject())
                    return fail(error, "Skill inválida em " + s.id);
                s.unlockLevels.insert(name, level);
            }
            s.skills.append(name);
        }
        for (const auto &value : j["gearProgression"].toArray()) {
            const auto stage = value.toObject();
            const int level = stage["level"].toInt(-1);
            if (level < 1 || level > 99 || s.gearProgression.contains(level) || !stage["bonus"].isObject())
                return fail(error, "Equipamento inválido em " + s.id);
            s.gearProgression.insert(level, stage);
        }
        const QDir assets(QFileInfo(file).dir().absoluteFilePath(".."));
        const bool sprite = s.model.endsWith(".png", Qt::CaseInsensitive);
        const QDir frames(QFileInfo(assets.filePath(s.model)).absolutePath());
        QFile clipFile(assets.filePath(s.clipPath.isEmpty() ? "animations/clips.json" : s.clipPath));
        const auto clips = !sprite && clipFile.open(QIODevice::ReadOnly)
            ? QJsonDocument::fromJson(clipFile.readAll()).object() : QJsonObject{};
        for (const QString &name : {"walk", "run", "fly", "float", "fall"}) {
            const bool present = sprite ? !frames.entryList({name + "-*.png"}, QDir::Files).isEmpty()
                : !clips.value(name).toObject().value("frames").toArray().isEmpty();
            if (present && !s.animations.contains(name))
                s.animations << name;
        }
        for (auto it = s.spriteActions.begin(); it != s.spriteActions.end(); ++it)
            if (it.value().isArray() && !it.value().toArray().isEmpty() && !s.animations.contains(it.key()))
                s.animations.append(it.key());
        // A declared locomotion animation is sufficient to enable flight,
        // even for a wingless model. Opaque clip names (b00 etc.) require
        // an explicit airborne declaration in the character's JSON.
        if (s.animations.contains("fly") || s.animations.contains("float") ||
            s.animationClips.contains("fly") || s.animationClips.contains("float"))
            s.airborne = true;
        for (const auto &name : s.animations) {
            const double duration = clips.value(name).toObject().value("duration").toDouble();
            if (name != "idle" && std::isfinite(duration) && duration > 0.)
                s.clipDurations.insert(name, duration);
        }
        if (!s.animationClips.isEmpty()) {
            Assimp::Importer animationImporter;
            const auto modelPath = assets.filePath(s.model).toUtf8();
            const aiScene *animationScene = animationImporter.ReadFile(modelPath.constData(), aiProcess_ValidateDataStructure);
            if (!animationScene || !animationScene->mRootNode)
                return fail(error, "Modelo GLB não pôde ser lido para validar animações: " + s.id);
            for (auto it = s.animationClips.begin(); it != s.animationClips.end(); ++it) {
                const QByteArray clipName = it.value().toString().toUtf8();
                const aiAnimation *selected = nullptr;
                for (unsigned int index = 0; index < animationScene->mNumAnimations; ++index)
                    if (animationScene->mAnimations[index] && animationScene->mAnimations[index]->mName == aiString(clipName.constData())) {
                        selected = animationScene->mAnimations[index];
                        break;
                    }
                if (!selected)
                    return fail(error, "Clipe GLB não encontrado em " + s.id + ": " + it.value().toString());
                const double rate = selected->mTicksPerSecond > 0. ? selected->mTicksPerSecond : 25.;
                const double duration = selected->mDuration / rate;
                if (it.key() != "idle" && std::isfinite(duration) && duration > 0.)
                    s.clipDurations.insert(it.key(), importedReactionDuration(s.visual,it.key(),duration));
            }
        }
        auto a = j["affinities"].toObject();
        for (auto it = a.begin(); it != a.end(); ++it)
            s.affinities[it.key()] = it.value().toDouble(1);
        const auto t = j["stats"].toObject();
        s.stats.hp = t["hp"].toInt(100);
        s.stats.mp = t["mp"].toInt(30);
        s.stats.attack = t["strength"].toInt(t["attack"].toInt(18));
        s.stats.defense = t["vitality"].toInt(t["defense"].toInt(10));
        s.stats.speed = t["agility"].toInt(t["speed"].toInt(12));
        s.stats.level = t["level"].toInt(1);
        s.stats.magic = t["magic"].toInt(s.stats.attack);
        s.stats.luck = t["luck"].toInt();
        if (modern) {
            const auto base = j["baseStats"].toObject();
            if (!jsonIntegerInRange(j.value("minLevel"), 1, 99))
                return fail(error, "minLevel inválido em " + s.id + " (inteiro de 1 a 99)");
            for (const auto &key : {"hp", "sp", "str", "mag", "vit", "agi", "luk"}) {
                const QString statKey = QString::fromLatin1(key);
                const bool resource = statKey == "hp" || statKey == "sp";
                const int minimum = statKey == "hp" ? 1 : 0;
                if (!jsonIntegerInRange(base.value(key), resource ? minimum : 1,
                                        resource ? 100000 : 99))
                    return fail(error, "Atributo base inválido em " + s.id);
            }
            s.stats = {base["hp"].toInt(), base["sp"].toInt(), base["str"].toInt(),
                       base["vit"].toInt(), base["agi"].toInt(), j["minLevel"].toInt(),
                       base["mag"].toInt(), base["luk"].toInt()};
            static const QSet<QString> allowedAffinities{
                "normal", "weak", "resist", "null", "repel", "drain"};
            const auto affinityData = j.value("affinities").toObject();
            for (auto it = affinityData.begin(); it != affinityData.end(); ++it)
                if (!it.value().isString() || !allowedAffinities.contains(it.value().toString()))
                    return fail(error, "Afinidade inválida em " + s.id + ": " + it.key());
        }
        if (!s.animationClips.isEmpty()) {
            for (auto it = s.animationClips.begin(); it != s.animationClips.end(); ++it)
                if (!s.animations.contains(it.key()) || !it.value().isString() || it.value().toString().isEmpty())
                    return fail(error, "Mapeamento de animação GLB inválido em " + s.id);
            if (!s.animationClips.contains("idle"))
                return fail(error, "Mapeamento GLB precisa definir idle em " + s.id);
        }
        for (auto it = s.skillAnimations.begin(); it != s.skillAnimations.end(); ++it)
            if (!s.skills.contains(it.key()) || !it.value().isString() ||
                !s.animations.contains(it.value().toString()))
                return fail(error, "Mapeamento de animação de habilidade inválido em " + s.id);
        if (s.id.isEmpty() || s.model.isEmpty() || loadedIds.contains(s.id.toCaseFolded()) ||
            !s.animations.contains("idle") || s.stats.hp <= 0 || s.stats.mp < 0 ||
            s.stats.attack < 1 || s.stats.defense < 0 || s.stats.speed < 1 ||
            s.stats.level < 1 || s.stats.level > 99 || s.stats.magic < 0 || s.stats.luck < 0 ||
            (t.contains("strength") && (s.stats.attack > 99 || s.stats.defense < 1 ||
                s.stats.defense > 99 || s.stats.speed > 99 || s.stats.magic < 1 ||
                s.stats.magic > 99 || s.stats.luck < 1 || s.stats.luck > 99)))
            return fail(error, "Espécie inválida/duplicada");
        loadedIds.insert(s.id.toCaseFolded());
        loaded[s.id] = s;
    }
    if (!individual && loaded.isEmpty())
        return fail(error, "Catálogo de teste/importação vazio");
    QMap<QString, int> loadedStages;
    if (individual) {
        QFile stageFile(QFileInfo(file).dir().filePath("nocturne-encounter-stages.json"));
        if (stageFile.exists()) {
            if (!stageFile.open(QIODevice::ReadOnly) || stageFile.size() > 262144)
                return fail(error, "Arquivo de etapas de encontro inválido");
            QJsonParseError stageError;
            const auto stageDoc = QJsonDocument::fromJson(stageFile.readAll(), &stageError);
            const auto stageRoot = stageDoc.object();
            const auto stageMap = stageRoot.value("speciesStages").toObject();
            if (stageError.error || !stageDoc.isObject() || stageRoot.value("version").toInt() != 1 ||
                stageMap.isEmpty())
                return fail(error, "Mapa de etapas de encontro inválido");
            for (auto it = stageMap.begin(); it != stageMap.end(); ++it) {
                const int stage = it.value().toInt(-1);
                const auto species = loaded.constFind(it.key());
                if (!it.value().isDouble() || stage < 0 || stage > 7 || species == loaded.cend() ||
                    !species->combatEligible || (stage > 0 && it.key() == "DemiFiend"))
                    return fail(error, "Etapa de encontro inválida para " + it.key());
                loadedStages.insert(it.key(), stage);
            }
        }
        QFile profileFile(QFileInfo(file).dir().filePath("crossover-encounter-profiles.json"));
        if (profileFile.exists()) {
            if (!profileFile.open(QIODevice::ReadOnly) || profileFile.size() > 262144)
                return fail(error, "Arquivo de perfis crossover inválido");
            QJsonParseError profileError;
            const auto profileDoc = QJsonDocument::fromJson(profileFile.readAll(), &profileError);
            const auto profileRoot = profileDoc.object();
            const auto bands = profileRoot.value("stageBands").toObject();
            const auto roles = profileRoot.value("excludedRoles").toObject();
            const auto unresolved = profileRoot.value("unresolvedProvenance").toArray();
            if (profileError.error || !profileDoc.isObject() ||
                profileRoot.value("version").toInt() != 1 || bands.isEmpty() || roles.isEmpty())
                return fail(error, "Schema de perfis crossover inválido");
            QSet<QString> classified;
            for (auto it = bands.begin(); it != bands.end(); ++it) {
                bool stageOk = false;
                const int stage = it.key().toInt(&stageOk);
                if (!stageOk || stage < 1 || stage > 7 || !it.value().isArray())
                    return fail(error, "Faixa de etapa crossover inválida");
                for (const auto &value : it.value().toArray()) {
                    const QString id = value.toString();
                    const auto species = loaded.constFind(id);
                    if (!value.isString() || species == loaded.cend() || !species->combatEligible ||
                        sourceMarkedIds.contains(id) || classified.contains(id) || loadedStages.contains(id))
                        return fail(error, "Perfil crossover duplicado ou incompatível: " + id);
                    classified.insert(id);
                    loadedStages.insert(id, stage);
                }
            }
            for (auto it = roles.begin(); it != roles.end(); ++it) {
                if (!it.value().isArray()) return fail(error, "Lista de papel crossover inválida");
                for (const auto &value : it.value().toArray()) {
                    const QString id = value.toString();
                    const auto species = loaded.constFind(id);
                    if (!value.isString() || species == loaded.cend() || !species->combatEligible ||
                        sourceMarkedIds.contains(id) || classified.contains(id))
                        return fail(error, "Papel crossover duplicado ou incompatível: " + id);
                    classified.insert(id);
                }
            }
            for (const auto &value : unresolved) {
                const QString id = value.toString();
                const auto species = loaded.constFind(id);
                if (!value.isString() || species == loaded.cend() || !species->combatEligible ||
                    sourceMarkedIds.contains(id) || classified.contains(id))
                    return fail(error, "Proveniência crossover ambígua inválida: " + id);
                classified.insert(id);
            }
            for (auto it = loaded.cbegin(); it != loaded.cend(); ++it)
                if (it->combatEligible && !sourceMarkedIds.contains(it.key()) && !classified.contains(it.key()))
                    return fail(error, "Perfil sem classificação de campanha: " + it.key());
        }
    }
    entries = loaded;
    encounterStages = loadedStages;
    return true;
}
const DemonSpecies *DemonCatalog::find(const QString &id) const {
    // Explicit IDs take precedence over display names.
    for (auto i = entries.cbegin(); i != entries.cend(); ++i)
        if (i.key().compare(id, Qt::CaseInsensitive) == 0)
            return &i.value();
    for (auto i = entries.cbegin(); i != entries.cend(); ++i)
        if (i->name.compare(id, Qt::CaseInsensitive) == 0)
            return &i.value();
    return nullptr;
}
QJsonArray DemonCatalog::json() const {
    QJsonArray a;
    for (const auto &s : entries)
        if (s.combatEligible) a << s.json();
    return a;
}
bool AnimationController::play(const QString &name, const QStringList &available, bool interrupt,
                               double speed, bool loop, double clipDuration) {
    if (!available.contains(name) || !std::isfinite(speed) || speed <= 0 || speed > 8 ||
        (!interrupt && state_ != "idle" && !finished()))
        return false;
    ++revision_;
    state_ = name;
    time_ = 0;
    speed_ = speed;
    loop_ = name == "idle" || name == "idle_low_hp" || loop;
    duration_ = name == "dance" ? 6. : name == "wave" ? 3. : name == "sit" ? 10. :
                name == "jump" || name == "thumbs" ? 2.5 : name == "victory"    ? 2.4
                : name == "attack" || name == "special_attack" ? 1.2
                : name == "hurt" || name == "critical_hurt" ? .65
                : name == "exorcise" ? 1.6
                                     : 2;
    if (std::isfinite(clipDuration) && clipDuration > 0.)
        duration_ = clipDuration;
    return true;
}
void AnimationController::advance(double dt) {
    if (!std::isfinite(dt) || dt < 0)
        return;
    time_ += dt * speed_;
    if (time_ >= duration_) {
        if (loop_)
            time_ = std::fmod(time_, duration_);
        else if (state_ != "exorcise") {
            state_ = "idle";
            time_ = 0;
            duration_ = 2;
            loop_ = true;
        }
    }
}
double WanderState::speedFor(int agility) {
    const double a = std::clamp(agility, 1, 99);
    return a <= 30 ? 20. + 5.5 * a : 185. + 65. * (a - 30.) / 69.;
}

void WanderState::advance(QPoint &current, const QRect &bounds, bool airborne, bool enabled,
                          bool blocked, double speed, double dt, QRandomGenerator &rng,
                          const std::function<bool(QPoint)> &occupied) {
    if (!bounds.isValid())
        return;
    if (!initialized || current != position.toPoint()) {
        position = current;
        initialized = true;
        if (phase == Walking)
            phase = Resting;
    }
    velocity = {};
    if (blocked) {
        phase = Paused;
        cooldown = 2.;
        remaining = 2.;
        fallSpeed = 0.;
        return;
    }
    if (phase == Paused && cooldown == 2.)
        remaining = 2. + 6. * rng.generateDouble();
    const auto clamped = [&](QPointF p) {
        return QPointF(std::clamp(p.x(), double(bounds.left()), double(bounds.right())),
                       std::clamp(p.y(), double(bounds.top()), double(bounds.bottom())));
    };
    position = clamped(position);
    if (!airborne) destination.setY(bounds.bottom());
    cooldown = std::max(0., cooldown - dt);
    if (!airborne && position.y() < bounds.bottom()) {
        phase = Falling;
        fallSpeed = std::min(650., fallSpeed + 720. * dt);
        position.setY(std::min(double(bounds.bottom()), position.y() + fallSpeed * dt));
        velocity.setY(fallSpeed);
        if (position.y() >= bounds.bottom()) {
            phase = Resting;
            remaining = 2. + 6. * rng.generateDouble();
            fallSpeed = 0;
        }
    } else if (!enabled || cooldown > 0.) {
        phase = Paused;
    } else {
        if (phase == Paused || phase == Falling)
            phase = Resting;
        remaining -= dt;
        if (phase == Resting && remaining <= 0.) {
            remaining = 3. + 7. * rng.generateDouble();
            for (int tries = 0; tries < 12; ++tries) {
                const double dx = (2. * rng.generateDouble() - 1.) * speed * remaining;
                const double dy = airborne ? (2. * rng.generateDouble() - 1.) * speed * remaining : 0.;
                destination = clamped(position + QPointF(dx, dy));
                if (!occupied || !occupied(destination.toPoint())) {
                    phase = Walking;
                    break;
                }
            }
        }
        if (phase == Walking) {
            const auto delta = clamped(destination) - position;
            const double distance = std::hypot(delta.x(), delta.y());
            if (remaining <= 0. || distance <= speed * dt) {
                if (distance <= speed * dt && (!occupied || !occupied(destination.toPoint())))
                    position = clamped(destination);
                phase = Resting;
                remaining = 2. + 6. * rng.generateDouble();
            } else {
                const auto next = position + delta * (speed * dt / distance);
                if (!occupied || !occupied(next.toPoint())) {
                    velocity = delta * (speed / distance);
                    position = next;
                } else {
                    // End a blocked movement rather than retrying the same
                    // direction every frame at an obstacle.
                    phase=Resting;
                    remaining=1.5+2.*rng.generateDouble();
                }
            }
        }
    }
    current = position.toPoint();
}

Stats DemonInstance::effectiveStats(const DemonSpecies &definition) const {
    auto base = definition.stats;
    const int g = std::clamp(levelsGained, 0, definition.gainLimit());
    base.level += g;
    const auto applyPassiveMaxima = [&] {
        if (encounterVitals) {
            base.hp = encounterVitals->first;
            base.mp = encounterVitals->second;
            return;
        }
        base.hp = simulation::passiveMaximum(base.hp,
            definition.skillUnlocked("life bonus", base.level),
            definition.skillUnlocked("life gain", base.level),
            definition.skillUnlocked("life surge", base.level));
        base.mp = simulation::passiveMaximum(base.mp,
            definition.skillUnlocked("mana bonus", base.level),
            definition.skillUnlocked("mana gain", base.level),
            definition.skillUnlocked("mana surge", base.level));
    };
    if(definition.id=="DemiFiend" && definition.progressionModel=="nocturne_protagonist" && definition.stats.level==1) {
        // Fixed balanced allocation: one stat point per gained level, as the
        // DSP has no interactive Magatama/stat allocation screen.
        int *stats[]={&base.attack,&base.defense,&base.magic,&base.speed,&base.luck};
        for(int n=0;n<g;++n) *stats[n%5]=std::min(40,*stats[n%5]+1);
        base.hp=6*(base.level+base.defense);base.mp=3*(base.level+base.magic);
        applyPassiveMaxima();
        return base;
    }
    base.hp += (base.hp * 4LL * g + 50) / 100;
    base.mp += (base.mp * 3LL * g + 50) / 100;
    // The local guide says demons spend one stat point per level, with a
    // preferred stat receiving points more often, but does not give weights.
    // DSP uses a deterministic 8-level wheel: four points favor the highest
    // base stat, one point visits each other stat. This is not original RNG.
    int *primary[] = {&base.attack, &base.magic, &base.defense, &base.speed, &base.luck};
    const int baseValues[] = {definition.stats.attack, definition.stats.magic,
                              definition.stats.defense, definition.stats.speed,
                              definition.stats.luck};
    int favored = 0;
    for (int i = 1; i < 5; ++i)
        if (baseValues[i] > baseValues[favored]) favored = i;
    int wheel[8] = {favored, favored, favored, favored};
    int cursor = 4;
    for (int i = 0; i < 5; ++i)
        if (i != favored) wheel[cursor++] = i;
    for (int i = 0; i < g; ++i) {
        int *stat = primary[wheel[i % 8]];
        if (*stat < 40) ++*stat;
    }
    for (auto it = definition.gearProgression.cbegin();
         it != definition.gearProgression.cend() && it.key() <= base.level; ++it) {
        const auto bonus = it.value()["bonus"].toObject();
        base.hp += bonus["hp"].toInt();
        base.mp += bonus["sp"].toInt();
        base.attack = std::min(99, base.attack + bonus["str"].toInt());
        base.magic = std::min(99, base.magic + bonus["mag"].toInt());
        base.defense = std::min(99, base.defense + bonus["vit"].toInt());
        base.speed = std::min(99, base.speed + bonus["agi"].toInt());
        base.luck = std::min(99, base.luck + bonus["luk"].toInt());
    }
    if (chargedCreeper && definition.id == "Creeper") {
        base.hp *= 2;
        base.mp *= 2;
        base.attack *= 2;
        base.magic *= 2;
        base.defense *= 2;
        base.speed *= 2;
        base.luck *= 2;
    }
    applyPassiveMaxima();
    return base;
}

void DemonInstance::setEncounterVitals(int hp, int mp) {
    encounterVitals = qMakePair(hp, mp);
    stats.hp = hp;
    stats.mp = mp;
}

bool DemonInstance::chargeFromLightning(const DemonSpecies &definition) {
    if (definition.id != "Creeper" || chargedCreeper || removing || stats.hp <= 0)
        return false;
    chargedCreeper = true;
    stats.hp *= 2;
    stats.mp *= 2;
    recalculate(definition);
    return true;
}

bool DemonInstance::recoverOutsideBattle(double dt, bool inBattle, const DemonSpecies &definition) {
    if (inBattle || removing || stats.hp <= 0) {
        recoveryElapsed = 0.;
        return false;
    }
    recoveryElapsed += dt;
    if (recoveryElapsed < 30.)
        return false;
    recoveryElapsed -= 30.;
    const auto caps = effectiveStats(definition);
    const int hp = std::min(caps.hp, stats.hp + 20);
    const int mp = std::min(caps.mp, stats.mp + 20);
    const bool recovered = hp != stats.hp || mp != stats.mp;
    stats.hp = hp;
    stats.mp = mp;
    return recovered;
}

int DemonInstance::maxHp(const DemonSpecies &definition) const { return effectiveStats(definition).hp; }
int DemonInstance::maxMp(const DemonSpecies &definition) const { return effectiveStats(definition).mp; }
int DemonInstance::experienceForNextLevel(const DemonSpecies &definition) const {
    const bool protagonist = definition.id == "DemiFiend" &&
        definition.progressionModel == "nocturne_protagonist";
    return simulation::experienceRequiredForNextLevel(stats.level,
        definition.stats.level, protagonist);
}
void DemonInstance::recalculate(const DemonSpecies &definition) {
    auto updated = effectiveStats(definition);
    updated.hp = std::clamp(stats.hp, 0, updated.hp);
    updated.mp = std::clamp(stats.mp, 0, updated.mp);
    stats = updated;
}
bool DemonInstance::gainLevel(const DemonSpecies &definition) {
    if (!stats.hp || levelsGained >= definition.gainLimit() || stats.level >= 99)
        return false;
    const auto old = effectiveStats(definition);
    ++levelsGained;
    const auto current = effectiveStats(definition);
    stats.hp += current.hp - old.hp;
    stats.mp += current.mp - old.mp;
    recalculate(definition);
    return true;
}
int DemonInstance::gainExperience(const DemonSpecies &definition, int amount) {
    if (amount <= 0 || stats.hp <= 0 || stats.level >= 99 || levelsGained >= definition.gainLimit())
        return 0;
    int gained = 0;
    // Bound corrupt or accidental oversized rewards without risking overflow.
    experience = std::min(100000000, experience + std::min(amount, 100000000));
    while (stats.level < 99 && levelsGained < definition.gainLimit() &&
           experience >= experienceForNextLevel(definition)) {
        experience -= experienceForNextLevel(definition);
        if (!gainLevel(definition))
            break;
        ++gained;
    }
    if (stats.level >= 99 || levelsGained >= definition.gainLimit())
        experience = 0;
    return gained;
}
QJsonObject DemonInstance::json() const {
    return {{"id", id},
            {"species", species},
            {"playerOwned", playerOwned},
            {"x", position.x()},
            {"y", position.y()},
            {"hp", stats.hp},
            {"mp", stats.mp},
            {"attack", stats.attack},
            {"defense", stats.defense},
            {"speed", stats.speed},
            {"strength", stats.attack},
            {"vitality", stats.defense},
            {"agility", stats.speed},
            {"magic", stats.magic},
            {"luck", stats.luck},
            {"level", stats.level},
            {"levelsGained", levelsGained},
            {"experience", std::clamp(experience, 0, 100000000)},
            {"chargedCreeper", chargedCreeper},
            {"animation", animation.state()},
            {"wander", wander}, {"manuallyPlaced", manuallyPlaced}, {"automatic", automatic}, {"tactic", tactic}};
}
ConfigurationManager::ConfigurationManager(QString file) : file_(std::move(file)) {
    values = {{"restore", false},
              {"herobrineSightings", 0}, {"bossUnlocks", QJsonArray{}},
              {"commonEnemyUnlocks", QJsonArray{}}, {"legacyCommonEnemyUnlocks", false},
              {"bossStreaks", QJsonObject{}}, {"bossWins", QJsonObject{}},
              {"checkpoint", QJsonObject{}}, {"checkpointBoss", QString{}},
              {"assignedTeams", QJsonObject{}},
              {"starterPixieGranted", false},
              {"limit", 8},
              {"wander", true}, {"automatic", false},
              {"frequency", 15},
              {"effects", true}, {"desktopScale", 1.0},
              {"allowDesktopActions", true},
              {"interactionLimit", 3},
              {"interactionIntensity", "medium"},
              {"volume", 0},
              {"favorites", QJsonArray{}},
              {"notes", QJsonArray{}},
              {"reminders", QJsonArray{}},
              {"instances", QJsonArray{}},
              {"personality", "playful"},
              {"crash", QJsonObject{}},
              {"shortcuts", QJsonObject{{"normal", "Alt+1"},
                                        {"hit", "Alt+2"},
                                        {"exorcise", "Alt+3"},
                                        {"celebrate", "Alt+4"},
                                        {"command", "Alt+5"},
                                        {"battle", "Alt+6"},
                                        {"move", "Alt+7"}}}};
}
bool ConfigurationManager::load(QString *error) {
    QFile f(file_);
    if (!f.exists())
        return true;
    if (!f.open(QIODevice::ReadOnly))
        return fail(error, f.errorString());
    QJsonParseError e;
    auto doc = QJsonDocument::fromJson(f.readAll(), &e);
    if (e.error || !doc.isObject())
        return fail(error, "Configuração corrompida; arquivo preservado");
    const auto original = values; // Merge using a stable object.
    auto o = doc.object();
    // Saves created before the common-enemy compendium ledger used a level
    // gate after a boss checkpoint. Preserve that access for those saves only.
    if (!o.contains("commonEnemyUnlocks") && !o.value("checkpointBoss").toString().isEmpty())
        o.insert("legacyCommonEnemyUnlocks", true);
    if (!o.contains("allowDesktopActions") && o["creeperMinimize"].isBool())
        o.insert("allowDesktopActions", o.value("creeperMinimize"));
    // value() does not insert a null entry when a partial configuration omits this key.
    if (o.value("interactionLimit").isDouble()) {
        const int limit = o.value("interactionLimit").toInt();
        o["interactionLimit"] = limit > 0 ? std::min(limit, 32) : 3;
    }
    if (o.value("limit").isDouble() && o.value("limit").toDouble() > DemonManager::MaxActive)
        o["limit"] = DemonManager::MaxActive;
    for (auto it = o.begin(); it != o.end(); ++it) {
        if (!values.contains(it.key()))
            continue; // Retired settings are not retained in memory or saved again.
        if (!set(it.key(), it.value(), error)) {
            values = original;
            return false;
        }
    }
    return true;
}
bool ConfigurationManager::save(QString *error) const {
    if (!QDir().mkpath(QFileInfo(file_).absolutePath()))
        return fail(error, "Não foi possível criar diretório de dados");
    QSaveFile f(file_);
    if (!f.open(QIODevice::WriteOnly))
        return fail(error, f.errorString());
    auto b = QJsonDocument(values).toJson();
    if (f.write(b) != b.size() || !f.commit())
        return fail(error, f.errorString());
    return true;
}
bool ConfigurationManager::set(const QString &k, const QJsonValue &v, QString *e) {
    if (!values.contains(k))
        return fail(e, "Configuração desconhecida: " + k);
    if (k == "limit" &&
        (!v.isDouble() || v.toDouble() != v.toInt() || v.toInt() < 1 || v.toInt() > DemonManager::MaxActive))
        return fail(e, "limit: inteiro de 1 a 8");
    if (k == "frequency" && (!v.isDouble() || v.toDouble() < 3 || v.toDouble() > 3600))
        return fail(e, "frequency: 3 a 3600 segundos");
    if (k == "desktopScale" && (!v.isDouble() || !std::isfinite(v.toDouble()) || v.toDouble()<.8 || v.toDouble()>1.2))
        return fail(e, "desktopScale: 0.8 a 1.2");
    if (k == "volume" && (!v.isDouble() || v.toDouble() < 0 || v.toDouble() > 100))
        return fail(e, "volume: 0 a 100");
    if (values[k].type() != v.type())
        return fail(e, "Tipo de configuração inválido: " + k);
    if (k == "personality" && v.toString() != "playful" && v.toString() != "quiet")
        return fail(e, "Personalidade: playful ou quiet");
    if (k == "interactionLimit" && (v.toDouble() != v.toInt() || v.toInt() < 1 || v.toInt() > 32))
        return fail(e, "interactionLimit: inteiro de 1 a 32");
    values[k] = v;
    return true;
}
static QString shortId(const QMap<QString, DemonInstance> &instances) {
    QString id;
    do {
        id = QString::number(QRandomGenerator::global()->bounded(60466176u), 36).rightJustified(5, '0');
    } while (instances.contains(id));
    return id;
}

QString DemonManager::summon(const QString &species, QPoint p, QString *e) {
    const auto *s = catalog.find(species);
    if (!s) {
        fail(e, "Demônio desconhecido: " + species);
        return {};
    }
    if (!s->combatEligible) {
        fail(e, "Este modelo auxiliar não pode ser invocado como personagem");
        return {};
    }
    if (instances.size() >= effectiveLimit()) {
        fail(e, "Limite de demônios atingido");
        return {};
    }
    DemonInstance d;
    if (findSpawnPosition) {
        const auto free = findSpawnPosition(*s, p);
        if (!free) {
            fail(e, "Sem espaço livre na tela para invocar este demônio");
            return {};
        }
        p = *free;
    }
    d.id = shortId(instances);
    d.species = s->id;
    d.stats = d.effectiveStats(*s);
    d.position = p;
    instances[d.id] = d;
    return d.id;
}
bool DemonManager::revive(const QString &id, double hpRate, QString *e) {
    auto it = instances.find(id);
    if (it == instances.end()) return fail(e, "Instância não encontrada");
    if (it->removing) return fail(e, "Instância em exorcismo");
    if (it->stats.hp > 0) return fail(e, "Este demônio ainda está vivo");
    const auto *definition = catalog.find(it->species);
    if (!definition) return fail(e, "Definição do demônio indisponível");
    if (!std::isfinite(hpRate) || hpRate <= 0.) return fail(e, "Taxa de revive inválida");
    const int oldMp = it->stats.mp;
    auto restored = it->effectiveStats(*definition);
    restored.mp = std::clamp(oldMp, 0, restored.mp);
    const double rate = std::clamp(hpRate, 0.01, 1.0);
    restored.hp = std::clamp(int(std::round(double(restored.hp) * rate)), 1, restored.hp);
    it->stats = restored;
    it->revivalPending = true;
    return true;
}
bool DemonManager::play(const QString &id, const QString &a, QString *e) {
    auto it = instances.find(id);
    if (it == instances.end())
        return fail(e, "Instância não encontrada (use list-active)");
    if (it->removing)
        return fail(e, "Instância em exorcismo");
    const auto *species = catalog.find(it->species);
    // Static species still follow the removal lifecycle without a visual effect.
    const auto animations = a == "exorcise" && !species->animations.contains(a)
                                ? QStringList{"exorcise"}
                                : species->animations;
    if (!it->animation.play(a, animations, true, 1., false, species->clipDurations.value(a)))
        return fail(e, "Animação indisponível");
    it->removing = a == "exorcise";
    if (it->removing)
        it->exorciseAfterHurt = false;
    return true;
}
bool DemonManager::playDamage(const QString &id, const QString &animation) {
    auto it = instances.find(id);
    if (it == instances.end() || it->removing)
        return false;
    const auto *definition = catalog.find(it->species);
    if (!definition)
        return false;
    // Even a static species receives the renderer's generic hurt reaction.
    const QString action = animation == "critical_hurt" && definition->animations.contains(animation)
        ? animation : QStringLiteral("hurt");
    double duration = definition->clipDurations.value(action, .65);
    if (definition->model.endsWith(".png", Qt::CaseInsensitive)) {
        // Explicit timed sprite actions use the sum of their frame durations,
        // not the legacy 650ms uniform reaction. Match renderSpritePass.
        const auto frames = definition->spriteActions.value(action).toArray();
        bool timed = false, valid = !frames.isEmpty() && frames.size() <= 256;
        int total = 0;
        for (const auto &frame : frames) {
            timed |= frame.isObject();
            const int ms = frame.toObject().value("duration_ms").toInt(100);
            valid &= ms >= 1 && ms <= 60000;
            total += std::clamp(ms, 1, 60000);
        }
        duration = timed && valid ? total / 1000. : .65;
    }
    duration /= visualPlaybackRate(definition->visual, action);
    if (!it->animation.play(action, {action}, true, 1., false, duration))
        return false;
    it->exorciseAfterHurt = it->stats.hp <= 0;
    return true;
}
void DemonManager::advance(double dt) {
    for (auto it = instances.begin(); it != instances.end();) {
        it->age += dt;
        it->animation.advance(dt);
        if (it->exorciseAfterHurt && it->animation.state() == "idle") {
            it->exorciseAfterHurt = false;
            if (it->stats.hp <= 0)
                play(it.key(), "exorcise");
        }
        if (it->removing && it->animation.finished())
            it = instances.erase(it);
        else
            ++it;
    }
}
QJsonArray DemonManager::json(bool includeDefeated) const {
    QJsonArray a;
    for (const auto &d : instances)
        if (!d.removing && (includeDefeated || d.stats.hp > 0))
            a << d.json();
    return a;
}
bool DemonManager::restore(const QJsonArray &data, QString *e) {
    QMap<QString, DemonInstance> restored, reserved;
    static const QRegularExpression shortFormat("^[0-9a-z]{1,5}$");
    for (const auto &value : data) {
        const auto id = value.toObject()["id"].toString();
        if (shortFormat.match(id).hasMatch())
            reserved.insert(id, {});
    }
    QSet<QString> oldIds;
    for (auto v : data) {
        auto j = v.toObject();
        auto *s = catalog.find(j["species"].toString());
        if (j["species"] == "Zombie" && catalog.find("ZombieSMT"))
            s = catalog.find("ZombieSMT");
        auto id = j["id"].toString();
        const bool shortForm = shortFormat.match(id).hasMatch();
        // Unknown/retired and auxiliary species are obsolete roster entries,
        // not a reason to discard valid members from the rest of an old save.
        if (!s || !s->combatEligible)
            continue;
        if ((!shortForm && QUuid(id).isNull()) || oldIds.contains(id) || restored.size() >= effectiveLimit())
            return fail(e, "Snapshot de instâncias inválido");
        oldIds.insert(id);
        if (!shortForm) {
            id = shortId(reserved);
            reserved.insert(id, {});
        }
        DemonInstance d;
        d.id = id;
        d.species = s->id;
        d.playerOwned = j.value("playerOwned").toBool(true);
        d.position = {std::clamp(j["x"].toInt(), -100000, 100000),
                      std::clamp(j["y"].toInt(), -100000, 100000)};
        d.stats = s->stats;
        const int savedLevel = j["level"].toInt(s->stats.level);
        const bool upgradedSpecies = savedLevel < s->stats.level;
        d.stats.level = s->stats.level;
        d.levelsGained = std::clamp(j["levelsGained"].toInt(), 0, s->gainLimit());
        d.experience = std::clamp(j["experience"].toInt(), 0, 100000000);
        d.chargedCreeper = s->id == "Creeper" && j["chargedCreeper"].toBool();
        const auto caps = d.effectiveStats(*s);
        d.stats.hp = std::clamp(upgradedSpecies ? caps.hp : j["hp"].toInt(caps.hp), 0, caps.hp);
        d.stats.mp = std::clamp(upgradedSpecies ? caps.mp : j["mp"].toInt(caps.mp), 0, caps.mp);
        d.recalculate(*s);
        d.wander = j["wander"].toBool(true);
        d.manuallyPlaced = j["manuallyPlaced"].toBool();
        const auto tactic = j["tactic"].toString();
        if (tactic == "support" || tactic == "attack" || tactic == "manual")
            d.tactic = tactic;
        d.automatic = j["automatic"].toBool();
        restored[id] = d;
    }
    instances = restored;
    return true;
}
void RandomEncounterSchedule::start(qint64 now) {
    due = now + 2 * 60 * 1000LL;
}

bool RandomEncounterSchedule::takeDue(qint64 now, QRandomGenerator &random, bool blocked) {
    if (blocked || now < due)
        return false;
    start(now);
    return random.bounded(10) < 3;
}

void PressTurnSystem::consume(PressOutcome outcome) {
    if (outcome == PressOutcome::EndPhase) {
        full = half = 0;
    } else if ((outcome == PressOutcome::Bonus || (outcome == PressOutcome::Pass && half == 0)) && full > 0) {
        --full;
        ++half;
    } else {
        const int count = outcome == PressOutcome::Penalty ? 2 : 1;
        const int spent = std::min(half, count);
        half -= spent;
        full = std::max(0, full - (count - spent));
    }
}

TeamBattleController::TeamBattleController(DemonManager &m, DemonCatalog &c,
                                           std::function<quint32(quint32)> rng)
    : manager(m), catalog(c), random(std::move(rng)) {
    if (!random)
        random = [](quint32 n) { return QRandomGenerator::global()->bounded(n); };
}

int TeamBattleController::teamOf(const QString &id) const {
    if (teams[0].members.contains(id))
        return 0;
    return teams[1].members.contains(id) ? 1 : -1;
}

QStringList TeamBattleController::living(int team, bool includeMirrors) const {
    QStringList alive;
    for (const auto &id : teams[team].members) {
        if (const auto mirror = mirrorOwners.constFind(id); mirror != mirrorOwners.cend()) {
            const auto owner = manager.instances.constFind(mirror.value());
            if (!includeMirrors || owner == manager.instances.cend() || owner->stats.hp <= 0 || owner->removing)
                continue;
        }
        const auto unit = manager.instances.constFind(id);
        if (unit != manager.instances.cend() && unit->stats.hp > 0 && !unit->removing)
            alive << id;
    }
    return alive;
}

void TeamBattleController::discardMirrors() {
    for (auto it = mirrorOwners.cbegin(); it != mirrorOwners.cend(); ++it) {
        auto unit = manager.instances.find(it.key());
        if (unit != manager.instances.end() && !unit->removing) {
            unit->stats.hp = 0;
            manager.play(it.key(), "exorcise");
        }
    }
}

const DemonSpecies &TeamBattleController::species(const QString &id) const {
    return *catalog.find(manager.instances.constFind(id)->species);
}

int TeamBattleController::hpCost(const QString &id, const QJsonObject &skill) const {
    return simulation::hpSkillCost(manager.instances.value(id).maxHp(species(id)), skill["hpPercent"].toDouble());
}

QJsonObject TeamBattleController::skillFor(const QString &id, const QString &name) const {
    const auto &definition = species(id);
    const int level = manager.instances.constFind(id)->stats.level;
    if (name != "physical" && bossPhases.contains(id)) {
        const auto kit = simulation::bossPhaseKit(definition.id, bossPhases.value(id));
        if (!kit.isEmpty() && !kit.contains(name))
            return {};
    }
    const auto inPhase = [&](const QJsonObject &skill) -> QJsonObject {
        const int requiredBossPhase = skill.value("bossPhase").toInt(-1);
        return requiredBossPhase >= 0 && bossPhases.value(id, 0) != requiredBossPhase
            ? QJsonObject{} : skill;
    };
    const auto appearance = bossSkills.constFind(id);
    if (appearance != bossSkills.cend()) {
        const auto skill = appearance->constFind(name);
        if (skill != appearance->cend())
            return inPhase(*skill);
    }
    const auto copied = copiedSkills.constFind(id);
    if (copied != copiedSkills.cend() && copied->contains(name))
        return inPhase(copied->value(name).toObject());
    if (fixedBossKits.contains(id) && name != "physical")
        return {};
    if (!definition.skillUnlocked(name, level) && name != "physical")
        return {};
    auto skill = definition.skillUnlocked(name, level) ? definition.skillDetails.value(name).toObject() : QJsonObject{};
    const int requiredBossPhase = skill.value("bossPhase").toInt(-1);
    if (requiredBossPhase >= 0 && bossPhases.value(id, 0) != requiredBossPhase)
        return {};
    if (noahElementRestriction && teamOf(id) == 0 &&
        skill.value("effect").toString("damage") == "damage" && !skill.value("physical").toBool()) {
        const QStringList elements{"fire", "ice", "elec", "force"};
        const int elementIndex = elements.indexOf(skill.value("element").toString());
        if (elementIndex >= 0 && elementIndex != noahElementCycle)
            return {};
    }
    if (name == "physical" && definition.progressionCatalog) {
        if (skill.isEmpty())
            skill = {{"physical", true}, {"element", "physical"}, {"power", 1}};
        QString weapon;
        int critical = 0;
        for (auto it = definition.gearProgression.cbegin();
             it != definition.gearProgression.cend() && it.key() <= level; ++it) {
            if (it.value().contains("weapon"))
                weapon = it.value()["weapon"].toString();
            critical += it.value()["bonus"].toObject()["critical"].toInt();
        }
        if (!weapon.isEmpty())
            skill["displayName"] = weapon;
        skill["critical"] = skill["critical"].toInt() + critical;
        if (definition.skillUnlocked("critical hit", level) && !skill.contains("baseCritical"))
            skill["baseCritical"] = definition.skillDetails.value("critical hit").toObject()["baseCritical"];
        if (skill.contains("baseCritical"))
            skill["baseCritical"] = skill["baseCritical"].toInt() + critical;
    }
    if (name == "physical")
        skill["target"] = simulation::basicAttackTargetScope(
            !fixedBossKits.contains(id) && definition.skillUnlocked("attack all", level));
    return skill;
}

QStringList TeamBattleController::battleSkillNames(const QString &id) const {
    QStringList names;
    if (!fixedBossKits.contains(id))
        names = species(id).unlockedSkills(manager.instances.constFind(id)->stats.level);
    names.append(bossSkills.value(id).keys());
    names.append(copiedSkills.value(id).keys());
    names.removeDuplicates();
    return names;
}

QString TeamBattleController::affinity(const QString &id, const QString &element) const {
    if (mirrorOwners.contains(id))
        return QStringLiteral("normal");
    if (element == "elec" && species(id).id == "Creeper")
        return QStringLiteral("drain");
    if (element == "almighty")
        return species(id).elementalRules.value(element).toString("normal");
    const auto &definition = species(id);
    const auto unit = manager.instances.constFind(id);
    const int level = unit == manager.instances.cend() ? 0 : unit->stats.level;
    QStringList passiveNames;
    if (fixedBossKits.contains(id)) {
        const auto kit = bossSkills.value(id);
        for (auto it = kit.cbegin(); it != kit.cend(); ++it)
            if (it.value()["effect"] == "passive")
                passiveNames.append(it.key());
    } else {
        for (const auto &name : definition.unlockedSkills(level))
            if (definition.skillDetails.value(name).toObject()["effect"] == "passive")
                passiveNames.append(name);
    }
    const QString affinityKey = element == "light" || element == "bless" ? QStringLiteral("expel") :
        element == "dark" ? QStringLiteral("death") : element;
    const QString innate = definition.elementalRules.value(element).toString(
        definition.elementalRules.value(affinityKey).toString("normal"));
    const auto bossRule = bossEncounter_ && teamOf(id) == 1 ?
        simulation::bossAppearanceAffinity(definition.id, affinityKey) : std::nullopt;
    const auto rule = bossRule ? *bossRule : simulation::affinityWithPassives(innate, affinityKey, passiveNames);
    static const QStringList noahElements{"fire", "ice", "elec", "force"};
    if (bossEncounter_ && teamOf(id) == 1 && definition.id == "Noah" && affinityShiftDuration.value(id) > 0) {
        const int index = noahElements.indexOf(element);
        if (index >= 0)
            return index == noahElementCycle ? QStringLiteral("normal") : QStringLiteral("resist");
    }
    static const QSet<QString> shiftedElements{"fire", "ice", "elec", "force"};
    if (affinityShiftDuration.value(id) > 0 && shiftedElements.contains(element) && rule == "weak")
        return QStringLiteral("normal");
    const bool protectedElement = (element == "physical" && (physicalResistance.value(id) > 0 ||
                                    skillFor(id, "full diamond set")["physicalResistBoost"].toBool())) ||
                                  (element == "ice" && hasSnowWard(teamOf(id)));
    return protectedElement &&
           (rule == "weak" || rule == "normal") ? QStringLiteral("resist") : rule;
}

bool TeamBattleController::animating(const QString &id) const {
    const auto unit = manager.instances.constFind(id);
    return unit != manager.instances.cend() && unit->animation.state() != "idle";
}

bool TeamBattleController::busy() const {
    return !postBattle.isEmpty() || drawPosition || pending || !target.isEmpty() || !feedback.isEmpty() || waitingEffects || animating(playing) || animating(timedAttacker) ||
           std::any_of(celebrating.cbegin(), celebrating.cend(),
                       [this](const auto &id) { return animating(id); });
}

bool TeamBattleController::start(QStringList a, QStringList b, QString *error, bool protectFromIce,
                                 bool bossEncounter, int bossAppearance) {
    if (active_ || busy())
        return fail(error, "Já existe uma batalha ou apresentação em andamento");
    if (a.isEmpty() || b.isEmpty() || a.size() > 4 || b.size() > (bossEncounter ? 5 : 4) || a.size() + b.size() > DemonManager::MaxActive)
        return fail(error, "Informe de um a quatro demônios por time");
    const auto snowGesture = [](const DemonInstance &unit) {
        const auto &action = unit.animation.state();
        return unit.species == "Snowman" &&
            (action == "wave" || action == "dance" || action == "sit" || action == "jump" || action == "thumbs");
    };
    QSet<QString> used;
    for (const auto &id : a + b) {
        const auto unit = manager.instances.constFind(id);
        if (used.contains(id) || unit == manager.instances.cend() || unit->removing ||
            unit->stats.hp <= 0 || (animating(id) && !snowGesture(*unit)))
            return fail(error, "Combatente repetido, ausente ou indisponível");
        used.insert(id);
    }
    for (const auto &id : used)
        if (snowGesture(manager.instances[id]))
            manager.instances[id].animation.play("idle", {"idle"});
    bossEncounter_ = bossEncounter;
    defeated_.clear();
    endureUsed_.clear();
    bossPhases.clear();
    if (bossEncounter_)
        for (const auto &id : b)
            if (simulation::bossPhaseVitals(species(id).id, 0))
                bossPhases.insert(id, 0);
    noahElementRestriction = bossEncounter_ && std::any_of(b.cbegin(), b.cend(),
        [&](const QString &id) { return species(id).id == QStringLiteral("Noah"); });
    noahElementCycle = 0;
    kagutsuchiCycle = bossEncounter_ && std::any_of(b.cbegin(), b.cend(),
        [&](const QString &id) { return species(id).id == QStringLiteral("Kagutsuchi"); });
    kagutsuchiTick = 0;
    copiedSkills.clear();
    bossSkills.clear();
    mirrorOwners.clear();
    fixedBossKits.clear();
    if (bossEncounter_) {
        QStringList formation;
        for (const auto &id : b)
            formation.append(species(id).id);
        for (const auto &id : b) {
            const auto &definition = species(id);
            const int appearance = simulation::bossAppearanceForFormation(definition.id, formation, bossAppearance);
            auto special = simulation::bossAppearanceSkills(definition.id, appearance);
            const auto kit = simulation::bossAppearanceKit(definition.id, appearance);
            if (!kit.isEmpty()) {
                fixedBossKits.insert(id);
                for (const auto &name : kit) {
                    if (special.contains(name))
                        continue;
                    auto detail = definition.skillDetails.value(name).toObject();
                    if (detail.isEmpty() || detail["nocturneUnsupported"].toBool()) {
                        if (const auto *source = catalog.find(simulation::standardBossSkillSource(name)))
                            detail = source->skillDetails.value(name).toObject();
                    }
                    if (!detail.isEmpty() && !detail["nocturneUnsupported"].toBool())
                        special.insert(name, detail);
                }
                for (auto it = special.begin(); it != special.end();) {
                    if (kit.contains(it.key()))
                        ++it;
                    else
                        it = special.erase(it);
                }
            }
            if (!special.isEmpty())
                bossSkills.insert(id, std::move(special));
        }
    }
    const auto agility = [&](const QString &id) {
        return manager.instances.constFind(id)->stats.speed +
            skillFor(id, "silent stalk")["ambushBonus"].toInt();
    };
    const auto hasPriority = [&](const QString &id) {
        const auto &definition = species(id);
        const auto available = definition.unlockedSkills(manager.instances.constFind(id)->stats.level);
        return std::any_of(available.cbegin(), available.cend(), [&](const auto &name) {
            return skillFor(id, name)["priority"].toBool();
        });
    };
    const auto sort = [&](QStringList &list) {
        std::stable_sort(list.begin(), list.end(),
                         [&](const auto &x, const auto &y) {
            if (hasPriority(x) != hasPriority(y))
                return hasPriority(x);
            return agility(x) > agility(y);
        });
    };
    const auto total = [&](const QStringList &list) {
        int sum = 0;
        for (const auto &id : list)
            sum += agility(id);
        return sum;
    };
    side = total(b) > total(a) ? 1 : 0;
    sort(a);
    sort(b);
    teams = {};
    teams[0].members = std::move(a);
    teams[1].members = std::move(b);
    if (bossEncounter_)
        for (const auto &id : teams[1].members)
            if (const auto vitals = simulation::bossPhaseVitals(species(id).id, 0))
                manager.instances[id].setEncounterVitals(vitals->hp, vitals->mp);
    reports.clear();
    lastPositions.clear();
    conditions.clear();
    lightWard.clear();
    for (int i = 0; i < 2; ++i) {
        for (const auto &id : teams[i].members) {
            if (!skillFor(id, "herobrine presence")["openingFear"].toBool())
                continue;
            for (const auto &foe : teams[1 - i].members)
                if (affinity(foe, "mind") != "null" && affinity(foe, "fear") != "null")
                    conditions[foe] = {"fear", 1, id};
        }
    }
    focused.clear();
    charging.clear();
    physicalResistance.clear();
    affinityShiftDuration.clear();
    flyFormTurns.clear();
    for (int team : {0, 1})
        snowWard[team] = protectFromIce && std::any_of(teams[team].members.cbegin(), teams[team].members.cend(),
            [&](const QString &id) { return manager.instances.constFind(id)->species == "Snowman" &&
                (!species(id).progressionCatalog || skillFor(id, "manto de neve")["teamIceProtect"].toBool()); });
    temporaryMagicBarrier.clear();
    personalEvasion.clear();
    personalDefense.clear(); /* DSP_ITEMS_UPDATE_V1 */
    extraTurnPhase.clear();
    repeatActor = false;
    magicFocused.clear();
    celebrating.clear();
    target.clear();
    playing.clear();
    result_.clear();
    turn_ = phase_ = 0;
    active_ = true;
    ++encounterSerial_;
    icons.begin(simulation::pressTurnIconsForTeam(
        int(teams[side].members.size()), bossEncounter_, side == 1));
    prepareNext();
    traceBattle(bossEncounter_ ? QStringLiteral("START boss") : QStringLiteral("START ordinary"));
    return true;
}

void TeamBattleController::traceBattle(const QString &event) const {
    if (qEnvironmentVariableIntValue("DSP_TRACE_BATTLES") != 1) return;
    qInfo().noquote() << QString("BATTLE %1 phase=%2 turn=%3 side=%4 press=%5+%6 %7")
        .arg(encounterSerial_).arg(phase_).arg(turn_).arg(side == 0 ? "A" : "B")
        .arg(icons.full).arg(icons.half).arg(event);
    for (int team = 0; team < 2; ++team) {
        QStringList units;
        for (const auto &id : teams[team].members) {
            const auto unit = manager.instances.constFind(id);
            const auto fallen = teams[team].fallen.constFind(id);
            const auto *entry = unit != manager.instances.cend() ? &unit.value() :
                fallen != teams[team].fallen.cend() ? &fallen.value() : nullptr;
            if (!entry) {
                units.append(id + ":removed");
                continue;
            }
            const auto stats = deferredDamage.contains(id) ? deferredDamage.value(id).stats : entry->stats;
            const auto condition = conditions.value(id);
            units.append(QString("%1[%2] Lv%3 HP=%4 SP=%5 XP=%6 status=%7:%8%9")
                .arg(entry->species, id).arg(stats.level).arg(stats.hp).arg(stats.mp)
                .arg(entry->experience).arg(condition.name.isEmpty() ? QStringLiteral("none") : condition.name)
                .arg(condition.turns).arg(defeated_.contains(id) ? QStringLiteral(" KO") : QString{}));
        }
        QStringList stages;
        for (auto it = teams[team].stages.cbegin(); it != teams[team].stages.cend(); ++it)
            stages.append(it.key() + "=" + QString::number(it.value()));
        qInfo().noquote() << QString("  team=%1 %2 stages=[%3]")
            .arg(team == 0 ? "A" : "B").arg(units.join(" | "), stages.join(","));
    }
}

void TeamBattleController::prepareNext() {
    if (std::exchange(repeatActor, false) && living(side, false).contains(actor))
        return;
    if (icons.empty()) {
        const int completedSide = side;
        side = 1 - side;
        if (noahElementRestriction && completedSide == 0)
            noahElementCycle = (noahElementCycle + 1) % 4;
        if (kagutsuchiCycle && completedSide == 0)
            kagutsuchiTick = (kagutsuchiTick + 1) % 16;
        ++phase_;
        teams[side].cursor = 0;
        icons.begin(simulation::pressTurnIconsForTeam(
            int(living(side, false).size()), bossEncounter_, side == 1));
    }
    auto &team = teams[side];
    const auto alive = living(side, false);
    if (alive.isEmpty()) {
        actor.clear();
        return;
    }
    do {
        actor = team.members[team.cursor];
        team.cursor = (team.cursor + 1) % team.members.size();
    } while (!alive.contains(actor));
}

QString TeamBattleController::opponent(const QString &id) const {
    const int owner = teamOf(id);
    if (!active_ || owner < 0)
        return {};
    if (id == actor && !target.isEmpty() && target != id)
        return target;
    return living(1 - owner).value(0);
}

void TeamBattleController::cancel() {
    pending.reset();
    pendingEffectTime.reset();
    timedAttacker.clear();
    // A resolved turn is not rolled back on cancellation. In particular,
    // never leave a defeated unit with zero HP but no removal lifecycle.
    const auto remaining = deferredDamage.keys();
    for (const auto &id : remaining)
        applyDeferredDamage(id);
    for (const auto &impact : feedback)
        if (manager.instances.contains(impact.target) && manager.instances.value(impact.target).stats.hp <= 0)
            manager.playDamage(impact.target, impact.animation);
    waitingEffects = false;
    feedback.clear();
    playing.clear();
    icons.begin(0);
    flyFormTurns.clear();
    discardMirrors();
    active_ = false;
    actor.clear();
    target.clear();
    result_ = "Interrompida";
    traceBattle("END " + result_);
}

bool TeamBattleController::canTargetStatus(const QString &id, const QJsonObject &skill) const {
    if (skill["status"] == "infection") {
        const auto race = species(id).race;
        if (race != "Humano" && race != "Humano (Marine)" && race != "Humano (Pixel)" &&
            race != "Human" && race != "NPC" && species(id).id != "Steve")
            return false;
    }
    const auto current = conditions.value(id).name;
    if (current == "absence")
        return false;
    if (current != "charm" && current != "poison" && current != "panic" && current != "sleep")
        return true;
    return skill["status"] != current && !skill["statuses"].toArray().contains(current);
}

bool TeamBattleController::canTakeFlyForm(const QString &id) const {
    const auto *form = catalog.find("ProtagonistMosca");
    return form && !form->combatEligible && manager.instances.contains(id) && species(id).id == "DemiFiend";
}

int weightedChoiceIndex(const QVector<int> &weights, quint32 roll) {
    qint64 total = 0;
    for (const int weight : weights)
        total += std::max(0, weight);
    if (total <= 0)
        return -1;
    qint64 selected = qint64(roll) % total;
    for (qsizetype index = 0; index < weights.size(); ++index) {
        selected -= std::max(0, weights[index]);
        if (selected < 0)
            return int(index);
    }
    return -1;
}

CombatChoice CombatAI::choose(const TeamBattleController &battle, const QString &actor) const {
    const int side = battle.teamOf(actor);
    if (side < 0 || side > 1 || !battle.manager.instances.contains(actor))
        return {"pass", actor};
    const auto &own = battle.teams[side];
    const auto &enemy = battle.teams[1 - side];
    const auto allies = battle.living(side, false), foes = battle.living(1 - side);
    const auto &definition = battle.species(actor);
    const auto &unit = *battle.manager.instances.constFind(actor);
    const auto &stats = unit.stats;
    const bool guideBoss = battle.bossEncounter_ && side == 1 &&
        (battle.bossSkills.contains(actor) || battle.bossPhases.contains(actor) ||
         simulation::bossAppearanceVitals(definition.id, 0).has_value());
    const QString signature = battle.bossEncounter_ && side == 1 ?
        simulation::crossoverBossSignature(definition.id) : QString{};
    const bool attackOnly = unit.tactic == "attack" && !guideBoss && signature.isEmpty();
    if (!attackOnly && !own.fallen.isEmpty() && battle.manager.instances.size() < battle.manager.effectiveLimit() &&
        battle.conditions.value(actor).name != "mute") {
        for (const auto &name : battle.battleSkillNames(actor)) {
            const auto skill = battle.skillFor(actor, name);
            if (skill["effect"] != "revive" || !skill["priorityRevive"].toBool() ||
                stats.mp < skill["cost"].toInt() || stats.hp <= battle.hpCost(actor, skill))
                continue;
            for (const auto &id : own.members) {
                const auto fallen = own.fallen.constFind(id);
                if (fallen != own.fallen.cend() && revivesSpecies(skill, fallen->species))
                    return {name, id};
            }
        }
    }
    const auto assess = [&](const QString &id, const QJsonObject &skill) {
        const auto &opponent = battle.manager.instances.constFind(id)->stats;
        const auto element = skill["element"].toString("physical");
        const auto known = own.known.value(id).value(element,
                                   element == "almighty" ? "normal" : "unknown");
        if (known == "drain" || known == "repel" || known == "null")
            return -200.;
        if (skill["effect"].toString() == "death") {
            const auto requiredStatus = skill["requiredStatus"].toString();
            if (!requiredStatus.isEmpty())
                return battle.conditions.value(id).name == requiredStatus ? 90. : -100.;
            if (skill["conditional"].toBool())
                return battle.conditions.value(id).name.isEmpty() ? -100. : 90.;
            return 28. + opponent.hp / 28.;
        }
        const auto instantDefeatStatus = skill["instantDefeatStatus"].toString();
        if (!instantDefeatStatus.isEmpty() && battle.conditions.value(id).name == instantDefeatStatus)
            return 90.;
        if (skill["effect"].toString() == "status")
            return battle.conditions.contains(id) ? -25. :
                   (own.known.value(id).value("ailments") == "null" ? -100. : 19.);
        const bool phys = skill["physical"].toBool();
        const double power = (phys ? stats.attack : stats.magic) * skill["power"].toDouble(1);
        const double conventionalDamage = std::max(1., 4. * power - (phys ? opponent.defense : opponent.magic)) *
                              (known == "weak" ? 1.5 : known == "resist" ? .5 : 1.);
        const double damage = skill.contains("leaveHp") ?
            simulation::damageToLeaveHp(opponent.hp, skill["leaveHp"].toInt()) :
            skill.contains("hpDamagePercent") ?
                simulation::currentHpPercentageDamage(opponent.hp, skill["hpDamagePercent"].toInt()) :
                conventionalDamage;
        return 30. * std::min(damage, double(opponent.hp)) / battle.manager.instances.value(id).maxHp(battle.species(id)) +
               (damage >= opponent.hp ? 29. : 0.) + (known == "weak" ? 42. : 0.) +
               (known == "unknown" ? 9. : 0.) +
               (phys && battle.focused.contains(actor) ? 16. : 0.);
    };
    const auto stageValue = [](const QMap<QString,int> &stages) {
        int count = 0;
        for (auto value : stages) count += std::max(0, value);
        return count;
    };
    double best = -1e9;
    CombatChoice action{"pass", actor};
    QVector<CombatChoice> weightedActions;
    QVector<int> candidateWeights;
    auto available = battle.battleSkillNames(actor);
    if (battle.fixedBossKits.contains(actor) ||
        (definition.progressionCatalog && !definition.skills.contains("physical")))
        available.append("physical");
    for (const auto &name : available) {
        const auto skill = battle.skillFor(actor, name);
        if (skill.isEmpty())
            continue;
        const auto effect = skill["effect"].toString("damage");
        const auto scope = skill["target"].toString("enemy");
        const int cost = skill["cost"].toInt(), hp = battle.hpCost(actor, skill);
        if (attackOnly && effect != "damage" && effect != "death")
            continue;
        if ((skill["sacrifice"].toBool() && allies.size() == 1) || effect == "passive" || (battle.conditions.value(actor).name == "mute" && cost > 0) || cost > stats.mp || hp >= stats.hp)
            continue;
        auto candidates = effect == "revive" ? own.fallen.keys() : scope == "self" ? QStringList{actor} :
                          scope == "allies" || scope == "ally" ? allies : foes;
        if (scope == "lowest") {
            candidates = battle.living(0) + battle.living(1);
            if (effect == "death") candidates.removeAll(actor);
            QVector<QPair<int, int>> ratios;
            for (const auto &id : candidates)
                ratios.append({battle.manager.instances.value(id).stats.hp,
                               battle.manager.instances.value(id).maxHp(battle.species(id))});
            const int index = simulation::lowestHpRatioIndex(ratios);
            candidates = index >= 0 ? QStringList{candidates[index]} : QStringList{};
        }
        for (const auto &id : candidates) {
            if (effect == "status" && !battle.canTargetStatus(id, skill))
                continue;
            if (effect == "revive" && !revivesSpecies(skill, own.fallen.constFind(id)->species))
                continue;
            if (effect == "flyTransformation" && !battle.canTakeFlyForm(id))
                continue;
            double score = -100.;
            if (effect == "heal") {
                const auto benefit = [&](const QString &who) {
                    const double fraction = double(battle.manager.instances.constFind(who)->stats.hp) /
                                            battle.manager.instances.value(who).maxHp(battle.species(who));
                    if (guideBoss && definition.id == "Clotho" && allies.size() > 1 && fraction < .8)
                        return 50. + 75. * (1. - fraction);
                    return fraction < .45 ? 40. + 75. * (1. - fraction) : -30.;
                };
                score = benefit(id);
                if (scope == "allies")
                    for (const auto &ally : allies)
                        if (ally != id)
                            score += std::max(0., benefit(ally)) * .65;
                if (skill["restoreMp"].toDouble() > 0 &&
                    stats.mp * 4 < battle.manager.instances.value(actor).maxMp(definition))
                    score = std::max(score, 30.);
            } else if (effect == "temporaryResistance") {
                score = battle.physicalResistance.value(actor) > 0 ? -100. : 26.;
            } else if (effect == "affinityShift") {
                static const QStringList elements{"fire", "ice", "elec", "force"};
                score = -100.;
                if (guideBoss && definition.id == "Noah" && battle.affinityShiftDuration.value(actor) == 0)
                    score = 38.;
                for (const auto &ally : allies)
                    for (const auto &element : elements)
                        if (battle.affinity(ally, element) == "weak") score = std::max(score, 28.);
            } else if (effect == "flyTransformation") {
                const auto known = own.known.value(id).value("curse_status");
                score = battle.flyFormTurns.contains(id) || known == "null" || known == "repel" || known == "drain"
                    ? -100. : 32.;
            } else if (effect == "copySkill") {
                score = battle.copiedSkills.contains(actor) ? -100. : 32.;
            } else if (effect == "extraTurn") {
                score = battle.extraTurnPhase.value(actor, -1) == battle.phase_ ? -100. : 33.;
            } else if (effect == "phaseShift") {
                score = definition.id == "Kagutsuchi" && battle.kagutsuchiCycle &&
                    battle.kagutsuchiTick < 8 ? 32. : -100.;
            } else if (effect == "pressTurn") {
                score = battle.icons.half < skill["halfIcons"].toInt(1) ? 45. : -100.;
            } else if (effect == "drainMp") {
                score = stats.mp < battle.manager.instances.value(actor).maxMp(definition) / 2 &&
                        battle.manager.instances.value(id).stats.mp > 0 ? 38. : -100.;
            } else if (effect == "cleanse") {
                score = skill["statuses"].toArray().contains(battle.conditions.value(id).name) ? 85. : -100.;
            } else if (effect == "barrier") {
                const auto &guarded = skill["barrier"] == "physical" ? own.physicalBarrier : own.magicBarrier;
                score = scope == "self" && battle.temporaryMagicBarrier.contains(actor) ? -100. : guarded.isEmpty() ? 26. : -100.;
            } else if (effect == "clearPositive" || effect == "clearNegative") {
                const bool positive = effect == "clearPositive";
                const int count = stageValue(positive ? enemy.positiveStages : own.negativeStages);
                if (count > 0)
                    score = 20. + 11. * count;
            } else if (effect == "stage") {
                const int delta = skill["delta"].toInt();
                const auto &targetTeam = delta > 0 ? own : enemy;
                const int current = scope == "self" && skill["stage"] == "evasion"
                    ? battle.personalEvasion.value(actor)
                    : (delta > 0 ? targetTeam.positiveStages : targetTeam.negativeStages)
                          .value(skill["stage"].toString());
                score = std::abs(current) < 4 || current * delta < 0 ? 20. - 5. * std::abs(current) : -80.;
                if (skill["provoke"].toBool())
                    score -= 5.;
                const int restored = std::min(skill["restoreSelfMp"].toInt(),
                    battle.manager.instances.value(actor).maxMp(definition) - stats.mp);
                score += .5 * std::max(0, restored);
            } else if (effect == "focus" || effect == "magicFocus") {
                const auto &charged = effect == "focus" ? battle.focused : battle.magicFocused;
                score = charged.contains(actor) ? -80. : 20.;
            } else if (effect == "berserk") {
                score = battle.conditions.value(actor).name.isEmpty() ? 33. : -100.;
            } else if (effect == "summonLostSouls" || effect == "summon") {
                score = own.members.size() < 4 && battle.manager.instances.size() < battle.manager.effectiveLimit() ? 60. : -100.;
            } else if (effect == "replicate") {
                const int mirrors = int(battle.living(side).size() - allies.size());
                score = guideBoss && mirrors < 2 && battle.manager.instances.size() < battle.manager.effectiveLimit()
                    ? 45. : -100.;
            } else if (effect == "revive") {
                score = battle.manager.instances.size() < battle.manager.effectiveLimit() ? 90. : -100.;
            } else {
                score = assess(id, skill);
                if (scope == "enemies" || scope == "random") {
                    for (const auto &foe : foes) {
                        if (foe == id || (effect == "status" && !battle.canTargetStatus(foe, skill)))
                            continue;
                        const double other = assess(foe, skill);
                        score += other < 0 ? other : other * .55;
                    }
                } else if (skill["hits"].toInt(1) > 1) {
                    score += 6.;
                }
            }
            if (unit.tactic == "support" && score > 0 &&
                (effect == "heal" || effect == "cleanse" || effect == "barrier" ||
                 effect == "stage" || effect == "revive" || effect == "affinityShift"))
                score += 45.;
            if (guideBoss && definition.id == "Lachesis" && score > 0 &&
                (effect == "stage" || effect == "barrier"))
                score += 35.;
            if (guideBoss && name == "red capote" && battle.personalEvasion.value(actor) == 0)
                return {name, id};
            if (guideBoss && effect == "summon" && skill["encounterOpening"].toBool() && score > 0. &&
                own.members.size() == 1)
                return {name, id};
            if (guideBoss && battle.kagutsuchiPhase() == 8 &&
                (name == "vast light" || name == "infinite light") && score > 0.)
                score += 28.;
            if (name == signature && score > 0.) {
                if (battle.turn_ == 0)
                    return {name, id};
                score += 18.;
            }
            score -= .11 * cost + 35. * hp / std::max(1, stats.hp);
            if (score > best) {
                best = score;
                action = {name, id};
            }
            if (score > -30.) {
                weightedActions.append({name, id});
                const double boundedWeight = std::clamp(score + 31., 1., 100000.);
                candidateWeights.append(int(std::lround(boundedWeight)));
            }
        }
    }
    if (!attackOnly && allies.size() > 1 && best < 24.) {
        QString next;
        for (qsizetype i = 0; i < own.members.size(); ++i) {
            const auto &id = own.members[(own.cursor + i) % own.members.size()];
            if (allies.contains(id)) {
                next = id;
                break;
            }
        }
        if (!next.isEmpty() && next != actor) {
            for (const auto &name : battle.battleSkillNames(next)) {
                const auto skill = battle.skillFor(next, name);
                const auto &nextStats = battle.manager.instances.constFind(next)->stats;
                if (skill["effect"].toString("damage") != "damage" ||
                    skill["cost"].toInt() > nextStats.mp || battle.hpCost(next, skill) >= nextStats.hp)
                    continue;
                const QString element = skill["element"].toString();
                const QString scope = skill["target"].toString();
                if ((scope == "enemies" || scope == "random") &&
                    std::any_of(foes.cbegin(), foes.cend(), [&](const auto &id) {
                        const QString rule = own.known.value(id).value(element);
                        return rule == "drain" || rule == "repel" || rule == "null";
                    }))
                    continue;
                for (const auto &id : foes)
                    if (own.known.value(id).value(element) == "weak")
                        return {"pass", actor};
            }
        }
    }
    if (best < -30. || weightedActions.isEmpty())
        return {"pass", actor};
    qint64 total = 0;
    for (const int weight : candidateWeights)
        total += weight;
    const quint32 bound = quint32(std::clamp<qint64>(total, 1, std::numeric_limits<quint32>::max()));
    const int index = weightedChoiceIndex(candidateWeights, battle.random(bound));
    return index >= 0 ? weightedActions[index] : action;
}

bool TeamBattleController::awaitingManual() const {
    const auto unit = manager.instances.constFind(actor);
    const auto state = conditions.value(actor).name;
    return active_ && !busy() && unit != manager.instances.cend() && unit->stats.hp > 0 &&
           unit->tactic == "manual" && !charging.contains(actor) &&
           (state.isEmpty() || state == "poison" || state == "burn" || state == "curse" ||
            state == "mute" || state == "blind" || state == "stun" || state == "fear");
}

QMap<QString, QStringList> TeamBattleController::manualMoves() const {
    QMap<QString, QStringList> choices;
    if (!awaitingManual())
        return choices;
    choices["pass"] = {actor};
    if (fixedBossKits.contains(actor) || !species(actor).skills.contains("physical") ||
        species(actor).skillUnlocked("physical", manager.instances.constFind(actor)->stats.level))
        choices["physical"] = living(1 - side);
    const auto &stats = manager.instances.constFind(actor)->stats;
    for (const auto &name : battleSkillNames(actor)) {
        const auto skill = skillFor(actor, name);
        if (skill.isEmpty())
            continue;
        const auto effect = skill["effect"].toString("damage");
        const auto scope = skill["target"].toString("enemy");
        const int cost = skill["cost"].toInt();
        if (effect == "phaseShift" && (!kagutsuchiCycle || species(actor).id != "Kagutsuchi"))
            continue;
        if (effect == "passive" || cost > stats.mp || hpCost(actor, skill) >= stats.hp ||
            (cost > 0 && conditions.value(actor).name == "mute"))
            continue;
        auto targets = effect == "revive" ? teams[side].fallen.keys() :
            scope == "self" ? QStringList{actor} :
            scope == "ally" || scope == "allies" ? living(side) : living(1 - side);
        if (scope == "lowest") {
            auto candidates = living(0) + living(1);
            if (effect == "death") candidates.removeAll(actor);
            QVector<QPair<int, int>> ratios;
            for (const auto &id : candidates)
                ratios.append({manager.instances.value(id).stats.hp,
                               manager.instances.value(id).maxHp(species(id))});
            const int index = simulation::lowestHpRatioIndex(ratios);
            targets = index >= 0 ? QStringList{candidates[index]} : QStringList{};
        }
        if (effect == "status")
            targets.removeIf([&](const auto &id) { return !canTargetStatus(id, skill); });
        if (effect == "revive")
            targets.removeIf([&](const auto &id) { return !revivesSpecies(skill, teams[side].fallen.constFind(id)->species); });
        if (effect == "flyTransformation")
            targets.removeIf([&](const auto &id) { return !canTakeFlyForm(id); });
        if (!targets.isEmpty())
            choices[name] = targets;
    }
    return choices;
}

BattleEvent TeamBattleController::step(std::optional<CombatChoice> manual) {
    if (!active_ || busy())
        return {};
    if (living(0).isEmpty() || living(1).isEmpty()) {
        finish();
        return {};
    }
    if (!living(side).contains(actor))
        prepareNext();
    if (awaitingManual()) {
        if (!manual || !manualMoves().value(manual->skill).contains(manual->target))
            return {};
    } else if (manual) {
        return {};
    }
    CombatChoice choice = manual ? *manual : ai.choose(*this, actor);
    if (!manual && (turn_ == 0 || teams[side].cursor == 1 || teams[side].members.size() == 1) &&
        skillFor(actor, "ataque rápido")["priority"].toBool())
        choice = {"ataque rápido", living(1 - side).value(0)};
    const auto condition = conditions.value(actor).name;
    if (condition == "shock" || condition == "freeze" || condition == "sleep" || condition == "bind" ||
        condition == "stone" || condition == "absence") {
        choice = {"lost", actor};
    } else if (condition == "berserk") {
        const auto foes = living(1 - side);
        choice = {"physical", foes[random(quint32(foes.size()))]};
    } else if (condition == "panic" || condition == "charm") {
        auto targets = condition == "charm" ? living(side) : living(side) + living(1 - side);
        targets.removeAll(actor);
        if (!targets.isEmpty())
            choice = {"physical", targets[random(quint32(targets.size()))]};
        else if (condition == "charm")
            choice = {"lost", actor};
    }
    if (condition == "charm") {
        const auto source = conditions.value(actor).source;
        if (living(1 - side).contains(source)) {
            const auto &recipient = manager.instances[source];
            const auto &caster = manager.instances[actor];
            if (recipient.stats.hp < recipient.maxHp(species(source))) {
                int bestCost = std::numeric_limits<int>::max();
                for (const auto &name : battleSkillNames(actor)) {
                    const auto skill = skillFor(actor, name);
                    const int cost = skill["cost"].toInt();
                    if (skill["effect"] == "heal" && skill["target"] != "self" &&
                        cost <= caster.stats.mp && cost < bestCost && hpCost(actor, skill) < caster.stats.hp) {
                        choice = {name, source};
                        bestCost = cost;
                    }
                }
            }
        }
    }
    if (!manual && choice.skill != "lost" && species(actor).skills.isEmpty() && condition != "charm")
        choice = {"pass", actor};
    if (charging.contains(actor) && condition.isEmpty() &&
        manager.instances.value(actor).stats.mp >= skillFor(actor, charging.value(actor).skill)["cost"].toInt()) {
        choice = charging.value(actor);
        if (!living(1 - side).contains(choice.target))
            choice.target = living(1 - side).value(0);
    }
    target = choice.target;
    const auto &definition = species(actor);
    const auto selectedSkill = skillFor(actor, choice.skill);
    const bool physicalAttack = selectedSkill["physical"].toBool() ||
                                selectedSkill["element"].toString() == "physical";
    const QString animationSkill = selectedSkill["animationSkill"].toString(choice.skill);
    const QString configuredAction = definition.skillAnimations.value(animationSkill).toString();
    const QString attackAction = !configuredAction.isEmpty() ? configuredAction :
        !physicalAttack && definition.animationClips.contains("special_attack")
            ? QStringLiteral("special_attack") : QStringLiteral("attack");
    if (choice.skill != "pass" && choice.skill != "lost" && manager.play(actor, attackAction))
        playing = actor;
    pendingEffectTime.reset();
    timedAttacker.clear();
    if (playing == actor && choice.skill != "pass" && choice.skill != "lost") {
        if (const auto timing = moveTiming(definition.moveAnimations.value(animationSkill), definition.spriteActions)) {
            auto &animation = manager.instances[actor].animation;
            if (animation.play(attackAction, definition.animations, true, 1., false, timing->duration)) {
                pendingEffectTime = timing->effect;
                timedAttacker = actor;
                timedRevision = animation.revision();
            }
        }
    }
    pending = choice;
    const bool windingUp = skillFor(actor, choice.skill)["charge"].toBool() && !charging.contains(actor);
    const QString label = skillFor(actor, choice.skill)["displayName"].toString(choice.skill);
    const auto message = windingUp ? QString("%1 começa a carregar %2").arg(actor, choice.skill)
                                  : QString("%1 usa %2 em %3").arg(actor, label, target);
    if (qEnvironmentVariableIntValue("DSP_TRACE_BATTLES") == 1)
        traceBattle(QString("ACTION %1[%2] -> %3[%4] skill=%5 control=%6")
            .arg(manager.instances.value(actor).species, actor,
                 manager.instances.value(target).species, target, choice.skill,
                 manual ? QStringLiteral("manual") : QStringLiteral("AI")));
    return {actor, target, message, choice.skill};
}

void TeamBattleController::applyDeferredDamage(const QString &id) {
    auto damage = deferredDamage.find(id);
    if (damage == deferredDamage.end()) return;
    auto unit = manager.instances.find(id);
    if (unit != manager.instances.end() && !unit->removing) {
        unit->stats = damage->stats;
        unit->levelsGained = damage->levelsGained;
    }
    deferredDamage.erase(damage);
}

void TeamBattleController::resolve(CombatChoice choice, bool deferDamage) {
    auto &attacker = manager.instances[actor];
    auto &own = teams[side];
    auto &enemy = teams[1 - side];
    const auto skill = skillFor(actor, choice.skill);
    const auto effect = skill["effect"].toString("damage");
    const auto scope = skill["target"].toString("enemy");
    const auto element = skill["element"].toString("physical");
    const auto roll = [&](int chance) { return int(random(100)) < std::clamp(chance, 0, 100); };
    const auto stage = [](int n) { return simulation::stageMultiplier(n); };
    auto outcome = PressOutcome::Normal;
    const auto worsen = [&](PressOutcome value) { outcome = simulation::combinePressOutcomes(outcome, value); };
    QString visual = QMap<QString, QString>{{"physical", "impact"}, {"bless", "light"},
        {"curse", "dark"}, {"mind", "psychic"}}.value(element, element);
    if (effect == "status")
        visual = QMap<QString, QString>{{"panic", "confuse"}, {"mute", "silence"}}
                     .value(skill["status"].toString(), skill["status"].toString());
    else if (effect == "flyTransformation")
        visual = "dark";
    else if (effect == "phaseShift")
        visual = "focus";
    else if (effect != "damage" && effect != "death")
        visual = effect == "stage" ? choice.skill : effect;
    const auto opponents = living(1 - side);
    const bool ambushed = phase_ == 0 && std::any_of(opponents.cbegin(), opponents.cend(), [&](const QString &foe) {
        return skillFor(foe, "silent stalk")["ambushBonus"].toInt() > 0;
    });
    QMap<QString, CombatImpact> impacts;
    const auto show = [&](const QString &id, const QString &key) {
        auto &impact = impacts[id];
        impact.target = id;
        impact.visual = key;
    };
    QStringList poisonedByDefeat;
    QMap<QString, DamageStats> beforeDamage;
    const auto hitPoints = [&](const QString &id, int damage, bool critical = false) {
        auto &unit = manager.instances[id];
        int dealt = std::min(unit.stats.hp, damage);
        bool endured = false;
        const auto &definition = species(id);
        const bool endurancePassive = definition.skillUnlocked("endure", unit.stats.level) ||
                                      definition.skillUnlocked("never yield", unit.stats.level);
        if (simulation::shouldEndure(unit.stats.hp, damage,
                endurancePassive, endureUsed_.contains(id))) {
            endureUsed_.insert(id);
            dealt = std::max(0, unit.stats.hp - 1);
            endured = true;
        }
        if (dealt <= 0 && !endured)
            return;
        if (deferDamage && !beforeDamage.contains(id))
            beforeDamage.insert(id, {unit.stats, unit.levelsGained});
        unit.stats.hp -= dealt;
        reports[id].received += dealt;
        if (id != actor)
            reports[actor].damage += dealt;
        if (unit.stats.hp == 0) {
            const auto phase = bossPhases.constFind(id);
            const auto nextVitals = phase != bossPhases.cend() && phase.value() == 0 && teamOf(id) != side
                ? simulation::bossPhaseVitals(species(id).id, 1) : std::nullopt;
            if (bossEncounter_ && nextVitals) {
                bossPhases[id] = 1;
                unit.setEncounterVitals(nextVitals->hp, nextVitals->mp);
                impacts[id].indicator = QStringLiteral("FASE 2");
            } else {
                teams[teamOf(id)].fallen.insert(id, unit);
                defeated_.insert(id);
                unit.recalculate(species(id));
                if (id != actor && teamOf(id) != side && skillFor(id, "rotten flesh")["poisonOnDefeat"].toInt() > 0)
                    poisonedByDefeat.append(id);
            }
        }
        auto &impact = impacts[id];
        impact.target = id;
        if (impact.visual.isEmpty())
            impact.visual = effect == "revive" ? QStringLiteral("impact") : visual;
        impact.damage += dealt;
        impact.animation = (critical || impact.animation == "critical_hurt") &&
            species(id).animations.contains("critical_hurt") ? "critical_hurt" : "hurt";
    };
    const auto applyStatus = [&](const QString &id, const QString &source, const QString &status, int chance) {
        if (status.isEmpty() || manager.instances[id].stats.hp == 0)
            return false;
        const QString group = status == "sleep" || status == "panic" || status == "charm" || status == "fear"
                                  ? "mind" : status == "shock" || status == "mute" ? "nerve" : "";
        const auto statusRule = [&](const QString &unit) {
            if (skillFor(unit, "pulso de ferro")["immunities"].toArray().contains(status))
                return QStringLiteral("null");
            const auto direct = affinity(unit, status);
            QString specific = direct;
            if (direct == "normal" && skillFor(unit, "undead resilience")["statusResist"].toArray().contains(status))
                specific = "resist";
            if (specific == "normal" && !group.isEmpty())
                specific = affinity(unit, group);
            const auto rank = [](const QString &rule) {
                return QMap<QString, int>{{"weak", 0}, {"normal", 1}, {"resist", 2},
                                          {"null", 3}, {"drain", 4}, {"repel", 5}}.value(rule, -1);
            };
            const auto general = affinity(unit, "ailments");
            return rank(general) > rank(specific) ? general : specific;
        };
        const auto rule = statusRule(id);
        if (rule == "null" || rule == "drain") {
            worsen(PressOutcome::Penalty);
            return false;
        }
        own.known[id]["ailments"] = rule;
        const QString receiver = rule == "repel" ? source : id;
        if (rule == "repel") worsen(PressOutcome::EndPhase);
        const auto &receiving = manager.instances[receiver].stats;
        const QString receiverRule = statusRule(receiver);
        if (!receiving.hp || receiverRule == "null" || receiverRule == "drain")
            return false;
        const int adjustedChance = status == "shock" && element == "elec"
            ? simulation::lightningShockChance(chance, affinity(receiver, "elec") == "weak",
                                                receiverRule, manager.instances[source].stats.luck,
                                                receiving.luck)
            : chance + (receiverRule == "weak" ? 25 : receiverRule == "resist" ? -25 : 0) +
                (manager.instances[source].stats.luck - receiving.luck) / 2;
        if (!roll(adjustedChance))
            return false;
        conditions[receiver] = {status, simulation::conditionDuration(status,
                                  status == "poison" || status == "sleep" ? random(7) : 0),
                                  rule == "repel" ? id : source,
                                  status == "shock" && element == "elec"};
        return true;
    };
    const auto setStage = [](Team &team, const QString &name, int delta) {
        if (delta > 0)
            team.positiveStages[name] = simulation::stageAfterDelta(team.positiveStages.value(name), delta);
        else
            team.negativeStages[name] = simulation::stageAfterDelta(
                team.negativeStages.value(name), int(std::min<qint64>(4, -qint64(delta))));
        team.stages[name] = team.positiveStages.value(name) - team.negativeStages.value(name);
    };
    const auto clear = [](Team &team, bool positive) {
        auto &removed = positive ? team.positiveStages : team.negativeStages;
        for (auto it = removed.begin(); it != removed.end(); ++it) it.value() = 0;
        QSet<QString> names;
        for (auto it = team.positiveStages.cbegin(); it != team.positiveStages.cend(); ++it) names.insert(it.key());
        for (auto it = team.negativeStages.cbegin(); it != team.negativeStages.cend(); ++it) names.insert(it.key());
        for (const auto &name : names)
            team.stages[name] = team.positiveStages.value(name) - team.negativeStages.value(name);
    };
    const auto expire = [&](QMap<QString, int> &timers) {
        auto timer = timers.find(actor);
        if (timer != timers.end() && --timer.value() <= 0)
            timers.erase(timer);
    };
    expire(temporaryMagicBarrier);
    expire(physicalResistance);
    expire(affinityShiftDuration);
    expire(flyFormTurns);
    const auto condition = conditions.value(actor);
    const bool windingUp = skill["charge"].toBool() && charging.value(actor).skill != choice.skill;
    if (windingUp)
        charging[actor] = choice;
    else
        charging.remove(actor);
    if (windingUp) {
        outcome = PressOutcome::Normal;
    } else if (choice.skill == "pass") {
        outcome = PressOutcome::Pass;
    } else if (choice.skill != "lost") {
        attacker.stats.hp -= hpCost(actor, skill);
        attacker.stats.mp -= skill["cost"].toInt();
        const bool charmedHeal = effect == "heal" && condition.name == "charm";
        if (effect != "damage" && effect != "death" && effect != "status" && effect != "revive") {
            auto recipients = scope == "allies" && !charmedHeal ? living(side) :
                scope == "enemies" ? living(1 - side) : QStringList{choice.target};
            if (effect == "clearPositive" || effect == "clearNegative") {
                recipients = living(effect == "clearPositive" ? 1 - side : side);
                visual = "cleanse";
            } else if (effect == "summonLostSouls" || effect == "summon" || effect == "replicate") {
                recipients = {actor};
                visual = "summon";
            }
            for (const auto &id : recipients)
                show(id, visual);
        }
        if (effect == "heal") {
            const auto recipients = scope == "allies" && !charmedHeal ? living(side) : QStringList{choice.target};
            bool healedAlly = false;
            for (const auto &id : recipients) {
                auto &unit = manager.instances[id];
                const auto max = unit.effectiveStats(species(id));
                const double rate = skill["heal"].toDouble();
                const int amount = simulation::healingAmount(max.hp, attacker.stats.magic, rate);
                healedAlly |= id != actor && unit.stats.hp < max.hp;
                const int before = unit.stats.hp;
                unit.stats.hp = std::min(max.hp, unit.stats.hp + amount);
                reports[actor].healing += unit.stats.hp - before;
                unit.stats.mp = std::min(max.mp, unit.stats.mp + int(max.mp * skill["restoreMp"].toDouble()));
                if (skill["cleansesAll"].toBool())
                    conditions.remove(id);
            }
            if (healedAlly) {
                const int bonus = skillFor(actor, "coração gentil")["healAllyMp"].toInt();
                attacker.stats.mp = std::min(manager.instances.value(actor).maxMp(species(actor)), attacker.stats.mp + bonus);
            }
            if (skill["selfStatus"] == "sleep")
                conditions[actor] = {"sleep", simulation::conditionDuration("sleep", random(7))};
            if (skill["sacrifice"].toBool())
                hitPoints(actor, attacker.stats.hp);
        } else if (effect == "temporaryResistance") {
            physicalResistance[actor] = skill["duration"].toInt(3);
        } else if (effect == "affinityShift") {
            for (const auto &id : living(side))
                affinityShiftDuration[id] = std::clamp(skill["duration"].toInt(3), 1, 9);
            if (noahElementRestriction && side == 1 && species(actor).id == "Noah")
                noahElementCycle = (noahElementCycle + 1) % 4;
        } else if (effect == "phaseShift" && kagutsuchiCycle && species(actor).id == "Kagutsuchi") {
            kagutsuchiTick = (kagutsuchiTick + 2) % 16;
            impacts[actor].indicator = QStringLiteral("KAGUTSUCHI %1/8").arg(kagutsuchiPhase());
        } else if (effect == "flyTransformation" && canTakeFlyForm(choice.target)) {
            const auto rule = affinity(choice.target, "curse_status");
            own.known[choice.target]["curse_status"] = rule;
            if (rule == "null" || rule == "drain" || rule == "repel") {
                impacts[choice.target].indicator = QStringLiteral("TRANSFORMAÇÃO IMPEDIDA");
                worsen(rule == "repel" ? PressOutcome::EndPhase : PressOutcome::Penalty);
            } else {
                const int modifier = rule == "resist" ? -25 : rule == "weak" ? 25 : 0;
                if (roll(skill["chance"].toInt() + modifier))
                    flyFormTurns[choice.target] = std::clamp(skill["duration"].toInt(2), 1, 9);
            }
        } else if (effect == "copySkill") {
            const auto &other = species(choice.target);
            QStringList eligible;
            for (const auto &name : other.unlockedSkills(manager.instances.constFind(choice.target)->stats.level))
                if (!species(actor).skills.contains(name) && other.skillDetails.value(name).toObject()["effect"] != "passive")
                    eligible.append(name);
            if (!eligible.isEmpty()) {
                const auto name = eligible[random(quint32(eligible.size()))];
                copiedSkills[actor] = {{name, other.skillDetails.value(name)}};
            }
        } else if (effect == "drainMp") {
            auto &mp = manager.instances[choice.target].stats.mp;
            const int stolen = std::min(mp, skill["amount"].toInt());
            mp -= stolen;
            attacker.stats.mp = std::min(manager.instances.value(actor).maxMp(species(actor)), attacker.stats.mp + stolen);
        } else if (effect == "extraTurn") {
            extraTurnPhase[actor] = phase_;
            repeatActor = true;
        } else if (effect == "pressTurn") {
            icons.half += std::clamp(skill["halfIcons"].toInt(1), 1, 4);
        } else if (effect == "cleanse") {
            const auto recipients = scope == "allies" ? living(side) : QStringList{choice.target};
            for (const auto &id : recipients)
                if (skill["statuses"].toArray().contains(conditions.value(id).name))
                    conditions.remove(id);
        } else if (effect == "tetraja") {
            for (const auto &id : living(side))
                lightWard.insert(id);
        } else if (effect == "barrier" && scope == "self") {
            temporaryMagicBarrier[actor] = skill["duration"].toInt(1);
        } else if (effect == "barrier") {
            auto &guarded = skill["barrier"] == "physical" ? own.physicalBarrier : own.magicBarrier;
            for (const auto &id : living(side))
                guarded.insert(id);
        } else if (effect == "stage") {
            const int delta = skill["delta"].toInt();
            const auto stages = skill["stages"].toArray();
            if (scope == "self" && skill["stage"] == "evasion")
                personalEvasion[actor] = simulation::stageAfterDelta(personalEvasion.value(actor), delta);
            else if (stages.isEmpty())
                setStage(delta > 0 ? own : enemy, skill["stage"].toString(), delta);
            else
                for (const auto &stat : stages)
                    setStage(delta > 0 ? own : enemy, stat.toString(), delta);
            if (skill["provoke"].toBool())
                setStage(enemy, "attack", 2);
            if (const int restored = skill["restoreSelfMp"].toInt(); restored > 0)
                attacker.stats.mp += std::min(restored,
                    std::max(0, attacker.maxMp(species(actor)) - attacker.stats.mp));
        } else if (effect == "clearPositive" || effect == "clearNegative") {
            clear(effect == "clearPositive" ? enemy : own, effect == "clearPositive");
        } else if (effect == "focus" || effect == "magicFocus") {
            (effect == "focus" ? focused : magicFocused).insert(actor);
        } else if (effect == "berserk") {
            conditions[actor] = {"berserk", simulation::conditionDuration("berserk")};
        } else if (effect == "replicate" && bossEncounter_ && side == 1 && species(actor).id == "OngyoKi") {
            const auto origin = attacker.position;
            own.members.removeIf([&](const auto &id) {
                return mirrorOwners.contains(id) && !manager.instances.contains(id);
            });
            const int missing = 2 - int(living(side).size() - living(side, false).size());
            for (int i = 0; i < missing && own.members.size() < 4; ++i) {
                const auto id = manager.summon("OngyoKi", origin + QPoint(65 * (i + 1), 0));
                if (id.isEmpty())
                    break;
                auto &mirror = manager.instances[id];
                mirror.playerOwned = false;
                mirror.setEncounterVitals(1, 0);
                mirrorOwners.insert(id, actor);
                own.members.append(id);
            }
        } else if (effect == "summonLostSouls" || effect == "summon") {
            const auto origin = attacker.position;
            const QJsonArray namedSummons = skill["summons"].toArray();
            const int count = effect == "summon" ?
                (namedSummons.isEmpty() ? skill["count"].toInt(1) : namedSummons.size()) : 1 + int(random(2));
            for (int i = 0; i < count && own.members.size() < 4; ++i) {
                const QString summonedSpecies = namedSummons.isEmpty()
                    ? skill["summon"].toString("LostSoul") : namedSummons.at(i).toString();
                const QString id = manager.summon(summonedSpecies, origin + QPoint(65 * (i + 1), -30));
                if (id.isEmpty())
                    break;
                if (bossEncounter_ && side == 1) {
                    auto &reinforcement = manager.instances[id];
                    reinforcement.playerOwned = false;
                    if (skill["summonHp"].toInt() > 0)
                        reinforcement.setEncounterVitals(skill["summonHp"].toInt(), skill["summonMp"].toInt());
                }
                own.members.append(id);
            }
        } else if (effect == "revive") {
            const auto fallen = own.fallen.constFind(choice.target);
            const auto index = own.members.indexOf(choice.target);
            if (fallen != own.fallen.cend() && index >= 0 && revivesSpecies(skill, fallen->species)) {
                const QString id = manager.summon(fallen->species, fallen->position);
                if (!id.isEmpty()) {
                    own.members[index] = id;
                    show(id, "revive");
                    ++reports[actor].revives;
                    auto &revived = manager.instances[id];
                    revived.revivalPending = true;
                    const auto &definition = species(id);
                    revived.levelsGained = fallen->levelsGained;
                    revived.experience = fallen->experience;
                    revived.chargedCreeper = fallen->chargedCreeper;
                    revived.playerOwned = fallen->playerOwned;
                    revived.encounterVitals = fallen->encounterVitals;
                    const auto stats = revived.effectiveStats(definition);
                    revived.stats = stats;
                    revived.stats.mp = std::clamp(fallen->stats.mp, 0, stats.mp);
                    revived.stats.hp = std::clamp(int(stats.hp * skill["reviveRate"].toDouble(1.)), 1, stats.hp);
                    own.fallen.remove(choice.target);
                }
            }
        } else {
            const bool physical = skill["physical"].toBool();
            const double focus = (physical ? focused : magicFocused).remove(actor) ? 2.5 : 1.;
            auto recipients = scope == "enemies" ? living(1 - side) : QStringList{choice.target};
            if (const int radius = skill["splashRadius"].toInt(); radius > 0) {
                const auto center = manager.instances[choice.target].position;
                for (const auto &id : living(1 - side))
                    if (id != choice.target && (manager.instances[id].position - center).manhattanLength() <= radius)
                        recipients.append(id);
            }
            const int minimumHits = skill["hits"].toInt(1);
            const int maximumHits = std::max(minimumHits, skill["maxHits"].toInt(minimumHits));
            const int hits = simulation::hitCount(minimumHits, maximumHits,
                maximumHits > minimumHits ? random(quint32(maximumHits - minimumHits + 1)) : 0);
            const int maxPower = skill["randomPowerMax"].toInt(1);
            const double randomPower = simulation::randomPowerMultiplier(maxPower,
                maxPower > 1 ? random(quint32(maxPower)) : 0);
            int recoilDamage = 0;
            for (int i = 0; i < hits; ++i) {
                if (scope == "random") {
                    const auto candidates = living(1 - side);
                    if (candidates.isEmpty())
                        break;
                    recipients = {candidates[random(quint32(candidates.size()))]};
                }
                for (const auto &id : recipients) {
                    auto &defender = manager.instances[id];
                    if (!defender.stats.hp || conditions.value(id).name == "absence" || (effect == "status" && !canTargetStatus(id, skill)))
                        continue;
                    const auto &defense = teams[teamOf(id)];
                    QString rule = effect == "status" ? affinity(id, "ailments") : affinity(id, element);
                    if (effect == "death" && element == "curse" && affinity(id, "death") != "normal")
                        rule = affinity(id, "death");
                    const QString knownRule = rule;
                    const auto reportMiss = [&] {
                        worsen(PressOutcome::Penalty);
                        impacts[id].target = id;
                        impacts[id].missed = true;
                    };
                    const int personalDodge = personalEvasion.value(id);
                    const int accuracy = simulation::hitChanceWithStages(
                        skill["baseAccuracy"].toInt(92), attacker.stats.speed, defender.stats.speed,
                        own.positiveStages.value("accuracy"), own.negativeStages.value("accuracy"),
                        defense.positiveStages.value("accuracy") + std::max(0, personalDodge),
                        defense.negativeStages.value("accuracy") + std::max(0, -personalDodge),
                        condition.name == "blind" || condition.name == "stun", condition.name == "fear",
                        own.unstableTerrainTurns > 0, ambushed);
                    const auto state = conditions.value(id).name;
                    const auto requiredStatus = skill["requiredStatus"].toString();
                    if (effect == "death" &&
                        ((skill["conditional"].toBool() && state.isEmpty()) ||
                         (!requiredStatus.isEmpty() && state != requiredStatus))) {
                        reportMiss();
                        continue;
                    }
                    if (state != "freeze" && effect != "status" && !skill["ignoreEvasion"].toBool() && !roll(accuracy)) {
                        reportMiss();
                        continue;
                    }
                    auto &guarded = physical ? teams[teamOf(id)].physicalBarrier : teams[teamOf(id)].magicBarrier;
                    const bool barrierTriggered = (effect == "damage" || effect == "death") && element != "almighty" &&
                        (guarded.remove(id) || (!physical && temporaryMagicBarrier.remove(id)));
                    own.known[id][effect == "status" ? QStringLiteral("ailments") : element] = knownRule;
                    show(id, visual);
                    const bool wardTriggered = (element == "light" || (effect == "death" && element == "dark")) && lightWard.remove(id);
                    const auto pierce = skillFor(actor, "pierce");
                    rule = simulation::resolveAffinityRule(rule, barrierTriggered, wardTriggered,
                        effect == "damage" && pierce["effect"] == "passive",
                        physical || skill["physicalPower"].toBool());
                    if (rule == "null") {
                        impacts[id].indicator = "NULO";
                        worsen(PressOutcome::Penalty);
                        continue;
                    }
                    if (effect == "status") {
                        const auto statuses = skill["statuses"].toArray();
                        const auto status = statuses.isEmpty() ? skill["status"].toString() :
                                            statuses[random(quint32(statuses.size()))].toString();
                        if (!applyStatus(id, actor, status, skill["chance"].toInt())) {
                            impacts[id].target = id;
                            impacts[id].missed = true;
                        } else if (status == "infection" && conditions.value(id).name == "infection") {
                            if (const auto *zombie = catalog.find("MinecraftZombie")) {
                                const int index = enemy.members.indexOf(id);
                                if (index >= 0) {
                                    enemy.members.removeAt(index);
                                    if (index < enemy.cursor)
                                        --enemy.cursor;
                                    own.members.append(id);
                                    defender.species = zombie->id;
                                    defender.levelsGained = 0;
                                    defender.stats = defender.effectiveStats(*zombie);
                                }
                                conditions.remove(id);
                            }
                        }
                        continue;
                    }
                    const bool reflected = rule == "repel", drained = rule == "drain";
                    if (reflected)
                        worsen(PressOutcome::EndPhase);
                    if (drained) {
                        impacts[id].indicator = "GOLPE ABSORVIDO";
                        worsen(PressOutcome::Penalty);
                    }
                    const QString receiver = reflected ? actor : id;
                    if (reflected)
                        show(receiver, visual);
                    const auto &receiving = manager.instances[receiver].stats;
                    const int luck = attacker.stats.luck - receiving.luck;
                    if (effect == "death") {
                        if (drained)
                            defender.stats.hp = manager.instances.value(id).maxHp(species(id));
                        else if (roll(skill["chance"].toInt() + luck / 2 + (rule == "weak" ? 25 : 0)))
                            hitPoints(receiver, receiving.hp);
                        else
                            reportMiss();
                        continue;
                    }
                    const bool physicalAttack = physical || skill["physicalPower"].toBool();
                    const bool lightningShock = state == "shock" && conditions.value(id).lightningShock;
                    const int mightBonus = simulation::mightCriticalBonus(
                        physical && choice.skill == "physical",
                        species(actor).skillUnlocked("might", attacker.stats.level));
                    const bool forcedCritical = simulation::guaranteedPhysicalCritical(
                        physicalAttack, state == "freeze", lightningShock);
                    const bool critical = physicalAttack && (forcedCritical ||
                        roll(std::min(100, simulation::criticalChance(
                            skill["baseCritical"].toInt(), skill.contains("baseCritical"),
                            attacker.stats.luck, skill["critical"].toInt()) + mightBonus)));
                    if (!drained && (critical || rule == "weak")) {
                        if (rule == "weak")
                            impacts[id].indicator = critical ? "WEAK / CRÍTICO" : "WEAK";
                        else if (critical)
                            impacts[id].indicator = "CRÍTICO";
                        worsen(PressOutcome::Bonus);
                    }
                    const double resistance = simulation::affinityDamageMultiplier(rule, skill["ignoreResistance"].toBool());
                    const auto &receiverStages = teams[teamOf(receiver)].stages;
                    const QString boostSkill = element + " boost";
                    const double elementalBoost = simulation::passiveElementBoostMultiplier(
                        boostSkill, element, species(actor).skillUnlocked(boostSkill, attacker.stats.level));
                    const bool sonsOath = !fixedBossKits.contains(actor) &&
                        species(actor).skillUnlocked("son's oath", attacker.stats.level);
                    const double power = ((physicalAttack ? attacker.stats.attack : attacker.stats.magic) *
                        skill["power"].toDouble(1) * elementalBoost *
                        simulation::passivePhysicalMultiplier(physicalAttack, sonsOath));
                    const bool ignore = skill["ignoreDefense"].toBool();
                    const double protection = ignore ? 0. : physical ? receiving.defense : receiving.magic;
                    const double strength = simulation::combinedStageMultiplier(
                                                own.positiveStages.value("attack"), own.negativeStages.value("attack")) *
                                            (physical ? 1. : simulation::combinedStageMultiplier(
                                                own.positiveStages.value("magic"), own.negativeStages.value("magic")));
                    const auto secondary = skill["secondaryElement"].toString();
                    const auto secondaryRule = secondary.isEmpty() ? QStringLiteral("normal") : affinity(receiver, secondary);
                    const double secondaryRate = secondaryRule == "weak" ? 1.5 : secondaryRule == "resist" ? .5 :
                                                 secondaryRule == "null" ? 0. : secondaryRule == "repel" || secondaryRule == "drain" ? 0. : 1.;
                    const double mix = secondary.isEmpty() ? 1. : (.65 + .35 * secondaryRate);
                    const double airborne = species(receiver).airborne ? skill["airborneMultiplier"].toDouble(1.) : 1.;
                    const double curse = element == "curse" ? skillFor(receiver, "medo da escuridão")["curseDamageMultiplier"].toDouble(1.) : 1.;
                    const int calculatedDamage = simulation::damageAmount(power, protection, strength, resistance,
                        focus, mix, randomPower, airborne, curse,
                        critical ? skill["criticalMultiplier"].toDouble(1.5) : 1.,
                        physical && condition.name == "berserk",
                        conditions.value(receiver).name == "berserk",
                        ignore ? 1. : simulation::combinedStageMultiplier(
                            teams[teamOf(receiver)].positiveStages.value("defense"),
                            teams[teamOf(receiver)].negativeStages.value("defense")) *
                            stage(personalDefense.value(receiver)));
                    const int damage = skill.contains("hpDamagePercent")
                        ? simulation::currentHpPercentageDamage(receiving.hp, skill["hpDamagePercent"].toInt())
                        : skill.contains("leaveHp")
                            ? simulation::damageToLeaveHp(receiving.hp, skill["leaveHp"].toInt())
                        : calculatedDamage;
                    if (drained) {
                        const auto &definition = species(id);
                        if (element == "elec")
                            defender.chargeFromLightning(definition);
                        const int before = defender.stats.hp;
                        defender.stats.hp = std::min(defender.maxHp(definition), before + damage);
                        if (element == "elec" && definition.id == "Creeper")
                            reports[id].healing += defender.stats.hp - before;
                    } else {
                        const bool shatter = conditions.value(receiver).name == "stone" && roll(30);
                        const int deathChance = simulation::levelScaledDeathChance(
                            skill["deathChance"].toInt(), skill["deathChancePerLevel"].toDouble(),
                            attacker.stats.level);
                        const double threshold = skill["deathBelowRatio"].toDouble(1.);
                        const auto instantDefeatStatus = skill["instantDefeatStatus"].toString();
                        const bool statusDefeat = !instantDefeatStatus.isEmpty() &&
                            conditions.value(receiver).name == instantDefeatStatus;
                        const bool instant = statusDefeat || (deathChance > 0 &&
                                             receiving.hp <= manager.instances.value(receiver).maxHp(species(receiver)) * threshold &&
                                             (skill.contains("deathBelowRatio") || skill["deathIgnoresAffinity"].toBool() ||
                                              affinity(receiver, "curse") != "null") &&
                                             roll(deathChance + luck / 2));
                        const int dealt = std::min(receiving.hp, shatter || instant ? receiving.hp : damage);
                        hitPoints(receiver, dealt, critical);
                        if (effect == "damage" && element == "elec" && dealt > 0)
                            applyStatus(receiver, actor, "shock", 55);
                        if (dealt > 0 && mirrorOwners.contains(receiver))
                            worsen(PressOutcome::Penalty);
                        if (choice.skill == "physical" && !reflected && dealt > 0 &&
                            species(actor).skillUnlocked("drain attack", attacker.stats.level)) {
                            const int maximumHp = attacker.maxHp(species(actor));
                            const int before = attacker.stats.hp;
                            attacker.stats.hp = std::min(maximumHp, attacker.stats.hp +
                                simulation::passiveDrainAttackAmount(dealt, true));
                            reports[actor].healing += attacker.stats.hp - before;
                        }
                        if (physical && !reflected && receiver == id && receiving.hp > 0 && attacker.stats.hp > 0) {
                            const auto &counterer = manager.instances[id];
                            const auto &counterDefinition = species(id);
                            const int counterLevel = counterer.stats.level;
                            const bool sharedPassives = !fixedBossKits.contains(id);
                            const bool hasCounter = (sharedPassives && counterDefinition.skillUnlocked("counter", counterLevel)) ||
                                skillFor(id, "counter")["effect"] == "passive";
                            const bool hasRetaliate = (sharedPassives && counterDefinition.skillUnlocked("retaliate", counterLevel)) ||
                                skillFor(id, "retaliate")["effect"] == "passive";
                            const bool hasAvenge = (sharedPassives && counterDefinition.skillUnlocked("avenge", counterLevel)) ||
                                skillFor(id, "avenge")["effect"] == "passive";
                            const double multiplier = simulation::counterattackMultiplier(
                                hasCounter, hasRetaliate, hasAvenge);
                            if (multiplier > 0. && roll(simulation::counterattackChance())) {
                                const bool counterBarrier = teams[teamOf(actor)].physicalBarrier.remove(actor);
                                const auto counterRule = simulation::resolveAffinityRule(
                                    affinity(actor, "physical"), counterBarrier, false,
                                    skillFor(id, "pierce")["effect"] == "passive", true);
                                const double counterAffinity = counterRule == "repel" ? 1. :
                                    simulation::affinityDamageMultiplier(counterRule, false);
                                const auto &counterTeam = teams[teamOf(id)];
                                const int counterDamage = simulation::damageAmount(
                                    counterer.stats.attack * multiplier, attacker.stats.defense,
                                    simulation::combinedStageMultiplier(counterTeam.positiveStages.value("attack"),
                                                                        counterTeam.negativeStages.value("attack")), counterAffinity,
                                    1., 1., 1., 1., 1., 1.,
                                    conditions.value(id).name == "berserk",
                                    condition.name == "berserk",
                                    simulation::combinedStageMultiplier(
                                        teams[teamOf(actor)].positiveStages.value("defense"),
                                        teams[teamOf(actor)].negativeStages.value("defense")) *
                                    stage(personalDefense.value(actor)));
                                if (counterRule == "drain") {
                                    const int before = attacker.stats.hp;
                                    attacker.stats.hp = std::min(attacker.maxHp(species(actor)),
                                                                 before + counterDamage);
                                    reports[id].healing += attacker.stats.hp - before;
                                    impacts[actor].indicator = "CONTRA-ATAQUE ABSORVIDO";
                                } else if (counterRule == "repel") {
                                    const int before = counterer.stats.hp;
                                    hitPoints(id, counterDamage);
                                    const int reflectedDamage = before - counterer.stats.hp;
                                    reports[actor].damage -= reflectedDamage;
                                    reports[id].damage += reflectedDamage;
                                } else if (counterRule != "null") {
                                    reports[id].damage += counterDamage;
                                    hitPoints(actor, counterDamage);
                                }
                            }
                        }
                        if (!receiving.hp && teamOf(receiver) != side && attacker.stats.hp > 0) {
                            const auto &definition = species(actor);
                            const double heal = skillFor(actor, "rip and tear")["healOnDefeat"].toDouble();
                            const int cap = attacker.maxHp(definition);
                            attacker.stats.hp = std::min(cap, attacker.stats.hp + int(cap * heal));
                        }
                        if (const double drain = skill["hpDrain"].toDouble(); drain > 0 && receiver != actor && attacker.stats.hp > 0)
                            attacker.stats.hp = std::min(attacker.maxHp(species(actor)), attacker.stats.hp + int(dealt * drain));
                        recoilDamage += int(dealt * skill["recoil"].toDouble());
                        if (const double rate = skill["mpDrain"].toDouble(); rate > 0 && receiver != actor) {
                            auto &mp = manager.instances[receiver].stats.mp;
                            const int stolen = std::min(mp, int(std::ceil(dealt * rate)));
                            mp -= stolen;
                            attacker.stats.mp = std::min(manager.instances.value(actor).maxMp(species(actor)), attacker.stats.mp + stolen);
                        }
                        const auto secondaryStatuses = skill["secondaryStatuses"].toArray();
                        const QString secondaryStatus = secondaryStatuses.isEmpty() ? skill["status"].toString() :
                            secondaryStatuses[random(quint32(secondaryStatuses.size()))].toString();
                        applyStatus(receiver, reflected ? id : actor, secondaryStatus, skill["chance"].toInt());
                        if (element == "light" && skillFor(receiver, "sun weakness")["lightBurn"].toBool() &&
                            manager.instances[receiver].stats.hp > 0)
                            conditions[receiver] = {"burn", 3, reflected ? id : actor};
                    }
                }
            }
            if (skill["sacrifice"].toBool())
                hitPoints(actor, attacker.stats.hp);
            if (recoilDamage > 0)
                hitPoints(actor, recoilDamage);
            if (skill["clear"].toBool())
                clear(enemy, true);
            if (const int chance = skill["buffClearChance"].toInt(); chance > 0 && roll(chance)) {
                clear(enemy, true);
                enemy.unstableTerrainTurns = std::max(enemy.unstableTerrainTurns,
                                                     skill["unstableTerrainTurns"].toInt());
            }
        }
    }
    for (const auto &id : poisonedByDefeat)
        applyStatus(actor, id, "poison", skillFor(id, "rotten flesh")["poisonOnDefeat"].toInt());
    const int curseChance = skillFor(actor, "herobrine presence")["cursePerTurn"].toInt();
    if (curseChance > 0 && attacker.stats.hp > 0) {
        const auto foes = living(1 - side);
        if (!foes.isEmpty())
            applyStatus(foes[random(quint32(foes.size()))], actor, "curse", curseChance);
    }
    if (condition.name == "curse" && attacker.stats.hp > 0)
        hitPoints(actor, std::max(1, attacker.maxHp(species(actor)) / 12));
    if (condition.name == "burn")
        hitPoints(actor, std::max(1, manager.instances.value(actor).maxHp(species(actor)) / 12));
    if (condition.name == "poison")
        hitPoints(actor, 5 + int(random(6)));
    // A status must affect one complete actor turn before its timer decreases.
    // Do not decrement a different status reapplied during this action.
    auto activeCondition = conditions.find(actor);
    if (activeCondition != conditions.end() && activeCondition->name == condition.name &&
        activeCondition->turns == condition.turns && activeCondition->source == condition.source &&
        activeCondition->turns > 0 &&
        --activeCondition->turns == 0)
        conditions.erase(activeCondition);
    // Keep the pre-hit HP/progression on screen during the full VFX.
    // The final values above still drive all rolls, drains, deaths and reports.
    for (auto it = beforeDamage.cbegin(); it != beforeDamage.cend(); ++it) {
        auto &unit = manager.instances[it.key()];
        deferredDamage.insert(it.key(), {unit.stats, unit.levelsGained});
        const int finalMp = unit.stats.mp;
        unit.stats = it->stats;
        unit.stats.mp = finalMp;
        unit.levelsGained = it->levelsGained;
    }
    for (auto impact : impacts) {
        if (impact.damage > 0)
            impact.missed = false;
        if (!impact.missed && !impact.visual.isEmpty())
            impact.skill = choice.skill;
        feedback.append(impact);
    }
    if (!repeatActor) {
        const int whole = icons.full;
        const int total = icons.full + icons.half;
        icons.consume(outcome);
        reports[actor].spent += total - icons.full - icons.half;
        if (total == icons.full + icons.half && whole > icons.full)
            ++reports[actor].gained;
    }
    if (own.unstableTerrainTurns > 0)
        --own.unstableTerrainTurns;
    ++turn_;
    if (qEnvironmentVariableIntValue("DSP_TRACE_BATTLES") == 1) {
        for (const auto &impact : feedback)
            qInfo().noquote() << QString("  IMPACT target=%1 skill=%2 damage=%3 missed=%4 indicator=%5 animation=%6")
                .arg(impact.target, impact.skill).arg(impact.damage).arg(impact.missed)
                .arg(impact.indicator, impact.animation);
        traceBattle(QString("RESOLVED skill=%1 pressOutcome=%2").arg(choice.skill).arg(int(outcome)));
    }
}

void TeamBattleController::finish() {
    const bool a = !living(0, false).isEmpty(), b = !living(1, false).isEmpty();
    discardMirrors();
    active_ = false;
    actor.clear();
    target.clear();
    icons.begin(0);
    if (a == b) {
        QPoint total;
        int count = 0;
        for (const auto &team : teams)
            for (const auto &id : team.members) {
                const auto unit = manager.instances.find(id);
                if (unit != manager.instances.end()) {
                    lastPositions[id] = unit->position + QPoint(140, 187);
                    unit->stats.hp = 0;
                    unit->recalculate(species(id));
                    if (!unit->removing)
                        manager.play(id, "exorcise");
                    drawDefeats.insert(id);
                }
                if (lastPositions.contains(id)) {
                    total += lastPositions[id];
                    ++count;
                }
            }
        drawPosition = count ? total / count : QPoint{};
        result_ = "Empate";
        traceBattle("END " + result_);
        return;
    }
    result_ = a ? "Time A venceu" : "Time B venceu";
    celebrating = living(a ? 0 : 1);
    postBattle = QSet<QString>(celebrating.begin(), celebrating.end());
    int defeatedLevelTotal = 0, defeatedCount = 0;
    const auto &losers = teams[a ? 1 : 0];
    for (const auto &enemyId : losers.members) {
        if (!defeated_.contains(enemyId) || mirrorOwners.contains(enemyId)) continue;
        const auto it = losers.fallen.constFind(enemyId);
        if (it == losers.fallen.cend()) continue;
        defeatedLevelTotal += std::max(1, it->stats.level);
        ++defeatedCount;
    }
    int demiFiendLevel = 0;
    for (const auto &team : teams) {
        for (const auto &member : team.members) {
            if (manager.instances.contains(member) && manager.instances.value(member).species == "DemiFiend")
                demiFiendLevel = std::max(demiFiendLevel, manager.instances.value(member).stats.level);
            else if (team.fallen.contains(member) && team.fallen.value(member).species == "DemiFiend")
                demiFiendLevel = std::max(demiFiendLevel, team.fallen.value(member).stats.level);
        }
    }
    const int battleXp = simulation::battleExperienceReward(
        defeatedLevelTotal, defeatedCount, demiFiendLevel, bossEncounter_ && a);
    for (const auto &id : celebrating) {
        auto &unit = manager.instances[id];
        auto &stats = unit.stats;
        const auto &definition = species(id);
        if (unit.playerOwned) {
            const int oldLevel = stats.level;
            unit.gainExperience(definition, battleXp);
            if (stats.level > oldLevel) {
                levelUps.insert(id);
                for (const auto &skill : definition.unlockedSkills(stats.level))
                    if (!definition.skillUnlocked(skill, oldLevel))
                        learnedSkills[id].append(definition.skillDetails.value(skill).toObject()["name"].toString(skill));
            }
        }
        const auto caps = unit.effectiveStats(definition);
        if (definition.skillUnlocked("victory cry", stats.level) ||
            skillFor(id, "notch blessing")["victoryCry"].toBool()) {
            stats.hp = caps.hp;
            stats.mp = caps.mp;
        } else {
            if (definition.skillUnlocked("life aid", stats.level))
                stats.hp = std::min(caps.hp, stats.hp + simulation::postBattleAidAmount(caps.hp));
            if (definition.skillUnlocked("mana aid", stats.level))
                stats.mp = std::min(caps.mp, stats.mp + simulation::postBattleAidAmount(caps.mp));
        }
        manager.play(id, "victory");
    }
    if (a) {
        QSet<QString> participants;
        for (const auto &team : teams)
            for (const auto &id : team.members)
                participants.insert(id);
        for (auto it = manager.instances.begin(); it != manager.instances.end(); ++it) {
            auto &unit = it.value();
            if (!unit.playerOwned || participants.contains(it.key()) || unit.stats.hp <= 0 ||
                unit.removing || unit.stats.level >= 99 || unit.levelsGained >= species(it.key()).gainLimit())
                continue;
            const auto &definition = species(it.key());
            if (!definition.skillUnlocked("watchful", unit.stats.level))
                continue;
            const int reserveXp = simulation::watchfulReserveExperience(battleXp);
            if (reserveXp > 0)
                unit.gainExperience(definition, reserveXp);
        }
    }
    if (qEnvironmentVariableIntValue("DSP_TRACE_BATTLES") == 1)
        traceBattle(QString("END %1 rewardXP=%2 defeated=%3").arg(result_).arg(battleXp).arg(defeatedCount));
}

std::optional<CombatImpact> TeamBattleController::advance(
    const std::function<void(const CombatImpact &)> &startEffect,
    const std::function<bool(const QString &)> &effectPlaying) {
    for (const auto &team : teams)
        for (const auto &id : team.members)
            if (const auto unit = manager.instances.constFind(id); unit != manager.instances.cend())
                lastPositions[id] = unit->position + QPoint(140, 187);
    drawDefeats.removeIf([&](const auto &id) { return !manager.instances.contains(id); });
    postBattle.removeIf([&](const auto &id) { return !manager.instances.contains(id); });
    levelUps.removeIf([&](const auto &id) { return !manager.instances.contains(id); });
    learnedSkills.removeIf([&](auto it) { return !manager.instances.contains(it.key()); });
    if (pending && pendingEffectTime) {
        const auto unit = manager.instances.constFind(actor);
        if (unit == manager.instances.cend() || unit->removing || unit->stats.hp <= 0 || unit->animation.revision() != timedRevision ||
            (unit->animation.state() != "attack" && unit->animation.state() != "idle")) {
            cancel();
            return std::nullopt;
        }
        if (unit->animation.state() == "attack" && unit->animation.time() + 1e-9 < *pendingEffectTime)
            return std::nullopt;
        playing.clear(); // Feedback can begin while the attack animation continues.
    } else if (animating(playing)) {
        return std::nullopt;
    }
    playing.clear();
    if (pending) {
        auto choice = std::move(*pending);
        pending.reset();
        const bool timed = pendingEffectTime.has_value();
        pendingEffectTime.reset();
        if (!manager.instances.contains(actor) || (timed && !manager.instances.contains(choice.target) &&
            !teams[side].fallen.contains(choice.target))) {
            cancel();
            return std::nullopt;
        }
        resolve(std::move(choice), bool(startEffect) && bool(effectPlaying));
        if (startEffect && effectPlaying) {
            for (const auto &impact : feedback)
                if (!impact.visual.isEmpty())
                    startEffect(impact);
            waitingEffects = true;
        }
    }
    if (waitingEffects) {
        // An area attack may have several independent effects. None of the
        // reactions can start until the last of those effects has finished.
        if (effectPlaying && std::any_of(feedback.cbegin(), feedback.cend(),
                [&](const CombatImpact &impact) {
                    return !impact.visual.isEmpty() && effectPlaying(impact.target);
                }))
            return std::nullopt;
        waitingEffects = false;
    }
    if (!feedback.isEmpty()) {
        auto impact = feedback.takeFirst();
        applyDeferredDamage(impact.target);
        if (!impact.animation.isEmpty() && manager.playDamage(impact.target, impact.animation))
            playing = impact.target;
        return impact;
    }
    if (animating(timedAttacker))
        return std::nullopt;
    timedAttacker.clear();
    if (active_) {
        if (living(0).isEmpty() || living(1).isEmpty() || turn_ >= 400) {
            finish();
        } else if (!target.isEmpty()) {
            target.clear();
            prepareNext();
        }
    }
    return std::nullopt;
}

QStringList tokenize(const QString &line, QString *e) {
    QStringList out;
    QString token;
    QChar quote;
    bool escaped = false, started = false;
    for (QChar c : line) {
        if (escaped) {
            if (c != '"' && c != '\\')
                token += '\\';
            token += c;
            escaped = false;
            started = true;
        } else if (c == '\\' && quote == '"') {
            escaped = true;
        } else if (!quote.isNull()) {
            if (c == quote)
                quote = QChar();
            else
                token += c;
        } else if (c == '\'' || c == '"') {
            quote = c;
            started = true;
        } else if (c.isSpace()) {
            if (started) {
                out << token;
                token.clear();
                started = false;
            }
        } else {
            token += c;
            started = true;
        }
    }
    if (!quote.isNull() || escaped) {
        fail(e, "Aspas ou escape não fechado");
        return {};
    }
    if (started)
        out << token;
    return out;
}
} // namespace dsp
