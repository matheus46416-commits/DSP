#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QJsonArray>
#include <QJsonObject>
#include <QMap>
#include <QHash>
#include <QVector>
#include <algorithm>
#include <optional>

namespace dsp::simulation {

struct BossAppearanceVitals {
    int hp = 0;
    int mp = 0;
};

// Boss-level entries are separate from compendium summon levels. The local
// guide marks the original Hospital Forneus boss level as unknown; level 7 is
// a DSP story-stage approximation, while its documented boss vitals stay fixed.
inline int bossEncounterLevel(const QString &id, int appearance, int catalogLevel) {
    if (id == QStringLiteral("Forneus") && appearance == 0) return 7;
    return catalogLevel;
}

// The guides leave the first Forneus boss level unknown. DSP delays its first
// story gate until level 23: the nearby Forneus compendium/encounter-table
// band is level 20, and the DSP protagonist's first Focus unlock is level 23.
// This gives the fresh route a documented boss profile plus its first setup
// option without claiming an original boss level.
inline int bossCampaignMinimumLevel(const QString &id, int appearance, int bossLevel) {
    if (id == QStringLiteral("Forneus") && appearance == 0) return 23;
    return std::clamp(bossLevel, 1, 99);
}

// ENC says bosses usually receive two Press Turn icons. In the shared DSP
// team system, one-member boss sides otherwise start with only one; preserve
// larger team counts and apply the two-icon minimum only on a boss side.
inline int pressTurnIconsForTeam(int livingMembers, bool bossEncounter, bool bossSide) {
    if (livingMembers <= 0) return 0;
    return bossEncounter && bossSide ? std::max(2, livingMembers) : livingMembers;
}

// Canonical multi-stage Nocturne bosses are represented as one battle with a
// phase transition. Phase 0 is the opening body; phase 1 is the later body.
inline std::optional<BossAppearanceVitals> bossPhaseVitals(const QString &id, int phase) {
    if (phase < 0 || phase > 1) return std::nullopt;
    if (id == QStringLiteral("Ahriman"))
        return phase == 0 ? BossAppearanceVitals{6000, 3000} : BossAppearanceVitals{10000, 6000};
    if (id == QStringLiteral("Noah"))
        return phase == 0 ? BossAppearanceVitals{8000, 4000} : BossAppearanceVitals{15000, 5000};
    if (id == QStringLiteral("Kagutsuchi"))
        return phase == 0 ? BossAppearanceVitals{20000, 7000} : BossAppearanceVitals{40000, 10000};
    return std::nullopt;
}

// Guide-backed enemy encounter vitals. Appearance is zero-based and counts
// prior DSP victories for that species; unknown profiles keep catalog values.
inline std::optional<BossAppearanceVitals> bossAppearanceVitals(const QString &id, int appearance) {
    if (appearance < 0) return std::nullopt;
    using Profiles = QVector<BossAppearanceVitals>;
    static const QHash<QString, Profiles> documented = {
        {QStringLiteral("Forneus"), {{500, 200}}},
        {QStringLiteral("Nekomata"), {{160, 72}}},
        // The provided bestiary identifies the separate Fallen Eligor mini-boss.
        {QStringLiteral("Eligor"), {{700, 200}}},
        {QStringLiteral("Troll"), {{850, 150}}},
        {QStringLiteral("Matador"), {{1000, 500}}},
        {QStringLiteral("Orthrus"), {{1000, 200}}},
        {QStringLiteral("Yaksini"), {{1200, 200}}},
        {QStringLiteral("Thor"), {{2000, 3000}, {8000, 3000}}},
        {QStringLiteral("Dante"), {{2400, 3000}, {5000, 3000}}},
        {QStringLiteral("RaidouKuzunohaXIV"), {{2500, 3000}, {5000, 3000}}},
        {QStringLiteral("Daisoujou"), {{2500, 800}}},
        {QStringLiteral("MotherHarlot"), {{5000, 2000}}},
        {QStringLiteral("Berith"), {{1000, 100}}},
        {QStringLiteral("Kaiwan"), {{650, 288}}},
        {QStringLiteral("Ose"), {{3800, 500}}},
        {QStringLiteral("HellBiker"), {{3000, 1000}}},
        {QStringLiteral("Mizuchi"), {{4800, 500}}},
        {QStringLiteral("KinKi"), {{3000, 2000}}},
        {QStringLiteral("SuiKi"), {{3500, 1500}}},
        {QStringLiteral("FuuKi"), {{3500, 1000}}},
        {QStringLiteral("OngyoKi"), {{5500, 1500}}},
        {QStringLiteral("WhiteRider"), {{4000, 1500}}},
        {QStringLiteral("RedRider"), {{4300, 1700}}},
        {QStringLiteral("BlackRider"), {{4600, 1800}}},
        {QStringLiteral("PaleRider"), {{5000, 2000}}},
        {QStringLiteral("Clotho"), {{2200, 1200}, {2000, 1000}}},
        {QStringLiteral("Lachesis"), {{2200, 1200}, {2000, 1000}}},
        {QStringLiteral("Atropos"), {{2600, 2000}, {3000, 1500}}},
        {QStringLiteral("Girimehkala"), {{4000, 2000}}},
        {QStringLiteral("Sakahagi"), {{1600, 300}}},
        {QStringLiteral("Aciel"), {{7000, 2000}}},
        {QStringLiteral("Skadi"), {{4000, 3000}}},
        {QStringLiteral("Albion"), {{2700, 1000}}},
        {QStringLiteral("Tharmus"), {{1300, 300}}},
        {QStringLiteral("Luvah"), {{1300, 300}}},
        {QStringLiteral("Urizen"), {{1300, 300}}},
        {QStringLiteral("Urthona"), {{1300, 300}}},
        {QStringLiteral("Futomimi"), {{5500, 2000}}},
        {QStringLiteral("Raphael"), {{3000, 1000}}},
        {QStringLiteral("Uriel"), {{3000, 1000}}},
        {QStringLiteral("Gabriel"), {{3000, 1500}}},
        {QStringLiteral("Trumpeter"), {{11000, 5000}}},
        {QStringLiteral("Bishamonten"), {{4568, 504}, {20000, 10000}}},
        {QStringLiteral("Surt"), {{5000, 3000}}},
        {QStringLiteral("Mada"), {{2500, 747}}},
        {QStringLiteral("Mot"), {{3500, 3000}}},
        {QStringLiteral("Mitra"), {{4500, 3000}}},
        {QStringLiteral("Samael"), {{8500, 4000}}},
        {QStringLiteral("FlaurosHallel"), {{6700, 3000}}},
        {QStringLiteral("OseHallel"), {{6700, 3000}}},
        {QStringLiteral("Beelzebub"), {{16000, 10000}}},
        {QStringLiteral("Metatron"), {{16000, 10000}}},
        {QStringLiteral("Zouchouten"), {{20000, 10000}}},
        {QStringLiteral("Koumokuten"), {{20000, 10000}}},
        {QStringLiteral("Jikokuten"), {{20000, 10000}}},
        {QStringLiteral("Lucifer"), {{65535, 65535}}}
    };
    const auto it = documented.constFind(id);
    if (it == documented.cend() || appearance >= it->size()) return std::nullopt;
    return it->at(appearance);
}

inline int bossAppearanceForFormation(const QString &id, const QStringList &formation, int appearance) {
    const QStringList moirae{"Clotho", "Lachesis", "Atropos"};
    if (moirae.contains(id) && std::all_of(moirae.cbegin(), moirae.cend(),
        [&](const QString &sister) { return formation.contains(sister); }))
        return 1;
    return appearance;
}

inline std::optional<QString> bossAppearanceAffinity(const QString &id, const QString &element) {
    // The guide's PFITOEDCNM columns are the effective encounter resistances.
    static const QHash<QString, QByteArray> rows{
        {"Matador", "    IIIIII"},
        {"Dante", "     IIIII"}, {"RaidouKuzunohaXIV", "     IIIII"},
        {"Clotho", "     IIIII"}, {"Lachesis", "     IIIII"}, {"Atropos", "     IIIII"},
        {"Uriel", " RRRREEIII"}, {"Gabriel", " RRRREEIII"}, {"Raphael", " RRRREEIII"},
        {"WhiteRider", " I   IIIII"}, {"RedRider", "   IIIIIII"},
        {"BlackRider", "  A  IIIII"}, {"PaleRider", "  I  IIIII"},
        {"Forneus", "  AW  I   "}, {"Troll", "  A      W"},
        {"Nekomata", "   WA     "},
        {"Orthrus", " AW  IIRII"}, {"Yaksini", "   WIIIRII"},
        {"Berith", "RAW  IIIII"}, {"Kaiwan", " IIIIIIRRR"},
        {"Thor", "   E EIRII"}, {"Daisoujou", "RRRRREEAIA"}, {"Ose", "     IIRRR"},
        {"HellBiker", " I  AIIIII"}, {"Mizuchi", " WIA IIIII"},
        {"KinKi", "IWWWWIIIII"}, {"SuiKi", "RWARRIIIII"}, {"FuuKi", "R  WAIIIII"},
        {"Aciel", "RRRRRIEIII"}, {"Skadi", "A    IIIII"}, {"Albion", "     IIIII"},
        {"OngyoKi", "     IIIII"},
        {"Girimekhala", "E    IIIII"}, {"Sakahagi", "     IIIII"},
        {"MotherHarlot", "E  A IIIII"}, {"BlackFrost", "RIA  IEIII"},
        {"Futomimi", "R    IIIII"}, {"Samael", "     IIIII"},
        {"Surt", "RA   IIIII"}, {"Mada", "A    IIIII"}, {"Mot", "IIAWEIIIII"}, {"Mitra", "     IIIII"},
        {"Bishamonten", " EW  IIIII"}, {"Trumpeter", "     IIIII"},
        {"Beelzebub", "R RRREEIII"}, {"Metatron", "RR RRIIIII"},
        {"FlaurosHallel", "     EIIII"}, {"OseHallel", "     EIRRR"}, {"Noah", "E    EEIII"},
        {"Zouchouten", "    WIIIII"}, {"Koumokuten", "   WEIIIII"}, {"Jikokuten", " WE  IIIII"},
        {"Ahriman", "     EEIII"}, {"BaalAvatar", "     EIIII"}, {"Kagutsuchi", "     IIIII"}
    };
    static const QStringList columns{"physical", "fire", "ice", "elec", "force",
                                      "expel", "death", "curse", "nerve", "mind"};
    const auto row = rows.constFind(id);
    const auto column = columns.indexOf(element == "curse_status" ? QStringLiteral("curse") : element);
    if (row == rows.cend() || column < 0 || column >= row->size()) return std::nullopt;
    switch (row->at(column)) {
    case 'I': return QStringLiteral("null");
    case 'E': return QStringLiteral("repel");
    case 'R': return QStringLiteral("resist");
    case 'A': return QStringLiteral("drain");
    case 'W': return QStringLiteral("weak");
    default: return QStringLiteral("normal");
    }
}

inline QStringList bossPhaseKit(const QString &id, int phase) {
    if (id == QStringLiteral("Ahriman")) {
        if (phase == 0)
            return {"agidyne", "maragidyne", "bufudyne", "mabufudyne", "ziodyne", "maziodyne",
                    "zandyne", "mazandyne", "hell's call"};
        return {"apocalypse", "megidolaon", "tentacle", "dekunda", "dekaja"};
    }
    if (id == QStringLiteral("Noah")) {
        if (phase == 0)
            return {"aurora", "agidyne", "bufudyne", "ziodyne", "zandyne"};
        return {"aurora", "domination", "dekunda", "dekaja", "maragidyne",
                "mabufudyne", "maziodyne", "mazandyne"};
    }
    if (id == QStringLiteral("Kagutsuchi")) {
        QStringList skills{"dekunda", "vast light", "maragidyne", "mabufudyne", "maziodyne", "mazandyne"};
        if (phase == 0)
            skills.append({"megidola", "phase shift"});
        else
            skills.append({"dragon eye", "infinite light"});
        return skills;
    }
    return {};
}

// These fights have distinct lists in the encounter guide. The basic attack
// remains available as a fallback when no documented skill can be used.
inline QStringList bossAppearanceKit(const QString &id, int appearance) {
    if (auto kit = bossPhaseKit(id, 0); !kit.isEmpty()) {
        kit.append(bossPhaseKit(id, 1));
        kit.removeDuplicates();
        return kit;
    }
    if (id == QStringLiteral("Matador"))
        return {"dekunda", "red capote", "mazan", "focus", "andalucia", "taunt", "beast eye"};
    if (id == QStringLiteral("WhiteRider"))
        return {"dragon eye", "dekaja", "god's bow", "prominence", "summon angel"};
    if (id == QStringLiteral("RedRider"))
        return {"dragon eye", "dekunda", "terrorblade", "bolt storm", "wind cutter", "summon soldier"};
    if (id == QStringLiteral("BlackRider"))
        return {"dragon eye", "soul divide", "glacial blast", "dekaja", "megidola", "megidolaon", "call souls"};
    if (id == QStringLiteral("PaleRider"))
        return {"dragon eye", "eternal rest", "pestilence", "blight", "mabufudyne", "call evil"};
    if (id == QStringLiteral("Clotho")) {
        if (appearance <= 0)
            return {"mahama", "marin karin", "dia", "diarama"};
        return {"dekunda", "dia", "media", "mediarama", "diarama", "marin karin"};
    }
    if (id == QStringLiteral("Lachesis"))
        return {"rakunda", appearance <= 0 ? "tarukaja" : "makakaja",
                "rakukaja", "tetrakarn", "makarakarn"};
    if (id == QStringLiteral("Atropos"))
        return {"agilao", "bufula", "zionga", "zanma", "maragion", "mabufula", "mazionga", "mazanma"};
    if (id == QStringLiteral("Uriel"))
        return {"beast eye", "prominence", "megidola"};
    if (id == QStringLiteral("Gabriel"))
        return {"holy wrath", "radiance", "maziodyne"};
    if (id == QStringLiteral("Raphael"))
        return {"diarahan", "tetrakarn", "makarakarn", "stasis blade"};
    if (id == QStringLiteral("Dante")) {
        QStringList skills{"e & i", "rebellion", "holy star", "provoke", "bullet time"};
        if (appearance > 0)
            skills.append({"whirlwind", "roundtrip", "stinger", "showtime"});
        return skills;
    }
    if (id == QStringLiteral("RaidouKuzunohaXIV")) {
        QStringList skills{"boogie-woogie", "enter yoshitsune", "provoke",
                          "raptor guardian", "mokoi boomerang"};
        if (appearance > 0)
            skills.append({"mishaguji raiden", "hitokoto storm", "tekisatsu", "jiraiya dance"});
        return skills;
    }
    if (id == QStringLiteral("Bishamonten")) {
        if (appearance <= 0)
            return {"hassohappa", "prominence", "holy wrath", "focus", "diarahan"};
        return {"dragon eye", "dekaja", "debilitate", "tempest", "tarukaja", "makakaja",
                "hellfire", "agidyne", "maragidyne", "prominence", "megidolaon"};
    }
    if (id == QStringLiteral("Thor")) {
        if (appearance <= 0)
            return {"dekunda", "dekaja", "mazio", "zionga", "mazionga", "ziodyne", "diarama"};
        return {"dragon eye", "dekaja", "dekunda", "tarukaja", "makakaja", "ziodyne",
                "maziodyne", "focus", "bolt storm", "hell thrust", "guillotine"};
    }
    static const QHash<QString, QStringList> guideKits{
        {"Eligor", {"beast eye", "gathering", "rampage", "rakukaja", "mudo"}},
        {"Forneus", {"bufu", "mabufu", "icy death"}},
        {"Nekomata", {"marin karin", "feral claw"}},
        {"Troll", {"mabufula", "berserk"}},
        {"Orthrus", {"fire breath", "stun claw", "maragi", "agilao", "maragion", "agidyne"}},
        {"Yaksini", {"mazan", "zanma", "mazanma", "zandyne"}},
        {"FlaurosHallel", {"diarahan", "dekaja", "tetrakarn", "hassohappa", "tarukaja", "makakaja",
                            "rakukaja", "sukukaja", "maragidyne", "mazandyne"}},
        {"OseHallel", {"diarahan", "dragon eye", "dekunda", "dekaja", "tetrakarn", "makarakarn",
                       "rakunda", "chaos blade", "maziodyne", "mabufudyne"}},
        {"Berith", {"heat wave", "hellfire", "maragi"}},
        {"Kaiwan", {"mudo", "mamudo", "evil gaze", "deathtouch"}},
        {"Daisoujou", {"mamudoon", "mahamaon", "startle", "meditation", "preach"}},
        {"Ose", {"dekunda", "dekaja", "heat wave", "focus", "sukukaja", "tetrakarn", "makarakarn"}},
        {"HellBiker", {"dekunda", "hell exhaust", "hell throttle", "hell spin", "hell burner"}},
        {"Mizuchi", {"dekunda", "bufu", "mabufu", "bufula", "mabufula", "bufudyne", "mabufudyne",
                     "glacial blast", "mirage"}},
        {"KinKi", {"dragon eye", "beast eye", "dekunda", "berserk", "blight", "hell thrust", "lunge",
                   "mighty gust", "tempest", "heat wave", "tarukaja", "rakukaja", "tarunda", "rakunda"}},
        {"SuiKi", {"dragon eye", "beast eye", "ice breath", "bufula", "mabufula", "glacial blast",
                   "hell thrust", "berserk", "focus"}},
        {"FuuKi", {"dragon eye", "beast eye", "hell thrust", "berserk", "tempest", "mazan", "zanma",
                   "zandyne", "tornado", "makakaja"}},
        {"OngyoKi", {"dragon eye", "dekunda", "mudoon", "evil gaze", "stasis blade", "dark sword",
                     "tarukaja", "rakukaja", "sukukaja", "replicate"}},
        {"Aciel", {"dragon eye", "dekunda", "dekaja", "sol niger", "tempest", "mana drain"}},
        {"Skadi", {"dragon eye", "dekunda", "dekaja", "mazandyne", "tarukaja", "rakukaja",
                   "earthquake", "thunderclap", "makajamon"}},
        {"Albion", {"heat wave", "hades blast", "stasis blade", "guillotine", "conjuration"}},
        {"Girimekhala", {"dekunda", "beast eye", "tarukaja", "sukukaja", "rakunda", "panic voice",
                        "binding cry", "blight", "toxic cloud"}},
        {"Sakahagi", {"maragion", "mabufula", "mazionga", "mazanma", "panic voice"}},
        {"MotherHarlot", {"dragon eye", "dekunda", "focus", "makajamon", "death lust", "beast roar",
                         "bolt storm", "maziodyne"}},
        {"Mara", {"diarahan", "dismal tune", "hades blast", "dekaja", "mazanma", "marin karin",
                  "makajamon", "hell thrust"}},
        {"BlackFrost", {"mamudoon", "mabufudyne", "bufudyne", "berserk", "diarama"}},
        {"Futomimi", {"war cry", "focus", "lunge", "dormina"}},
        {"Trumpeter", {"holy melody", "evil melody", "dekaja", "makakaja", "megidolaon", "maragidyne",
                       "mabufudyne", "maziodyne", "mazandyne"}},
        {"Surt", {"beast eye", "dekunda", "retaliate", "hellfire", "ragnarok", "tempest", "hell thrust"}},
        {"Mada", {"beast eye", "dekunda", "debilitate", "agidyne", "intoxicate", "hades blast", "gathering"}},
        {"Mot", {"beast eye", "dekunda", "makakaja", "avenge", "megidolaon", "mazandyne", "tempest", "diarama"}},
        {"Mitra", {"dragon eye", "debilitate", "holy wrath", "mudoon", "mamudoon", "hamaon", "mahamaon", "megidola"}},
        {"Samael", {"beast eye", "dekaja", "dekunda", "rakukaja", "god's curse", "retaliate",
                    "maragidyne", "megidola", "megidolaon"}},
        {"BaalAvatar", {"beast eye", "bael's bane", "mahamaon", "holy wrath", "radiance", "megidola"}},
        {"Beelzebub", {"death flies", "dekunda", "dekaja", "focus", "mazanma", "mazionga",
                      "mazandyne", "maziodyne", "megidolaon"}},
        {"Metatron", {"dekaja", "dekunda", "debilitate", "mahamaon", "tarukaja", "makakaja",
                      "fire of sinai", "megidolaon", "holy wrath"}},
        {"Zouchouten", {"dragon eye", "beast eye", "tarunda", "rakunda", "tarukaja", "makakaja",
                        "rakukaja", "focus", "ziodyne", "maziodyne", "bolt storm", "megidolaon", "life drain"}},
        {"Koumokuten", {"dragon eye", "focus", "deathbound", "berserk", "makakaja", "rakukaja",
                        "rakunda", "megidolaon", "zandyne", "mazandyne", "wind cutter"}},
        {"Jikokuten", {"dragon eye", "beast eye", "tetrakarn", "focus", "tarukaja", "makakaja",
                       "rakukaja", "tarunda", "bufudyne", "mabufudyne", "glacial blast", "megidolaon", "rakunda"}}
    };
    return guideKits.value(id);
}

inline QString standardBossSkillSource(const QString &skill) {
    static const QHash<QString, QString> sources{
        {"maragi", "JackOLantern"}, {"agilao", "JackOLantern"}, {"maragion", "Baphomet"}, {"agidyne", "Dakini"},
        {"mazan", "Sudama"}, {"zanma", "KoppaTengu"}, {"mazanma", "FuuKi"}, {"zandyne", "Luvah"},
        {"mudo", "Eligor"}, {"mamudo", "Loa"}, {"deathtouch", "Preta"},
        {"tempest", "Dionysus"}, {"mana drain", "BlackOoze"}, {"rakukaja", "Eligor"},
        {"tarukaja", "AraMitama"}, {"makakaja", "Baphomet"}, {"rakunda", "Inugami"}, {"tarunda", "Blob"},
        {"heat wave", "Berith"}, {"stasis blade", "Raphael"}, {"guillotine", "Yaksini"},
        {"dormina", "Lachesis"}, {"retaliate", "Titan"}, {"diarama", "Archangel"}, {"mudoon", "Kaiwan"},
        {"hamaon", "Power"}, {"maragidyne", "Efreet"}, {"megidola", "Uriel"}, {"megidolaon", "Mot"},
        {"life drain", "Incubus"}, {"wind cutter", "RedRider"}, {"tetrakarn", "Raphael"},
        {"deathbound", "Flauros"}, {"berserk", "Troll"}, {"focus", "Matador"}, {"thunderclap", "Bishamonten"},
        {"bolt storm", "MotherHarlot"}, {"bufudyne", "Baihu"}, {"mabufudyne", "BlackFrost"},
        {"glacial blast", "BlackRider"}, {"maziodyne", "Gabriel"}, {"ziodyne", "Gabriel"},
        {"mazandyne", "Mot"}, {"sukukaja", "Aquans"}, {"panic voice", "Inugami"},
        {"blight", "Gabriel"}, {"toxic cloud", "Nozuchi"}
    };
    return sources.value(skill);
}

inline QString crossoverBossSignature(const QString &id) {
    static const QHash<QString, QString> signatures{
        {"EnderDragon", "bafo do fim"}, {"MasterHand", "mao esmagadora"},
        {"Cyberdemon", "lanca-foguetes infernal"}, {"SpiderMastermind", "rajada mecanica"}
    };
    return signatures.value(id);
}

inline QMap<QString, QJsonObject> bossAppearanceSkills(const QString &id, int appearance = 0) {
    const QJsonObject beastEye{{"effect", "pressTurn"}, {"target", "self"}, {"halfIcons", 2}, {"cost", 1}};
    const QJsonObject dragonEye{{"effect", "pressTurn"}, {"target", "self"}, {"halfIcons", 4}, {"cost", 1}};
    const QJsonObject dekunda{{"effect", "clearNegative"}, {"target", "allies"}, {"cost", 10}};
    const QJsonObject dekaja{{"effect", "clearPositive"}, {"target", "enemies"}, {"cost", 10}};
    const QJsonObject provoke{{"effect", "stage"}, {"target", "enemies"}, {"stage", "defense"},
        {"delta", -1}, {"provoke", true}, {"restoreSelfMp", 30}, {"cost", 0}};
    const QJsonObject hellThrust{{"element", "physical"}, {"effect", "damage"}, {"power", 2.15},
        {"physical", true}, {"hpPercent", 12}, {"target", "enemy"}, {"cost", 0}};
    if (id == QStringLiteral("Aciel"))
        return {
            {QStringLiteral("dragon eye"), dragonEye}, {QStringLiteral("dekunda"), dekunda},
            {QStringLiteral("dekaja"), dekaja},
            {QStringLiteral("sol niger"), {{"effect", "damage"}, {"element", "almighty"},
                {"target", "enemies"}, {"leaveHp", 1}, {"ignoreEvasion", true}, {"cost", 1}}}
        };
    if (id == QStringLiteral("Skadi"))
        return {{QStringLiteral("dragon eye"), dragonEye}, {QStringLiteral("dekunda"), dekunda},
            {QStringLiteral("dekaja"), dekaja}};
    if (id == QStringLiteral("Girimekhala"))
        return {{QStringLiteral("dekunda"), dekunda}, {QStringLiteral("beast eye"), beastEye}};
    if (id == QStringLiteral("Albion"))
        return {{QStringLiteral("conjuration"), {{"effect", "revive"}, {"target", "ally"}, {"reviveRate", 1.0},
            {"priorityRevive", true}, {"cost", 0},
            {"reviveSpecies", QJsonArray{"Luvah", "Urizen", "Tharmus", "Urthona"}}}}};
    if (id == QStringLiteral("Samael"))
        return {
            {QStringLiteral("beast eye"), beastEye}, {QStringLiteral("dekunda"), dekunda}, {QStringLiteral("dekaja"), dekaja},
            {QStringLiteral("god's curse"), {{"effect", "status"}, {"element", "almighty"}, {"target", "enemies"},
                {"statuses", QJsonArray{"sleep", "panic", "bind", "charm", "stun"}}, {"chance", 100}, {"cost", 1}}}
        };
    if (id == QStringLiteral("Eligor"))
        return {
            {QStringLiteral("beast eye"), beastEye},
            {QStringLiteral("gathering"), {{"effect", "summon"}, {"target", "self"},
                {"summons", QJsonArray{"Dis", "Yaka", "Incubus"}}, {"cost", 0}}},
            {QStringLiteral("rampage"), {{"effect", "damage"}, {"element", "physical"},
                {"physical", true}, {"target", "enemies"}, {"power", 1.0}, {"hits", 1},
                {"maxHits", 3}, {"baseAccuracy", 75}, {"cost", 0}}}
        };
    if (id == QStringLiteral("Zouchouten") || id == QStringLiteral("Jikokuten"))
        return {{QStringLiteral("dragon eye"), dragonEye}, {QStringLiteral("beast eye"), beastEye}};
    if (id == QStringLiteral("Koumokuten"))
        return {{QStringLiteral("dragon eye"), dragonEye}};
    if (id == QStringLiteral("BaalAvatar"))
        return {{QStringLiteral("bael's bane"), {{"effect", "flyTransformation"}, {"target", "enemy"},
            {"element", "curse"}, {"chance", 90}, {"duration", 2}, {"cost", 15}}}};
    if (id == QStringLiteral("Clotho"))
        return {
            {QStringLiteral("dekunda"), dekunda},
            {QStringLiteral("dia"), {{"effect", "heal"}, {"target", "ally"}, {"heal", 0.22}, {"cost", 3}}},
            {QStringLiteral("diarama"), {{"effect", "heal"}, {"target", "ally"}, {"heal", 0.5}, {"cost", 7}}},
            {QStringLiteral("media"), {{"effect", "heal"}, {"target", "allies"}, {"heal", 0.22}, {"cost", 12}}},
            {QStringLiteral("mediarama"), {{"effect", "heal"}, {"target", "allies"}, {"heal", 0.5}, {"cost", 20}}},
            {QStringLiteral("marin karin"), {{"effect", "status"}, {"target", "enemy"}, {"status", "charm"},
                {"chance", 60}, {"cost", 5}}}
        };
    if (id == QStringLiteral("Lachesis"))
        return {{QStringLiteral("tarukaja"), {{"effect", "stage"}, {"target", "allies"},
            {"stage", "attack"}, {"delta", 1}, {"cost", 12}}}};
    if (id == QStringLiteral("Uriel"))
        return {
            {QStringLiteral("beast eye"), beastEye},
            {QStringLiteral("prominence"), {{"element", "fire"}, {"effect", "damage"}, {"target", "random"},
                {"power", 1.45}, {"hits", 3}, {"cost", 30}}}
        };
    if (id == QStringLiteral("Gabriel"))
        return {{QStringLiteral("holy wrath"), {{"effect", "damage"}, {"element", "light"},
            {"target", "enemies"}, {"baseAccuracy", 85}, {"hpDamagePercent", 50},
            {"ignoreResistance", true}, {"cost", 36}}}};
    if (id == QStringLiteral("Raphael"))
        return {{QStringLiteral("diarahan"), {{"effect", "heal"}, {"target", "ally"}, {"heal", 1.0}, {"cost", 15}}}};
    if (id == QStringLiteral("Atropos")) {
        const auto spell = [](const QString &element, bool area, double power) {
            QJsonObject skill{{"element", element}, {"effect", "damage"}, {"power", power},
                {"baseAccuracy", 100}, {"target", area ? "enemies" : "enemy"}, {"cost", area ? 15 : 6}};
            if (element == "ice" || element == "elec") {
                skill["status"] = element == "ice" ? QStringLiteral("freeze") : QStringLiteral("shock");
                skill["chance"] = area ? 12 : 25;
            }
            return skill;
        };
        return {
            {QStringLiteral("agilao"), spell("fire", false, 1.55)},
            {QStringLiteral("bufula"), spell("ice", false, 1.55)},
            {QStringLiteral("zionga"), spell("elec", false, 1.45)},
            {QStringLiteral("zanma"), spell("force", false, 1.55)},
            {QStringLiteral("maragion"), spell("fire", true, 1.45)},
            {QStringLiteral("mabufula"), spell("ice", true, 1.55)},
            {QStringLiteral("mazionga"), spell("elec", true, 1.45)},
            {QStringLiteral("mazanma"), spell("force", true, 1.3333)}
        };
    }
    if (id == QStringLiteral("KinKi"))
        return {
            {QStringLiteral("dragon eye"), dragonEye}, {QStringLiteral("beast eye"), beastEye},
            {QStringLiteral("dekunda"), dekunda},
            {QStringLiteral("blight"), {{"element", "physical"}, {"effect", "damage"}, {"power", 0.7333},
                {"physical", true}, {"hpPercent", 36}, {"target", "enemies"}, {"baseAccuracy", 91},
                {"baseCritical", 36}, {"status", "poison"}, {"chance", 20}, {"cost", 0}}},
            {QStringLiteral("hell thrust"), hellThrust},
            {QStringLiteral("mighty gust"), {{"element", "force"}, {"effect", "damage"}, {"power", 1.2},
                {"physical", false}, {"target", "enemies"}, {"baseAccuracy", 100}, {"cost", 12}}},
            {QStringLiteral("heat wave"), {{"element", "physical"}, {"effect", "damage"}, {"power", 1.3},
                {"physical", true}, {"hpPercent", 10}, {"target", "enemies"}, {"cost", 0}}},
            {QStringLiteral("tarukaja"), {{"effect", "stage"}, {"stage", "attack"}, {"delta", 1}, {"target", "allies"}, {"cost", 12}}},
            {QStringLiteral("tarunda"), {{"effect", "stage"}, {"stage", "attack"}, {"delta", -1}, {"target", "enemies"}, {"cost", 12}}},
            {QStringLiteral("rakunda"), {{"effect", "stage"}, {"stage", "defense"}, {"delta", -1}, {"target", "enemies"}, {"cost", 12}}}
        };
    if (id == QStringLiteral("Bishamonten")) {
        if (appearance <= 0)
            return {
                {QStringLiteral("holy wrath"), {{"effect", "damage"}, {"element", "light"},
                    {"target", "enemies"}, {"baseAccuracy", 85}, {"hpDamagePercent", 50},
                    {"ignoreResistance", true}, {"cost", 36}}},
                {QStringLiteral("focus"), {{"effect", "focus"}, {"target", "self"}, {"cost", 5}}},
                {QStringLiteral("diarahan"), {{"effect", "heal"}, {"target", "ally"}, {"heal", 1.0}, {"cost", 15}}}
            };
        return {
            {QStringLiteral("dragon eye"), dragonEye},
            {QStringLiteral("dekaja"), {{"effect", "clearPositive"}, {"target", "enemies"}, {"cost", 10}}},
            {QStringLiteral("debilitate"), {{"effect", "stage"},
                {"stages", QJsonArray::fromStringList(QStringList{"attack", "defense", "accuracy"})},
                {"delta", -1}, {"target", "enemies"}, {"cost", 48}}},
            {QStringLiteral("tempest"), {{"element", "physical"}, {"effect", "damage"}, {"power", 1.0333},
                {"target", "enemies"}, {"physical", true}, {"baseAccuracy", 70}, {"baseCritical", 30},
                {"cost", 0}, {"hpPercent", 25}}},
            {QStringLiteral("tarukaja"), {{"effect", "stage"}, {"target", "allies"}, {"stage", "attack"}, {"delta", 1}, {"cost", 12}}},
            {QStringLiteral("makakaja"), {{"effect", "stage"}, {"target", "allies"}, {"stage", "magic"}, {"delta", 1}, {"cost", 12}}},
            {QStringLiteral("hellfire"), {{"element", "fire"}, {"effect", "damage"}, {"power", 1.6667},
                {"target", "enemies"}, {"physical", false}, {"baseAccuracy", 100}, {"hits", 1}, {"maxHits", 4}, {"cost", 18}}},
            {QStringLiteral("agidyne"), {{"element", "fire"}, {"effect", "damage"}, {"power", 2.1},
                {"target", "enemy"}, {"physical", false}, {"baseAccuracy", 100}, {"cost", 10}}},
            {QStringLiteral("maragidyne"), {{"element", "fire"}, {"effect", "damage"}, {"power", 2.1},
                {"target", "enemies"}, {"physical", false}, {"baseAccuracy", 100}, {"cost", 25}}},
            {QStringLiteral("megidolaon"), {{"element", "almighty"}, {"effect", "damage"}, {"power", 2.7},
                {"target", "enemies"}, {"physical", false}, {"baseAccuracy", 100}, {"cost", 50}}}
        };
    }
    if (id == QStringLiteral("Dante")) {
        return {
            {QStringLiteral("provoke"), provoke},
            {QStringLiteral("bullet time"), {{"displayName", "Bullet Time"}, {"animationSkill", "twosome time"},
                {"element", "physical"}, {"effect", "damage"}, {"power", 0.8333}, {"target", "enemies"},
                {"physical", true}, {"baseAccuracy", 100}, {"baseCritical", 4},
                {"status", "panic"}, {"chance", 30}, {"cost", 10}}}
        };
    }
    if (id == QStringLiteral("RaidouKuzunohaXIV")) {
        return {
            {QStringLiteral("provoke"), provoke},
            {QStringLiteral("raptor guardian"), {{"effect", "clearNegative"}, {"target", "allies"}, {"cost", 10}}},
            {QStringLiteral("tekisatsu"), {{"effect", "damage"}, {"element", "almighty"},
                {"target", "enemy"}, {"physical", true}, {"power", 1.2}, {"hpPercent", 12},
                {"baseAccuracy", 97}, {"baseCritical", 4}, {"deathChance", 40}, {"cost", 0}}}
        };
    }
    if (id == QStringLiteral("SuiKi"))
        return {
            {QStringLiteral("dragon eye"), dragonEye}, {QStringLiteral("beast eye"), beastEye},
            {QStringLiteral("ice breath"), {{"element", "ice"}, {"effect", "damage"}, {"power", 1.2},
                {"physical", false}, {"target", "enemies"}, {"hits", 1}, {"maxHits", 4}, {"cost", 12}}},
            {QStringLiteral("bufula"), {{"element", "ice"}, {"effect", "damage"}, {"power", 1.2},
                {"physical", false}, {"target", "enemy"}, {"baseAccuracy", 100}, {"cost", 8}, {"status", "freeze"}, {"chance", 10}}},
            {QStringLiteral("hell thrust"), hellThrust},
            {QStringLiteral("focus"), {{"effect", "focus"}, {"target", "self"}, {"cost", 5}}}
        };
    if (id == QStringLiteral("FuuKi"))
        return {
            {QStringLiteral("dragon eye"), dragonEye}, {QStringLiteral("beast eye"), beastEye},
            {QStringLiteral("hell thrust"), hellThrust},
            {QStringLiteral("mazan"), {{"element", "force"}, {"effect", "damage"}, {"power", 0.8}, {"target", "enemies"}, {"cost", 6}}},
            {QStringLiteral("zanma"), {{"element", "force"}, {"effect", "damage"}, {"power", 1.2}, {"target", "enemy"}, {"cost", 8}}},
            {QStringLiteral("makakaja"), {{"effect", "stage"}, {"stage", "magic"}, {"delta", 1}, {"target", "allies"}, {"cost", 12}}}
        };
    if (id == QStringLiteral("OngyoKi"))
        return {
            {QStringLiteral("dragon eye"), dragonEye}, {QStringLiteral("dekunda"), dekunda},
            {QStringLiteral("evil gaze"), {{"effect", "death"}, {"element", "curse"}, {"target", "enemy"},
                {"baseAccuracy", 35}, {"leaveHp", 1}, {"ignoreResistance", true}, {"cost", 8}}},
            {QStringLiteral("stasis blade"), {{"element", "physical"}, {"effect", "damage"}, {"power", 1.7667},
                {"target", "enemy"}, {"physical", true}, {"baseAccuracy", 60}, {"baseCritical", 40},
                {"status", "bind"}, {"chance", 65}, {"cost", 0}, {"hpPercent", 22}}},
            {QStringLiteral("tarukaja"), {{"effect", "stage"}, {"stage", "attack"}, {"delta", 1}, {"target", "allies"}, {"cost", 12}}},
            {QStringLiteral("sukukaja"), {{"effect", "stage"}, {"stage", "accuracy"}, {"delta", 1}, {"target", "allies"}, {"cost", 12}}},
            {QStringLiteral("replicate"), {{"effect", "replicate"}, {"target", "self"}, {"cost", 0}}}
        };
    if (id == QStringLiteral("Matador"))
        return {{QStringLiteral("beast eye"), beastEye}};
    if (id == QStringLiteral("Forneus"))
        return {
            {QStringLiteral("bufu"), {{"element", "ice"}, {"effect", "damage"}, {"power", 1.0},
                {"cost", 3}, {"target", "enemy"}, {"baseAccuracy", 100}, {"status", "freeze"}, {"chance", 20}}},
            {QStringLiteral("mabufu"), {{"element", "ice"}, {"effect", "damage"}, {"power", 1.0},
                {"cost", 8}, {"target", "enemies"}, {"baseAccuracy", 100}, {"status", "freeze"}, {"chance", 10}}},
            {QStringLiteral("icy death"), {{"element", "ice"}, {"effect", "damage"}, {"power", 1.0},
                {"cost", 16}, {"target", "enemies"}, {"baseAccuracy", 100}, {"status", "freeze"}, {"chance", 20}}}
        };
    if (id == QStringLiteral("Daisoujou"))
        return {
            {QStringLiteral("startle"), {{"effect", "pressTurn"}, {"target", "self"}, {"halfIcons", 3}, {"cost", 1}}},
            {QStringLiteral("meditation"), {{"effect", "damage"}, {"element", "almighty"}, {"target", "enemy"},
                {"power", 1.0}, {"baseAccuracy", 100}, {"ignoreResistance", true},
                {"hpDrain", 1.0}, {"mpDrain", 1.0}, {"cost", 10}}},
            {QStringLiteral("preach"), {{"effect", "damage"}, {"element", "mind"}, {"target", "enemies"},
                {"power", .67}, {"secondaryStatuses", QJsonArray{"sleep", "panic", "charm"}},
                {"baseAccuracy", 100}, {"chance", 40}, {"cost", 15}}}
        };
    if (id == QStringLiteral("MotherHarlot"))
        return {{QStringLiteral("dragon eye"), {{"effect", "pressTurn"}, {"target", "self"},
            {"halfIcons", 4}, {"cost", 1}}}};
    if (id == QStringLiteral("Ose"))
        return {
            {QStringLiteral("heat wave"), {{"element", "physical"}, {"effect", "damage"}, {"power", 1.3},
                {"physical", true}, {"hpPercent", 10}, {"target", "enemies"}, {"cost", 0}}},
            {QStringLiteral("sukukaja"), {{"effect", "stage"}, {"stage", "accuracy"}, {"delta", 1},
                {"target", "allies"}, {"cost", 12}}},
            {QStringLiteral("tetrakarn"), {{"effect", "barrier"}, {"barrier", "physical"},
                {"target", "allies"}, {"cost", 45}}}
        };
    if (id == QStringLiteral("HellBiker"))
        return {
            {QStringLiteral("dekunda"), {{"effect", "clearNegative"}, {"target", "allies"}, {"cost", 10}}},
            {QStringLiteral("hell throttle"), {{"effect", "pressTurn"}, {"target", "self"},
                {"halfIcons", 3}, {"cost", 1}}}
        };
    if (id == QStringLiteral("Mizuchi"))
        return {
            {QStringLiteral("dekunda"), {{"effect", "clearNegative"}, {"target", "allies"}, {"cost", 10}}},
            {QStringLiteral("bufu"), {{"element", "ice"}, {"effect", "damage"}, {"power", 0.7},
                {"physical", false}, {"target", "enemy"}, {"baseAccuracy", 100}, {"cost", 3}}},
            {QStringLiteral("mabufu"), {{"element", "ice"}, {"effect", "damage"}, {"power", 0.7},
                {"physical", false}, {"target", "enemies"}, {"baseAccuracy", 100}, {"cost", 8}}},
            {QStringLiteral("bufudyne"), {{"element", "ice"}, {"effect", "damage"}, {"power", 2.1},
                {"physical", false}, {"target", "enemy"}, {"baseAccuracy", 100}, {"cost", 10}}},
            {QStringLiteral("mabufudyne"), {{"element", "ice"}, {"effect", "damage"}, {"power", 1.8},
                {"physical", false}, {"target", "enemies"}, {"baseAccuracy", 100}, {"cost", 25}}},
            {QStringLiteral("glacial blast"), {{"element", "ice"}, {"effect", "damage"}, {"power", 1.4},
                {"physical", true}, {"target", "enemies"}, {"baseAccuracy", 90}, {"cost", 0},
                {"hpPercent", 18}}},
            {QStringLiteral("mirage"), {{"effect", "status"}, {"status", "panic"}, {"chance", 30},
                {"baseAccuracy", 100}, {"target", "enemies"}, {"cost", 16}}}
        };
    if (id == QStringLiteral("Surt"))
        return {
            {QStringLiteral("beast eye"), {{"effect", "pressTurn"}, {"target", "self"},
                {"halfIcons", 2}, {"cost", 1}}},
            {QStringLiteral("dekunda"), {{"effect", "clearNegative"}, {"target", "allies"}, {"cost", 10}}},
            {QStringLiteral("hell thrust"), {{"element", "physical"}, {"effect", "damage"}, {"power", 2.15},
                {"physical", true}, {"hpPercent", 12}, {"target", "enemy"}, {"cost", 0}}}
        };
    if (id == QStringLiteral("Mada"))
        return {
            {QStringLiteral("beast eye"), {{"effect", "pressTurn"}, {"target", "self"},
                {"halfIcons", 2}, {"cost", 1}}},
            {QStringLiteral("gathering"), {{"displayName", "Gathering"}, {"effect", "summon"},
                {"target", "self"}, {"summon", "Pazuzu"}, {"count", 1}, {"cost", 0}}}
        };
    if (id == QStringLiteral("Mot"))
        return {
            {QStringLiteral("beast eye"), {{"effect", "pressTurn"}, {"target", "self"},
                {"halfIcons", 2}, {"cost", 1}}},
            {QStringLiteral("avenge"), {{"effect", "passive"}, {"counterMultiplier", 2.0}, {"cost", 0}}}
        };
    if (id == QStringLiteral("Mitra"))
        return {
            {QStringLiteral("dragon eye"), {{"effect", "pressTurn"}, {"target", "self"},
                {"halfIcons", 4}, {"cost", 1}}},
            {QStringLiteral("holy wrath"), {{"effect", "damage"}, {"element", "light"},
                {"target", "enemies"}, {"baseAccuracy", 85}, {"hpDamagePercent", 50},
                {"ignoreResistance", true}, {"cost", 36}}}
        };
    if (id == QStringLiteral("Noah"))
        return {
            {QStringLiteral("aurora"), {{"effect", "affinityShift"}, {"target", "allies"},
                {"duration", 3}, {"cost", 1}}},
            {QStringLiteral("domination"), {{"effect", "status"}, {"status", "charm"},
                {"chance", 30}, {"baseAccuracy", 100}, {"target", "enemies"}, {"cost", 20},
                {"bossPhase", 1}}}
        };
    if (id == QStringLiteral("Kagutsuchi"))
        return {
            {QStringLiteral("dragon eye"), {{"effect", "pressTurn"}, {"target", "self"},
                {"halfIcons", 4}, {"cost", 1}, {"bossPhase", 1}}},
            {QStringLiteral("phase shift"), {{"effect", "phaseShift"}, {"target", "self"},
                {"cost", 20}, {"bossPhase", 0}}}
        };
    if (id == QStringLiteral("Trumpeter"))
        return {{QStringLiteral("evil melody"), {{"displayName", "Evil Melody"}, {"effect", "death"},
            {"element", "almighty"}, {"target", "enemies"}, {"deathChance", 100},
            {"deathIgnoresAffinity", true}, {"conditional", false}, {"cost", 1}}}};
    if (id == QStringLiteral("Thor")) {
        if (appearance <= 0)
            return {
                {QStringLiteral("dekunda"), {{"effect", "clearNegative"}, {"target", "allies"}, {"cost", 10}}},
                {QStringLiteral("dekaja"), {{"effect", "clearPositive"}, {"target", "enemies"}, {"cost", 10}}},
                {QStringLiteral("mazio"), {{"element", "elec"}, {"effect", "damage"}, {"power", 0.8},
                    {"target", "enemies"}, {"physical", false}, {"baseAccuracy", 100}, {"cost", 6}}},
                {QStringLiteral("zionga"), {{"element", "elec"}, {"effect", "damage"}, {"power", 1.2},
                    {"target", "enemy"}, {"physical", false}, {"baseAccuracy", 100}, {"cost", 8}}},
                {QStringLiteral("mazionga"), {{"element", "elec"}, {"effect", "damage"}, {"power", 1.45},
                    {"target", "enemies"}, {"physical", false}, {"baseAccuracy", 100},
                    {"status", "shock"}, {"chance", 13}, {"cost", 15}}},
                {QStringLiteral("diarama"), {{"effect", "heal"}, {"target", "ally"}, {"cost", 7}, {"heal", 0.5}}}
            };
        return {
            {QStringLiteral("dragon eye"), {{"effect", "pressTurn"}, {"target", "self"}, {"halfIcons", 4}, {"cost", 1}}},
            {QStringLiteral("dekunda"), {{"effect", "clearNegative"}, {"target", "allies"}, {"cost", 10}}},
            {QStringLiteral("dekaja"), {{"effect", "clearPositive"}, {"target", "enemies"}, {"cost", 10}}},
            {QStringLiteral("tarukaja"), {{"effect", "stage"}, {"stage", "attack"}, {"delta", 1}, {"target", "allies"}, {"cost", 12}}},
            {QStringLiteral("makakaja"), {{"effect", "stage"}, {"stage", "magic"}, {"delta", 1}, {"target", "allies"}, {"cost", 12}}},
            {QStringLiteral("focus"), {{"effect", "focus"}, {"target", "self"}, {"cost", 5}}},
            {QStringLiteral("bolt storm"), {{"effect", "damage"}, {"element", "elec"}, {"power", 2.1667},
                {"physical", false}, {"baseAccuracy", 100}, {"hits", 1}, {"maxHits", 4},
                {"status", "shock"}, {"chance", 15}, {"target", "enemies"}, {"cost", 25}}},
            {QStringLiteral("hell thrust"), {{"effect", "damage"}, {"element", "physical"}, {"power", 2.15},
                {"physical", true}, {"hpPercent", 12}, {"target", "enemy"}, {"cost", 0}}},
            {QStringLiteral("guillotine"), {{"effect", "damage"}, {"element", "physical"}, {"power", 1.5667},
                {"physical", true}, {"hpPercent", 17}, {"baseAccuracy", 67}, {"baseCritical", 33},
                {"status", "stun"}, {"chance", 40}, {"target", "enemy"}, {"cost", 0}}}
        };
    }
    if (id == QStringLiteral("BlackFrost"))
        return {
            {QStringLiteral("bufudyne"), {{"element", "ice"}, {"effect", "damage"}, {"power", 2.1},
                {"cost", 10}, {"target", "enemy"}, {"baseAccuracy", 100},
                {"status", "freeze"}, {"chance", 30}}}
        };
    if (id == QStringLiteral("PaleRider"))
        return {
            {QStringLiteral("dragon eye"), dragonEye},
            {QStringLiteral("eternal rest"), {{"effect", "death"}, {"element", "mind"},
                {"target", "enemies"}, {"requiredStatus", "sleep"}, {"chance", 100},
                {"ignoreEvasion", true}, {"cost", 16}}},
            {QStringLiteral("pestilence"), {{"effect", "damage"}, {"element", "almighty"},
                {"target", "enemies"}, {"power", 1.6667}, {"baseAccuracy", 100},
                {"instantDefeatStatus", "poison"}, {"cost", 16}}},
            {QStringLiteral("call evil"), {{"displayName", "Call Evil"}, {"effect", "summon"},
                {"target", "self"}, {"summon", "Loa"}, {"count", 2}, {"cost", 0},
                {"encounterOpening", true}, {"summonHp", 414}, {"summonMp", 225}}}
        };
    if (id == QStringLiteral("WhiteRider"))
        return {
            {QStringLiteral("dragon eye"), dragonEye},
            {QStringLiteral("god's bow"), {{"effect", "death"}, {"element", "light"}, {"target", "enemy"},
                {"ignoreEvasion", true}, {"chance", 100}, {"cost", 20}}},
            {QStringLiteral("summon angel"), {{"displayName", "Summon Angel"}, {"effect", "summon"},
                {"target", "self"}, {"summon", "Virtue"}, {"count", 2}, {"cost", 0},
                {"encounterOpening", true}, {"summonHp", 400}, {"summonMp", 174}}}
        };
    if (id == QStringLiteral("RedRider"))
        return {
            {QStringLiteral("dragon eye"), dragonEye},
            {QStringLiteral("terrorblade"), {{"element", "physical"}, {"effect", "damage"},
                {"power", 1.0}, {"target", "random"}, {"physical", true}, {"hits", 1}, {"maxHits", 5},
                {"baseAccuracy", 97}, {"baseCritical", 4}, {"status", "panic"}, {"chance", 30}, {"cost", 10}}},
            {QStringLiteral("summon soldier"), {{"displayName", "Summon Soldier"}, {"effect", "summon"},
                {"target", "self"}, {"summon", "Power"}, {"count", 2}, {"cost", 0},
                {"encounterOpening", true}, {"summonHp", 320}, {"summonMp", 126}}}
        };
    if (id == QStringLiteral("BlackRider"))
        return {
            {QStringLiteral("dragon eye"), dragonEye},
            {QStringLiteral("dekaja"), dekaja},
            {QStringLiteral("soul divide"), {{"element", "curse"}, {"effect", "damage"},
                {"target", "enemies"}, {"hpDamagePercent", 50}, {"baseAccuracy", 100},
                {"status", "mute"}, {"chance", 30}, {"cost", 30}}},
            {QStringLiteral("call souls"), {{"displayName", "Call Souls"}, {"effect", "summon"},
                {"target", "self"}, {"summon", "Legion"}, {"count", 2}, {"cost", 0},
                {"encounterOpening", true}, {"summonHp", 546}, {"summonMp", 180}}}
        };
    if (id == QStringLiteral("Metatron"))
        return {
            {QStringLiteral("dekunda"), {{"effect", "clearNegative"}, {"target", "allies"}, {"cost", 10}}},
            {QStringLiteral("dekaja"), {{"effect", "clearPositive"}, {"target", "enemies"}, {"cost", 10}}}
        };
    if (id != QStringLiteral("Beelzebub")) return {};
    return {
        {QStringLiteral("death flies"), {{"displayName", "Death Flies"}, {"effect", "death"},
            {"element", "curse"}, {"target", "enemies"}, {"baseAccuracy", 90},
            {"chance", 100}, {"cost", 0}, {"conditional", false}}},
        {QStringLiteral("dekunda"), {{"effect", "clearNegative"}, {"target", "allies"}, {"cost", 10}}},
        {QStringLiteral("dekaja"), {{"effect", "clearPositive"}, {"target", "enemies"}, {"cost", 10}}},
        {QStringLiteral("focus"), {{"effect", "focus"}, {"target", "self"}, {"cost", 5}}},
        {QStringLiteral("mazanma"), {{"element", "force"}, {"effect", "damage"}, {"power", 1.3333},
            {"target", "enemies"}, {"physical", false}, {"baseAccuracy", 100}, {"cost", 15}}},
        {QStringLiteral("mazionga"), {{"element", "elec"}, {"effect", "damage"}, {"power", 1.45},
            {"target", "enemies"}, {"physical", false}, {"baseAccuracy", 100},
            {"status", "shock"}, {"chance", 13}, {"cost", 15}}},
        {QStringLiteral("mazandyne"), {{"element", "force"}, {"effect", "damage"}, {"power", 2.0},
            {"target", "enemies"}, {"physical", false}, {"baseAccuracy", 100}, {"cost", 25}}}
    };
}

} // namespace dsp::simulation
