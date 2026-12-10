#include "ArenaCatalog.h"
#include <QCoreApplication>
#include <QImage>
#include <QTemporaryDir>
#include <iostream>
#include <stdexcept>

static void check(bool ok,const char *message) {
    if (!ok) throw std::runtime_error(message);
}
static void write(const QDir &directory,const QString &id,QJsonObject definition) {
    QFile file(directory.filePath(id+".json"));
    check(file.open(QIODevice::WriteOnly|QIODevice::Truncate),"write arena fixture");
    check(file.write(QJsonDocument(definition).toJson())>0,"save arena fixture");
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    try {
        QTemporaryDir root;
        check(root.isValid(),"temporary installation");
        QDir dir(root.path());
        check(dir.mkpath("catalog/arenas") && dir.mkpath("vfx/arena"),"create external directories");
        const QString catalogPath=dir.filePath("catalog");
        QDir definitions(dir.filePath("catalog/arenas"));
        const QString path="vfx/arena/image.png";
        QImage image(64,64,QImage::Format_ARGB32);
        image.fill(Qt::green);
        check(image.save(dir.filePath(path)),"save external image");
        image.fill(Qt::red);
        check(image.save(dir.filePath("vfx/arena/frame.png")),"save animation frame");
        dsp::ArenaCatalog catalog;
        catalog.load(catalogPath);
        check(catalog.ids().isEmpty() && !catalog.select("") &&
              !catalog.select("Herobrine"),"empty catalog has no fallback");
        auto make=[&](const QString &id,const QJsonValue &boss) {
            return QJsonObject{{"version",1},{"id",id},{"name",id},
                               {"boss",boss},{"image",path}};
        };
        const auto ordinary=make("ordinary",QJsonValue(QJsonValue::Null));
        write(definitions,"ordinary",ordinary);
        auto animated=make("animated",QJsonValue(QJsonValue::Null));
        animated["animation"]=QJsonObject{{"rect",QJsonArray{2,3,20,20}},
          {"intervalMs",120},{"frames",QJsonArray{"vfx/arena/frame.png",path}}};
        write(definitions,"animated",animated);
        auto multi=make("multi",QJsonValue(QJsonValue::Null));
        const QJsonObject layer1=animated.value("animation").toObject();
        const QJsonObject layer2{{"rect",QJsonArray{30,30,12,12}},
            {"intervalMs",250},{"frames",QJsonArray{path}}};
        QJsonArray layers{layer1,layer2};
        for (int i=0;i<100;++i) layers.append(layer1);
        multi["animations"]=layers;
        write(definitions,"multi",multi);
        auto empty=make("empty",QJsonValue(QJsonValue::Null));
        empty["animations"]=QJsonArray{};
        write(definitions,"empty",empty);
        auto mixed=multi;
        mixed["id"]="mixed";
        mixed["animation"]=layer1;
        write(definitions,"mixed",mixed);
        auto invalidMulti=multi;
        invalidMulti["id"]="invalid-multi";
        invalidMulti["animations"]=QJsonArray{layer1,QJsonObject{}};
        write(definitions,"invalid-multi",invalidMulti);
        // File name is deliberately unrelated to the boss identifier.
        write(definitions,"red-night",make("red-night","Herobrine"));
        write(definitions,"another-boss",make("another-boss","Thor"));
        auto invalid=make("invalid",QJsonValue(QJsonValue::Null));
        invalid.remove("boss");
        write(definitions,"invalid",invalid);
        auto missing=make("missing",QJsonValue(QJsonValue::Null));
        missing["image"]="vfx/arena/missing.png";
        write(definitions,"missing",missing);
        auto escape=make("escape",QJsonValue(QJsonValue::Null));
        escape["image"]="../outside.png";
        write(definitions,"escape",escape);
        auto badAnimation=animated;
        badAnimation["id"]="bad-animation";
        badAnimation["animation"]=QJsonObject{{"rect",QJsonArray{0,0,999,999}},
          {"intervalMs",100},{"frames",QJsonArray{path}}};
        write(definitions,"bad-animation",badAnimation);
        write(definitions,"mismatched",ordinary);
        catalog.load(catalogPath);
        check(catalog.ids().size()==6,"only valid JSON definitions are loaded");
        check(catalog.available().size()==4,"locked boss arenas excluded from normal selection");
        check(catalog.available({"Herobrine"}).contains("red-night") &&
              !catalog.available({"Herobrine"}).contains("another-boss"),"unlock by declared boss");
        check(catalog.select("Herobrine") && catalog.select("Herobrine")->id=="red-night",
              "boss selection uses JSON association rather than naming");
        check(!catalog.select("Mewtwo"),"missing boss arena does not select a different boss");
        const auto *animation=catalog.find("animated");
        check(animation && animation->animations.size()==1 &&
              animation->animations.first().frames.size()==2 &&
              animation->animations.first().intervalMs==120 &&
              animation->animations.first().animationRect==QRect(2,3,20,20),"legacy animation metadata read");
        const auto *multiple=catalog.find("multi");
        check(multiple && multiple->animations.size()==102 &&
              multiple->animations.at(1).intervalMs==250 &&
              multiple->animations.at(1).animationRect==QRect(30,30,12,12) &&
              multiple->animations.at(1).frames.size()==1 &&
              multiple->animations.last().intervalMs==120,"independent ordered animation layers");
        check(catalog.find("empty") && catalog.find("empty")->animations.isEmpty() &&
              !catalog.find("mixed") && !catalog.find("invalid-multi"),"empty and invalid lists");
        check(QImage(animation->image).pixelColor(0,0)==QColor(Qt::green) &&
              QImage(animation->animations.first().frames.first()).pixelColor(0,0)==QColor(Qt::red),
              "actual external image and frame decoded");
        const auto first=catalog.select("")->id;
        const auto second=catalog.select("")->id;
        check(first!=second && catalog.select("")->id!=second,"shuffle cycle avoids repeats");
        check(definitions.remove("red-night.json"),"remove boss JSON");
        check(catalog.find("red-night")!=nullptr,"metadata remains stable until reload");
        auto replacement=make("red-night","Thor");
        write(definitions,"red-night",replacement);
        catalog.load(catalogPath);
        check(!catalog.select("Herobrine") && catalog.bossIds("Thor").size()==2,
              "boss reassignment requires only JSON change");
        check(definitions.remove("red-night.json") && definitions.remove("another-boss.json"),
              "remove boss definitions");
        catalog.load(catalogPath);
        check(catalog.bossIds("Thor").isEmpty(),"removed boss arenas never resurrect");
        check(QDir(definitions.absolutePath()).removeRecursively(),"remove entire arena catalog");
        catalog.load(catalogPath);
        check(catalog.ids().isEmpty() && !catalog.select("") &&
              !catalog.select("Herobrine"),"removing directory disables all arenas");
        std::cout<<"External arena catalog checks passed\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr<<"FAIL: "<<e.what()<<'\n';
        return 1;
    }
}
