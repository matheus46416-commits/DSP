#include "Core.h"
#include "SimulationPolicies.h"
#include <QCoreApplication>
#include <iostream>

static void check(bool ok, const char *message) {
    if (!ok) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

static std::function<quint32(quint32)> rollFor(quint32 seed) {
    auto state = std::make_shared<quint32>(seed);
    return [state](quint32 upper) {
        *state = *state * 1664525u + 1013904223u;
        return upper == 0 ? 0u : *state % upper;
    };
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    dsp::DemonCatalog catalog;
    QString error;
    check(catalog.load(QStringLiteral(DSP_SOURCE_DIR) + "/catalog/demons.json", &error),
          "active catalog loads for deterministic battle sample");
    const QStringList teamA{"JackFrost", "Slime", "Pixie", "Shikigami"};
    const QStringList teamB{"JackFrost", "Slime", "Pixie", "Shikigami"};
    constexpr int sampleCount = 32;
    int winsA = 0, winsB = 0, completed = 0;
    qint64 actionsTotal = 0, hpRemainingPercent = 0, mpRemainingPercent = 0;
    for (int sample = 0; sample < sampleCount; ++sample) {
        const quint32 seed = 0x103u + quint32(sample) * 0x104u;
        dsp::DemonManager manager(catalog);
        manager.limit = 8;
        QStringList a, b;
        for (const auto &name : teamA) a << manager.summon(name, {});
        for (const auto &name : teamB) b << manager.summon(name, {});
        const auto &speedSide = sample % 2 == 0 ? a : b;
        for (const auto &id : speedSide) manager.instances[id].stats.speed += 10;
                auto rng = rollFor(seed);
        dsp::TeamBattleController battle(manager, catalog, [rng](quint32 upper) mutable { return rng(upper); });
        check(battle.start(a, b, &error), "seeded battle sample starts");
        int actions = 0;
        for (int tick = 0; tick < 2400 && (battle.active() || battle.busy()); ++tick) {
            if (battle.active() && !battle.busy())
                actions += !battle.step().actor.isEmpty();
            manager.advance(2.5);
            battle.advance();
        }
        check(!battle.active() && !battle.result().isEmpty(), "seeded encounter resolves before action limit");
        check(actions > 0 && actions < 2400, "encounter makes progress without an action-loop lock");
        if (battle.result().startsWith("Time A")) ++winsA;
        else if (battle.result().startsWith("Time B")) ++winsB;
        else check(false, "encounter ends with a team result");
        for (const auto &id : a + b) {
            const auto it = manager.instances.constFind(id);
            if (it == manager.instances.cend()) continue;
            const auto *definition = catalog.find(it->species);
            check(definition != nullptr, "surviving campaign member keeps a catalog profile");
            hpRemainingPercent += 100LL * std::max(0, it->stats.hp) / std::max(1, it->maxHp(*definition));
            mpRemainingPercent += 100LL * std::max(0, it->stats.mp) / std::max(1, it->maxMp(*definition));
        }
        actionsTotal += actions;
        ++completed;
    }
    std::cout << "battle-sample seeds=" << completed << " teamA_wins=" << winsA
              << " teamB_wins=" << winsB << " mean_actions=" << (actionsTotal / completed)
              << " survivor_hp_percent_sum=" << hpRemainingPercent
              << " survivor_mp_percent_sum=" << mpRemainingPercent << '\n';
    check(completed == sampleCount && winsA + winsB == completed,
          "all fixed-seed battle samples finish");
    check(winsA >= sampleCount / 4 && winsB >= sampleCount / 4,
          "symmetric parties with balanced initiative samples do not produce a one-sided sweep");

    // Use the actual fresh-campaign party. Jack Frost is not available before
    // a boss checkpoint, and the opening opponents must come from Hospital A05.
    constexpr int openingEncountersPerRun = 4;
    int completedCampaigns = 0, campaignEncounters = 0;
    qint64 campaignActions = 0, campaignXp = 0;
    const auto competentOpeningChoice = [&](const dsp::TeamBattleController &battle,
                                             const dsp::DemonManager &manager) {
        const auto actor = battle.currentActor();
        const auto *attacker = catalog.find(manager.instances.value(actor).species);
        const auto moves = battle.manualMoves();
        dsp::CombatChoice best{"pass", actor};
        double bestScore = -1.;
        for (auto it = moves.cbegin(); it != moves.cend(); ++it) {
            if (it.key() == "pass") continue;
            const auto skill = attacker->skillDetails.value(it.key()).toObject();
            const auto effect = skill.value("effect").toString("damage");
            if (effect == "heal") {
                for (const auto &target : it.value()) {
                    const auto &unit = manager.instances.value(target);
                    const auto *definition = catalog.find(unit.species);
                    const int maximum = unit.maxHp(*definition);
                    const int missing = maximum - unit.stats.hp;
                    if (maximum <= 0 || double(unit.stats.hp) / maximum > 0.65 || missing <= 0) continue;
                    const int amount = dsp::simulation::healingAmount(maximum,
                        manager.instances.value(actor).stats.magic, skill.value("heal").toDouble());
                    const double score = 1.25 + double(std::min(missing, amount)) / maximum;
                    if (score > bestScore) {
                        bestScore = score;
                        best = {it.key(), target};
                    }
                }
                continue;
            }
            if (effect != "damage") continue;
            const double power = skill.value("power").toDouble(it.key() == "physical" ? 1. : 0.);
            const auto element = skill.value("element").toString("physical");
            for (const auto &target : it.value()) {
                const auto *defender = catalog.find(manager.instances.value(target).species);
                const double multiplier = defender->affinities.value(element, 1.);
                const double score = power * multiplier - skill.value("cost").toDouble() * 0.002;
                if (score > bestScore) {
                    bestScore = score;
                    best = {it.key(), target};
                }
            }
        }
        return best;
    };
    for (int run = 0; run < 8; ++run) {
        dsp::DemonManager manager(catalog);
        manager.limit = 16;
        QStringList party;
        party << manager.summon("DemiFiend", {}) << manager.summon("Pixie", {});
        check(party.size() == 2 && manager.instances.value(party[0]).species == "DemiFiend" &&
              manager.instances.value(party[1]).species == "Pixie",
              "campaign sample uses only the protagonist and the requested starter Pixie");
        for (const auto &id : party) manager.instances[id].tactic = "manual";
        const quint32 campaignSeed = 0xc001u + quint32(run) * 0x101u;
        auto rng = rollFor(campaignSeed);
        bool survivesCampaign = true;
        for (int wave = 0; wave < openingEncountersPerRun; ++wave) {
            int demiFiendLevel = 1;
            for (const auto &id : party)
                if (manager.instances.contains(id) && manager.instances.value(id).species == "DemiFiend")
                    demiFiendLevel = manager.instances.value(id).stats.level;
            const auto candidateSpecies = dsp::simulation::encounterSpecies(
                catalog, catalog.ids(), demiFiendLevel, 0);
            check(!candidateSpecies.isEmpty(), "actual opening stage has eligible encounter species");
            const int count = dsp::simulation::encounterGroupSize(demiFiendLevel, 4, rng(4));
            const auto encounterNames = dsp::simulation::encounterParty(catalog, catalog.ids(),
                demiFiendLevel, count, [&rng](quint32 upper) { return rng(upper); }, 0);
            check(!encounterNames.isEmpty() && std::all_of(encounterNames.begin(), encounterNames.end(),
                  [&](const auto &name) { return catalog.encounterStage(name) == 0; }),
                  "opening campaign uses the production regional encounter policy");
            QStringList enemies;
            for (const auto &name : encounterNames) enemies << manager.summon(name, {});
            dsp::TeamBattleController battle(manager, catalog,
                [rng](quint32 upper) mutable { return rng(upper); });
            check(enemies.size() == encounterNames.size() && enemies.size() <= count,
                  "generated encounter respects the production requested group size");
            check(battle.start(party, enemies, &error), "progressive campaign wave starts");
            int actions = 0;
            for (int tick = 0; tick < 2400 && (battle.active() || battle.busy()); ++tick) {
                if (battle.active() && !battle.busy())
                    actions += !battle.step(battle.awaitingManual()
                        ? std::optional<dsp::CombatChoice>{competentOpeningChoice(battle, manager)}
                        : std::nullopt).actor.isEmpty();
                manager.advance(2.5);
                battle.advance();
            }
            check(!battle.active() && !battle.result().isEmpty() && actions > 0 && actions < 2400,
                  "campaign wave resolves with a bounded number of actions");
            campaignActions += actions;
            ++campaignEncounters;
            for (const auto &id : party) {
                const auto unit = manager.instances.constFind(id);
                if (unit != manager.instances.cend()) campaignXp += unit->experience;
            }
            if (!battle.result().startsWith("Time A")) {
                std::cerr << "campaign defeat seed=" << campaignSeed << " wave=" << wave
                          << " encounter=" << encounterNames.join(',').toStdString()
                          << " result=" << battle.result().toStdString();
                for (const auto &id : party)
                    if (manager.instances.contains(id)) {
                        const auto &unit = manager.instances.value(id);
                        std::cerr << " party=" << unit.species.toStdString() << ':' << unit.stats.level
                                  << '/' << unit.stats.hp << '/' << unit.stats.mp;
                    }
                std::cerr << '\n';
                survivesCampaign = false;
                break;
            }
            // The production simulation schedules ordinary random encounters
            // no sooner than two minutes apart. Apply the real outside-battle
            // recovery policy for that interval; the old fixture skipped it.
            dsp::simulation::recover(manager, catalog, 120.0,
                [](const QString &) { return false; }, [](const QString &) {});
            party.removeIf([&](const auto &id) {
                return !manager.instances.contains(id) || manager.instances.value(id).stats.hp <= 0;
            });
            if (party.isEmpty()) {
                survivesCampaign = false;
                break;
            }
        }
        completedCampaigns += survivesCampaign;
    }
    std::cout << "micro-campaign runs=8 encounters=" << campaignEncounters
              << " completed=" << completedCampaigns
              << " mean_actions=" << (campaignEncounters ? campaignActions / campaignEncounters : 0)
              << " accumulated_xp_observed=" << campaignXp << '\n';
    check(campaignEncounters >= 8 && campaignEncounters <= sampleCount * openingEncountersPerRun,
          "campaign samples terminate rather than softlock");
    check(hpRemainingPercent > 0 && mpRemainingPercent > 0 &&
              hpRemainingPercent <= sampleCount * 800 && mpRemainingPercent <= sampleCount * 800,
          "battle sample records bounded surviving HP and MP resources");
    check(completedCampaigns > 0,
          "at least one fixed-seed progression path reaches the end of the sample campaign");
    return 0;
}
