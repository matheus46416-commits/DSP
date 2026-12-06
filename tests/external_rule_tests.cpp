#include "interactions/ExternalRules.h"
#include "interactions/Pixie.h"
#include <memory>
#include <cstdlib>
#include <cstdio>
using namespace dsp;
static void check(bool ok) { if(!ok) { std::fputs("external rule mismatch\n",stderr); std::abort(); } }
int main() {
    for(const QString &species:{QString("Pixie"),QString("HighPixie")}) {
        QString error;
        QFile f(QStringLiteral(JACKFROST_SOURCE_DIR)+"/catalog/characters/"+species+".json"); check(f.open(QIODevice::ReadOnly));
        auto rule=parseExternalRule(QJsonDocument(QJsonDocument::fromJson(f.readAll()).object().value("externalInteraction").toObject()).toJson(),species,error);
        check(rule.has_value());
        auto a=std::make_unique<InteractionManager>(), b=std::make_unique<InteractionManager>();
        auto old=pixieInteraction(*a,species,species=="Pixie"?20:35), now=composeRule(*b,std::move(*rule));
        check(old.id==now.id && old.cooldownMs==now.cooldownMs && old.priority==now.priority);
        std::array actors{InteractionDemon{"actor",species,{0,0,20,20}},InteractionDemon{"near","Angel",{30,0,20,20}},InteractionDemon{"far","Angel",{500,0,20,20}}};
        InteractionContext c{actors,{}, {}, {}};
        std::vector<EffectRequest> x,y;
        check(old.canTrigger(c,actors[0]) && now.canTrigger(c,actors[0]));
        c.applyEffect=[&](const EffectRequest &e){x.push_back(e);}; old.update(c,actors[0],InteractionPhase::Running,0);
        c.applyEffect=[&](const EffectRequest &e){y.push_back(e);}; now.update(c,actors[0],InteractionPhase::Running,0);
        check(x.size()==1 && y.size()==1 && x[0].type==y[0].type && x[0].target==y[0].target && x[0].minimum==y[0].minimum && x[0].maximum==y[0].maximum);
        for(size_t i=0;i<a->particles.size();++i) {const auto &p=a->particles[i],&q=b->particles[i];check(p.kind==q.kind && p.position==q.position && p.velocity==q.velocity && p.remaining==q.remaining && p.color==q.color);}
        actors[1].body.moveTo(500,500); check(!old.canTrigger(c,actors[0]) && !now.canTrigger(c,actors[0]));
    }
    QString error;
    const QByteArray valid=R"({"version":1,"species":"Pixie","cooldown_ms":9000,"nearby":65,"padding":65,"behaviors":[{"type":"heal","amount":99}]})";
    auto modified=parseExternalRule(valid,"Pixie",error); check(modified.has_value() && std::get<HealBehavior>(modified->behaviors[0]).amount==99);
    for(auto pair:std::initializer_list<std::pair<const char*,const char*>>{std::pair<const char*,const char*>{"\"version\":1","\"version\":2"},{"\"amount\":99","\"amount\":-1"},{"\"heal\"","\"script\""},{"\"amount\":99","\"amount\":1.5"},{"\"padding\":65","\"padding\":65,\"extra\":1"}}) {auto bad=valid;bad.replace(pair.first,pair.second);check(!parseExternalRule(bad,"Pixie",error) && !error.isEmpty());}
    check(!parseExternalRule(valid,"HighPixie",error)); check(!parseExternalRule("{","Pixie",error));
    check(!parseExternalRule(QByteArray(65537,' '),"Pixie",error));
    check(!loadExternalRule(QStringLiteral(JACKFROST_SOURCE_DIR)+"/rules/nonexistent.json","Pixie",error));
}
