#include "Core.h"
#include "VisualSettings.h"
#include "AnimationCanvas.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QJsonDocument>
#include <cstdlib>
#include <iostream>
#include <source_location>
using namespace dsp;
static void check(bool value, const std::source_location where = std::source_location::current()) {
    if (!value) {
        std::cerr << where.file_name() << ':' << where.line() << ": character definition check failed\n";
        std::exit(1);
    }
}
static void write(const QString &path, const QJsonObject &object) {
    QFile f(path); check(f.open(QIODevice::WriteOnly)); check(f.write(QJsonDocument(object).toJson()) > 0);
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const QString source = QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json";
    DemonCatalog catalog; QString error;
    if (!catalog.load(source, &error)) {
        std::cerr << error.toStdString() << '\n';
        return 1;
    }
    const auto shippedIds = catalog.ids();
    // A symmetric expansion cannot change the apparent model size.
    const QSize logical(280,375), enlarged(1816,1911);
    const auto p0=canvasProjection(logical,logical,42.F);
    const auto p1=canvasProjection(logical,enlarged,42.F);
    for(const auto pt:{glm::vec3(-1.F,1.F,-7.F),glm::vec3(1.F,2.F,-6.F)}) {
        const auto normal=projectedAnchor(p0,pt,logical), padded=projectedAnchor(p1,pt,enlarged);
        check(normal && padded && std::abs(normal->x()-(padded->x()-768.))<.001 &&
            std::abs(normal->y()-(padded->y()-768.))<.001);
    }
    check(synchronousAlpha(true,false,false,false) && synchronousAlpha(false,false,true,false) &&
          synchronousAlpha(false,true,false,false) && !synchronousAlpha(false,false,false,false));
    check(vitalsAnchor(QPointF(17,300),280,0)==QPointF(17,300));
    check(vitalsAnchor(QPointF(117,400),480,100)==QPointF(17,300));
    // The silhouette can be off-center in the window. Moving the window or
    // enlarging symmetric padding cannot recenter it on transparent space.
    check(vitalsAnchor(QPointF(61,400),480,100)==QPointF(-39,300));
    check(hudReferenceChanged(false,1,1,QSize(280,375),QSize(280,375)));
    check(hudReferenceChanged(true,1,-1,QSize(280,375),QSize(280,375)));
    check(hudReferenceChanged(true,1,1,QSize(280,375),QSize(380,475)));
    check(!hudReferenceChanged(true,1,1,QSize(280,375),QSize(280,375)));
    check(vitalsTop(200,QRect(0,0,280,375))==206);
    check(vitalsTop(370,QRect(0,0,280,375))==348);
    check(vitalsTop(370,QRect(0,0,280,340))==313);
    check(vitalsBodyLift(200,339)==0);
    check(vitalsBodyLift(330,339)==24);
    // Measure to the inclusive end of the SP panel, not the old 35px margin.
    check(330-vitalsBodyLift(330,339)+VitalsPanelDepth==339);
    check(vitalsTextBelow(304)==310);
    check(vitalsTextBelow(330-vitalsBodyLift(330,339))+27<=339);
    check(vitalsTextBelow(330-vitalsBodyLift(330,339))-2>330-vitalsBodyLift(330,339));
    // Keep one root across changing silhouettes and native window offsets.
    const int anchored=stableVitalsRoot(700,700,330,339);
    check(anchored==664);
    for (int frame=0;frame<120;++frame) {
        const int actual=700+(frame%2?9:-9);
        const int body=frame%2?330:310;
        const int edge=339-(actual-700);
        check(stableVitalsRoot(anchored,actual,body,edge)==anchored);
    }
    check(stableVitalsRoot(700,680,280,380)==700);
    check(stableVitalsRoot(anchored,700,350,339)<anchored);
    check(summonShift(QPointF(80,120),QPointF(140,300),1.)==QPointF(60,180));
    check(summonShift(QPointF(80,120),QPointF(140,300),0.)==QPointF());
    const QJsonObject trim{{"animationOverrides",QJsonObject{{"attack",QJsonObject{{"clipEndSeconds",5.}}}}}};
    check(importedReactionDuration(trim,"attack",7.)==5. && importedReactionTime(trim,"attack",7.,7.)==5.);
    check(importedReactionDuration(trim,"hurt",3.)==3.);
    check(idleHudName("idle") && idleHudName("idle_low_hp") && !idleHudName("hurt") && !idleHudName("attack"));
    check(hudLaneY(200,HudLane::Team,4)==168 && hudLaneY(200,HudLane::Move,4)==152);
    check(hudLaneY(230,HudLane::Move,4)-hudLaneY(200,HudLane::Move,4)==30);
    SkinBounds geometry;geometry.include({-1.F,0.F,-1.F});geometry.include({1.F,2.F,1.F});
    int corners=0;geometry.corners([&](glm::vec3){++corners;});check(corners==8);
    check(animationExtentPadding({4.F,2.F,0.F},QSize(280,375)) >
          animationExtentPadding({.5F,1.F,0.F},QSize(280,375)));
    check(boundedCanvasPadding(800.)==768);
    const auto p=projectedAnchor(glm::mat4(1.F),{0.F,0.F,0.F},QSize(280,375));
    check(p && *p==QPointF(140,187.5));
    DemonSpecies protagonist;protagonist.id="DemiFiend";protagonist.progressionCatalog=true;
    protagonist.progressionModel="nocturne_protagonist";protagonist.stats={18,9,2,2,2,1,2,2};
    DemonInstance instance;instance.stats=protagonist.stats;
    for(int n=0;n<98;++n)check(instance.gainLevel(protagonist));
    check(instance.stats.level==99 && !instance.gainLevel(protagonist));
    check(instance.stats.hp==6*(99+instance.stats.defense) && instance.stats.mp==3*(99+instance.stats.magic));
    check(instance.stats.attack+instance.stats.defense+instance.stats.magic+instance.stats.speed+instance.stats.luck==108);
    DemonInstance experienceProtagonist;
    experienceProtagonist.stats = protagonist.stats;
    check(experienceProtagonist.gainExperience(protagonist, experienceProtagonist.experienceForNextLevel(protagonist)) == 1 &&
          experienceProtagonist.stats.level == 2 && experienceProtagonist.stats.attack == protagonist.stats.attack + 1);
    QTemporaryDir temp; check(temp.isValid()); QDir dir(temp.path()); check(dir.mkdir("characters"));
    QFile original(QStringLiteral(JACKFROST_SOURCE_DIR)+"/catalog/logic-test-fixture.json"); check(original.open(QIODevice::ReadOnly));
    auto root = QJsonDocument::fromJson(original.readAll()).object();
    const auto baseline = root["demons"].toArray();
    // The live roster must match the external files exactly, without a minimum.
    const QDir liveDir(QFileInfo(source).dir().filePath("characters"));
    QStringList expectedIds;
    for (const auto &filename : liveDir.entryList({"*.json"}, QDir::Files, QDir::Name)) {
        QFile definition(liveDir.filePath(filename));
        check(definition.open(QIODevice::ReadOnly));
        const auto object = QJsonDocument::fromJson(definition.readAll()).object();
        if (object.value("catalogRole").toString() != "auxiliary")
            expectedIds << QFileInfo(filename).completeBaseName();
    }
    expectedIds.sort();
    auto actualIds = shippedIds;
    actualIds.sort();
    check(actualIds == expectedIds);
    QJsonObject character;
    for (const auto &entry : baseline) {
        const auto candidate = entry.toObject();
        if (candidate["id"] == "Steve") { character = candidate; break; }
    }
    check(!character.isEmpty());
    character["version"] = 1; character["lore"] = "custom lore";
    character["size"]=1.5;
    character["targetHeightPx"]=140;
    character["airborne"]=true;
    character["sex"]="female";
    character["portrait"] = "portrait.png";
    character["visual"] = QJsonObject{{"scale", 1.5}, {"width", 100}, {"animationOverrides", QJsonObject{{"walk", QJsonObject{{"scale", 2}}}}}};
    character["spriteActions"] = QJsonObject{{"custom", QJsonArray{"frame.png"}}};
    character["moveAnimations"] = QJsonObject{{"bufu", "custom"}};
    const auto path = dir.filePath("characters/" + character["id"].toString() + ".json");
    write(dir.filePath("demons.json"), root); write(path, character);
    check(catalog.load(dir.filePath("demons.json"), &error)); check(catalog.ids().size() == 1);
    const auto validCharacter = character;
    auto malformed = character;
    malformed["minLevel"] = 1.5;
    write(path, malformed);
    check(!catalog.load(dir.filePath("demons.json"), &error));
    malformed = character;
    auto malformedStats = malformed["baseStats"].toObject();
    malformedStats["str"] = 1.5;
    malformed["baseStats"] = malformedStats;
    write(path, malformed);
    check(!catalog.load(dir.filePath("demons.json"), &error));
    malformed = character;
    auto malformedAffinity = malformed["affinities"].toObject();
    malformedAffinity["physical"] = "immune";
    malformed["affinities"] = malformedAffinity;
    write(path, malformed);
    check(!catalog.load(dir.filePath("demons.json"), &error));
    malformed = character;
    auto malformedSkills = malformed["skills"].toArray();
    auto malformedSkill = malformedSkills[0].toObject();
    malformedSkill["unlockLevel"] = 1.5;
    malformedSkills[0] = malformedSkill;
    malformed["skills"] = malformedSkills;
    write(path, malformed);
    check(!catalog.load(dir.filePath("demons.json"), &error));
    malformed = character;
    auto malformedDetails = malformed["skillDetails"].toObject();
    auto malformedDetail = malformedDetails.value("physical").toObject();
    malformedDetail["cost"] = 2.5;
    malformedDetails["physical"] = malformedDetail;
    malformed["skillDetails"] = malformedDetails;
    write(path, malformed);
    check(!catalog.load(dir.filePath("demons.json"), &error));
    malformed = character;
    malformedDetails = malformed["skillDetails"].toObject();
    malformedDetail = malformedDetails.value("physical").toObject();
    malformedDetail["effect"] = "silentlyIgnoredEffect";
    malformedDetails["physical"] = malformedDetail;
    malformed["skillDetails"] = malformedDetails;
    write(path, malformed);
    check(!catalog.load(dir.filePath("demons.json"), &error));
    malformed = character;
    malformedDetails = malformed["skillDetails"].toObject();
    malformedDetail = malformedDetails.value("physical").toObject();
    malformedDetail["target"] = "team";
    malformedDetails["physical"] = malformedDetail;
    malformed["skillDetails"] = malformedDetails;
    write(path, malformed);
    check(!catalog.load(dir.filePath("demons.json"), &error));
    malformed = character;
    malformedDetails = malformed["skillDetails"].toObject();
    malformedDetail = malformedDetails.value("physical").toObject();
    malformedDetail["baseAccuracy"] = 101;
    malformedDetails["physical"] = malformedDetail;
    malformed["skillDetails"] = malformedDetails;
    write(path, malformed);
    check(!catalog.load(dir.filePath("demons.json"), &error));
    malformed = character;
    malformedDetails = malformed["skillDetails"].toObject();
    malformedDetail = malformedDetails.value("physical").toObject();
    malformedDetail["physical"] = "true";
    malformedDetails["physical"] = malformedDetail;
    malformed["skillDetails"] = malformedDetails;
    write(path, malformed);
    check(!catalog.load(dir.filePath("demons.json"), &error));
    malformed = character;
    malformedDetails = malformed["skillDetails"].toObject();
    malformedDetail = malformedDetails.value("physical").toObject();
    malformedDetail["statuses"] = QJsonArray{"poison", 5};
    malformedDetails["physical"] = malformedDetail;
    malformed["skillDetails"] = malformedDetails;
    write(path, malformed);
    check(!catalog.load(dir.filePath("demons.json"), &error));
    character = validCharacter;
    write(path, character);
    const auto *s = catalog.find(character["id"].toString());
    check(s && s->lore == "custom lore" && s->portrait == "portrait.png" && s->moveAnimations["bufu"] == "custom");
    check(s->size == 1.5F && s->targetHeightPx==140);
    check(std::abs(desktopHeightScale(QSizeF(80,100),150,1,QSizeF(1920,1080))-1.5)<1.e-8);
    check(std::abs(desktopHeightScale(QSizeF(80,100),260,1,QSizeF(1920,600))-1.68)<1.e-8);
    check(desktopHeightScale(QSizeF(1000,100),260,1,QSizeF(1000,600))<=.45);
    check(desktopHeightScale(QSizeF(80,100),100,1.2,QSizeF(1920,1080))==1.2);
    check(s->airborne && s->sex=="female");
    check(s->json().value("airborne").toBool() && s->json().value("sex").toString()=="female");
    check(s->visual.value("scale").toDouble() == 1.5);
    check(visualSpriteSize(QSizeF(50,100), {}, "idle", .5)==QSizeF(25,50));
    check(visualSpriteSize(QSizeF(50,100), {}, "idle", 1.5)==QSizeF(75,150));
    check(visualSpriteSize(QSizeF(50,100), s->visual, "walk") == QSizeF(300,600));
    check(visualSpriteSize(QSizeF(50,100), QJsonObject{{"scale", -1}}, "idle") == QSizeF(50,100));
    check(visualSpriteSize(QSizeF(50,100), {}, "idle") == QSizeF(50,100));
    check(visualPlaybackRate({}, "idle") == 1);
    check(visualPlaybackRate(QJsonObject{{"animationSpeed", -1}}, "idle") == 1);
    const QJsonObject settings{{"animationSpeed", 2}, {"offsetX", 12}, {"groundOffsetY", -5},
        {"effectOffset", QJsonObject{{"x", 4}, {"y", -8}}},
        {"hitbox", QJsonObject{{"width", 20}, {"height", 40}, {"offsetX", 5}}},
        {"animationOverrides", QJsonObject{{"walk", QJsonObject{{"animationSpeed", .5}, {"offsetY", 3}}}}}};
    const QJsonObject cadence{{"renderFps", 30}, {"animationOverrides", QJsonObject{
        {"idle", QJsonObject{{"renderFps", 15}}},
        {"attack", QJsonObject{{"renderFps", 60}}},
        {"hurt", QJsonObject{{"renderFps", 22.5}}},
        {"victory", QJsonObject{{"renderFps", 61}}},
        {"walk", QJsonObject{{"renderFps", "20"}}}
    }}};
    check(visualRenderFps({}, "idle") == 0);
    check(visualRenderFps(cadence, "idle") == 15);
    check(visualRenderFps(cadence, "attack") == 60);
    check(visualRenderFps(cadence, "hurt") == 30);
    check(visualRenderFps(cadence, "victory") == 30);
    check(visualRenderFps(cadence, "walk") == 30);
    check(visualRenderFps(cadence, "idle", 40) == 40);
    check(visualRenderFps(cadence, "idle", 99) == 15);
    check(visualRenderFps(QJsonObject{{"renderFps", 14}}, "idle") == 0);
    check(visualMotionTime(cadence, "attack", .5) == .5);
    check(visualPlaybackRate(settings,"walk") == 1);
    check(visualPlaybackRate(settings,"idle") == 2);
    check(visualModelOffset(settings,"walk") == QPointF(12,-2));
    check(visualEffectOffset(settings) == QPointF(4,-8));
    check(visualHitbox(settings,QRectF(0,0,100,100)) == QRectF(45,30,20,40));
    check(!visualHitbox({},QRectF(0,0,100,100)).isValid());
    check(visualPadding({},QSizeF(280,375)) == 0);
    check(visualPadding(QJsonObject{{"autoExpand",true},{"scale",2}},QSizeF(280,375)) == 375);
    check(visualPadding(QJsonObject{{"autoExpand",true},{"scale",4}},QSizeF(280,375)) == 768);
    const QJsonObject reaction{{"canvasPadding",220},{"animationOverrides",QJsonObject{{"hurt",QJsonObject{{"reactionHalfSeconds",.26}}}}}};
    check(animationCanvasPadding(reaction)==220 && animationCanvasPadding({})==0);
    check(std::abs(importedReactionDuration(reaction,"hurt",2.9)-.52)<1.e-8);
    check(std::abs(importedReactionTime(reaction,"hurt",.39,2.9)-.13)<1.e-8);
    check(importedReactionTime(reaction,"hurt",.52,2.9)==0.);
    check(importedReactionDuration(reaction,"critical_hurt",2.9)==2.9);
    check(importedReactionTime(reaction,"critical_hurt",1.2,2.9)==1.2);
    check(visualMotionTime(settings,"idle",.5) == 1);
    check(visualMotionTime(settings,"walk",.5) == .5);
    check(visualFrameExtent(QSizeF(30,40), QPointF(3,4)) == 105);
    check(visualHitbox(settings,QRectF(0,0,10,10)).contains(QPointF(15,15)));
    // An additional external character must load without changing a fixed roster or rebuilding.
    auto extra = character;
    extra["id"] = "ExternalTestCharacter";
    extra["name"] = "External test character";
    extra["size"]=.5;
    extra["targetHeightPx"]=80;
    extra["airborne"]=false;
    extra["sex"]="male";
    write(dir.filePath("characters/ExternalTestCharacter.json"), extra);
    check(catalog.load(dir.filePath("demons.json"), &error));
    check(catalog.ids().size() == 2 && catalog.find("ExternalTestCharacter"));
    check(catalog.find("ExternalTestCharacter")->size==.5F &&
          catalog.find("ExternalTestCharacter")->targetHeightPx==80);
    character["targetHeightPx"]=400; write(path,character);
    check(!catalog.load(dir.filePath("demons.json"),&error));
    character["targetHeightPx"]=140;
    check(!catalog.find("ExternalTestCharacter")->airborne && catalog.find("ExternalTestCharacter")->sex=="male");
    character["sex"]="invalid"; write(path,character);
    check(!catalog.load(dir.filePath("demons.json"),&error));
    character["sex"]="object"; write(path,character);
    check(catalog.load(dir.filePath("demons.json"),&error));
    check(catalog.find("Steve")->sex=="object");
    for (const auto &legacy : {"sexless","unspecified"}) {
        character["sex"]=QString::fromLatin1(legacy); write(path,character);
        check(catalog.load(dir.filePath("demons.json"),&error));
        check(catalog.find("Steve")->json().value("sex").toString()=="object");
    }
    character["sex"]="object"; character["airborne"]="false"; write(path,character);
    check(!catalog.load(dir.filePath("demons.json"),&error));
    character.remove("airborne"); character.remove("sex"); write(path,character);
    check(catalog.load(dir.filePath("demons.json"),&error));
    check(!catalog.find("Steve")->airborne && catalog.find("Steve")->sex=="object");
    character["size"]=0; write(path,character);
    check(!catalog.load(dir.filePath("demons.json"),&error));
    character["size"]=1.5;
    character["version"] = 2; write(path, character);
    check(!catalog.load(dir.filePath("demons.json"), &error));
    check(catalog.ids().size() == 2 && catalog.find("ExternalTestCharacter"));
    // Remove JSON only, leaving the stale historical manifest intact.
    check(QFile::remove(path));
    check(catalog.load(dir.filePath("demons.json"), &error));
    check(catalog.ids().size()==1 && !catalog.find("Steve"));
    check(QFile::remove(dir.filePath("characters/ExternalTestCharacter.json")));
    check(catalog.load(dir.filePath("demons.json"), &error) && catalog.ids().isEmpty());
    check(dir.rmdir("characters"));
    check(catalog.load(dir.filePath("demons.json"), &error) && catalog.ids().isEmpty());
    check(QFile::remove(dir.filePath("demons.json")));
    check(catalog.load(dir.filePath("demons.json"), &error) && catalog.ids().isEmpty());
    check(dir.mkdir("characters"));
    write(dir.filePath("characters/ExternalTestCharacter.json"), extra);
    check(catalog.load(dir.filePath("demons.json"), &error) &&
          catalog.ids().size()==1 && catalog.find("ExternalTestCharacter"));
}
