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

    const QStringList campaignParty{"DemiFiend", "JackFrost", "Pixie"};
    const QStringList waves{"Pixie", "Preta", "Kodama", "Shikigami"};
    int completedCampaigns = 0, campaignEncounters = 0;
    qint64 campaignActions = 0, campaignXp = 0;
    for (int run = 0; run < 8; ++run) {
        dsp::DemonManager manager(catalog);
        manager.limit = 16;
        QStringList party;
        for (const auto &name : campaignParty) party << manager.summon(name, {});
        auto rng = rollFor(0xc001u + quint32(run) * 0x101u);
        bool survivesCampaign = true;
        for (int wave = 0; wave < waves.size(); ++wave) {
            QStringList enemies{manager.summon(waves[wave], {})};
            dsp::TeamBattleController battle(manager, catalog,
                [rng](quint32 upper) mutable { return rng(upper); });
            int demiFiendLevel = 1;
            for (const auto &id : party)
                if (manager.instances.contains(id) && manager.instances.value(id).species == "DemiFiend")
                    demiFiendLevel = manager.instances.value(id).stats.level;
            check(enemies.size() == dsp::simulation::encounterGroupSize(demiFiendLevel, 4, 0),
                  "micro-campaign encounter quantity follows Demi-Fiend level policy");
            check(battle.start(party, enemies, &error), "progressive campaign wave starts");
            int actions = 0;
            for (int tick = 0; tick < 2400 && (battle.active() || battle.busy()); ++tick) {
                if (battle.active() && !battle.busy())
                    actions += !battle.step().actor.isEmpty();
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
                survivesCampaign = false;
                break;
            }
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
    check(campaignEncounters >= 8 && campaignEncounters <= 32,
          "campaign samples terminate rather than softlock");
    check(hpRemainingPercent > 0 && mpRemainingPercent > 0 &&
              hpRemainingPercent <= sampleCount * 800 && mpRemainingPercent <= sampleCount * 800,
          "battle sample records bounded surviving HP and MP resources");
    check(completedCampaigns > 0,
          "at least one fixed-seed progression path reaches the end of the sample campaign");
    return 0;
}
