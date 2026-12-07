#include "Core.h"
#include "VisualSettings.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <cstdlib>
using namespace dsp;
static void check(bool value) { if (!value) std::abort(); }
static void write(const QString &path, const QJsonObject &object) {
    QFile f(path); check(f.open(QIODevice::WriteOnly)); check(f.write(QJsonDocument(object).toJson()) > 0);
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const QString source = QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json";
    DemonCatalog catalog; QString error;
    check(catalog.load(source, &error)); check(catalog.ids().size() == 126);
    check(catalog.find("Pixie") && !catalog.find("Pixie")->externalInteraction.isEmpty());
    QTemporaryDir temp; check(temp.isValid()); QDir dir(temp.path()); check(dir.mkdir("characters"));
    QFile original(source); check(original.open(QIODevice::ReadOnly));
    auto root = QJsonDocument::fromJson(original.readAll()).object();
    auto character = root["demons"].toArray().first().toObject();
    character["version"] = 1; character["lore"] = "custom lore";
    character["portrait"] = "portrait.png";
    character["visual"] = QJsonObject{{"scale", 1.5}, {"width", 100}, {"animationOverrides", QJsonObject{{"walk", QJsonObject{{"scale", 2}}}}}};
    character["spriteActions"] = QJsonObject{{"custom", QJsonArray{"frame.png"}}};
    character["moveAnimations"] = QJsonObject{{"bufu", "custom"}};
    const auto path = dir.filePath("characters/" + character["id"].toString() + ".json");
    write(dir.filePath("demons.json"), root); write(path, character);
    check(catalog.load(dir.filePath("demons.json"), &error)); check(catalog.ids().size() == 1);
    const auto *s = catalog.find(character["id"].toString());
    check(s && s->lore == "custom lore" && s->portrait == "portrait.png" && s->moveAnimations["bufu"] == "custom");
    check(s->visual.value("scale").toDouble() == 1.5);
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
    check(visualMotionTime(settings,"idle",.5) == 1);
    check(visualMotionTime(settings,"walk",.5) == .5);
    check(visualFrameExtent(QSizeF(30,40), QPointF(3,4)) == 105);
    check(visualHitbox(settings,QRectF(0,0,10,10)).contains(QPointF(15,15)));
    character["version"] = 2; write(path, character);
    check(!catalog.load(dir.filePath("demons.json"), &error)); check(catalog.ids().size() == 1);
}
