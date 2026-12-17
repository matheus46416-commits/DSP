#include "Service.h"
#include <QApplication>
#include <cstdlib>
#include <cstdio>

namespace dsp {
static void check(bool ok, const char *message) {
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", message); std::exit(1); }
}
struct EffectDispatcherTestAccess {
    static void run() {
        Service s;
        check(s.catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/logic-test-fixture.json"), "catalog");
        const auto id = s.manager.summon("JackFrost", {10,20});
        check(!id.isEmpty(), "summon");
        auto &u = s.manager.instances[id];
        const int maxHp = u.maxHp(*s.catalog.find(u.species));
        int calls = 0, lo = -1, hi = -1;
        InteractionContext ctx{};
        ctx.randomInclusive = [&](int a, int b) { ++calls; lo=a; hi=b; return a; };
        auto apply = [&](EffectRequest e, qint64 now = 1000) {
            s.dispatchInteractionEffect(e, ctx, now, [](const QString &) {});
        };
        apply({InteractionEffect::Damage, "missing", 10, 10});
        check(!s.dirty && calls == 0, "missing target guard");
        u.removing = true;
        apply({InteractionEffect::Damage, id, 10, 10});
        check(!s.dirty && calls == 0, "removing target guard");
        u.removing = false;
        apply({InteractionEffect::Defense, id, 0, 0, 2., {}, false, "first"});
        check(s.dirty && s.interactionStatuses.count(id) == 1, "status insertion");
        apply({InteractionEffect::Defense, id, 0, 0, 1., {}, false, "second"});
        check(s.interactionStatuses.value(id).expires == 3000 && s.interactionStatuses.value(id).variant == "first", "short refresh preserves status");
        apply({InteractionEffect::Defense, id, 0, 0, 4.});
        check(s.interactionStatuses.value(id).expires == 5000, "long refresh");
        apply({InteractionEffect::Damage, id, 10, 10});
        check(u.stats.hp == maxHp-5 && calls == 1 && lo == 10 && hi == 10, "defense halves damage");
        apply({InteractionEffect::Heal, id, 100, 100});
        check(u.stats.hp == maxHp && calls == 2, "heal capped");
        apply({InteractionEffect::Heal, id, -5, -1});
        check(lo == 0 && hi == 0 && calls == 3, "random bounds clamped");
        s.dirty = false;
        apply({InteractionEffect::Freeze, id, 0, 0, 61.});
        check(!s.dirty && s.interactionStatuses.count(id) == 1, "invalid duration");
        s.infectionImmunity[id] = 2000;
        apply({InteractionEffect::Infection, id, 0, 0, 2.});
        check(!s.dirty && s.interactionStatuses.count(id) == 1, "infection immunity");
        apply({InteractionEffect::Carried, id, 0, 0, 2.});
        check(s.interactionStatuses.count(id) == 2, "carried status");
        s.dirty = false;
        apply({InteractionEffect::Carried, id});
        check(!s.dirty && s.interactionStatuses.count(id) == 1, "release preserves dirty semantics");
        apply({InteractionEffect::Knockback, id, 0, 0, 0., {40,50}, false, "sandbag-kick"});
        check(u.position == QPoint(40,50), "unconstrained displacement");
        apply({InteractionEffect::Damage, id, 100000, 100000});
        check(s.interactionFallen.contains(id) && s.interactionFallen.value(id).expires == 9000, "death record");
        check(s.interactionFallen.value(id).position == QPoint(40,50), "death position");
        s.manager.limit = s.manager.instances.size();
        s.dirty = false;
        apply({InteractionEffect::Revive, id});
        check(!s.dirty && s.interactionFallen.contains(id), "failed revive preserves record");
        ++s.manager.limit;
        apply({InteractionEffect::Revive, id});
        check(s.dirty && !s.interactionFallen.contains(id) && s.manager.instances.size() == 2, "successful revive");
    }
};
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    dsp::EffectDispatcherTestAccess::run();
}
