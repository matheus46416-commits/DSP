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
        const QString sheetPath="vfx/arena/sheet.png";
        QImage sheet(4,2,QImage::Format_RGB32);
        sheet.fill(Qt::red);
        for (int y=0;y<2;++y) for (int x=2;x<4;++x) sheet.setPixelColor(x,y,Qt::green);
        check(sheet.save(dir.filePath(sheetPath)),"save sprite sheet");
        // Two 1x1 GIF frames with distinct 100ms/250ms delays and colors.
        const QString gifPath="vfx/arena/loop.gif";
        QFile gif(dir.filePath(gifPath));
        const auto gifBytes=QByteArray::fromHex(
            "47494638396101000100800000ff000000ff00"
            "21f904000a0000002c0000000001000100000202440100"
            "21f90400190000002c00000000010001000002024c01003b");
        check(gif.open(QIODevice::WriteOnly) && gif.write(gifBytes)==gifBytes.size(),"save GIF fixture");
        gif.close();
        dsp::ArenaCatalog catalog;
        catalog.load(catalogPath);
        check(catalog.ids().isEmpty() && !catalog.select("") &&
              !catalog.select("Herobrine"),"empty catalog has no fallback");
        auto make=[&](const QString &id,const QJsonValue &boss) {
            return QJsonObject{{"version",1},{"id",id},{"name",id},
                               {"boss",boss},{"image",path}};
        };
        const QJsonObject sheetSource{{"image",sheetPath},{"columns",2},{"rows",1},
            {"frameCount",2},{"intervalMs",100}};
        auto sheetArena=make("sheet",QJsonValue(QJsonValue::Null));
        sheetArena.remove("image");
        sheetArena["spriteSheet"]=sheetSource;
        write(definitions,"sheet",sheetArena);
        auto gifArena=make("gif",QJsonValue(QJsonValue::Null));
        gifArena["image"]=gifPath;
        write(definitions,"gif",gifArena);
        auto composite=make("composite",QJsonValue(QJsonValue::Null));
        composite["animations"]=QJsonArray{
            QJsonObject{{"rect",QJsonArray{0,0,20,20}},{"gif",gifPath}},
            QJsonObject{{"rect",QJsonArray{20,20,20,20}},{"spriteSheet",sheetSource}},
            QJsonObject{{"rect",QJsonArray{40,40,20,20}},{"intervalMs",200},{"frames",QJsonArray{path}}}};
        write(definitions,"composite",composite);
        auto badSheet=sheetArena;
        badSheet["id"]="bad-sheet";
        auto badSource=sheetSource;
        badSource["columns"]=3;
        badSheet["spriteSheet"]=badSource;
        write(definitions,"bad-sheet",badSheet);
        auto badGif=composite;
        badGif["id"]="bad-gif";
        badGif["animations"]=QJsonArray{QJsonObject{{"rect",QJsonArray{0,0,20,20}},{"gif",path}}};
        write(definitions,"bad-gif",badGif);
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
        check(catalog.ids().size()==9,"only valid JSON definitions are loaded");
        check(catalog.available().size()==7,"locked boss arenas excluded from normal selection");
        check(catalog.available({"Herobrine"}).contains("red-night") &&
              !catalog.available({"Herobrine"}).contains("another-boss"),"unlock by declared boss");
        check(catalog.select("Herobrine") && catalog.select("Herobrine")->id=="red-night",
              "boss selection uses JSON association rather than naming");
        check(!catalog.select("missing-boss"),"missing boss arena does not select a different boss");
        const auto *sheetDef=catalog.find("sheet");
        check(sheetDef && sheetDef->canvasSize==QSize(2,2),"sheet canvas is one cell");
        const auto sheetTimeline=dsp::decodeArenaAnimation(sheetDef->background);
        check(sheetTimeline.frames.size()==2 &&
              sheetTimeline.frames.at(0).pixelColor(0,0)==QColor(Qt::red) &&
              sheetTimeline.frames.at(1).pixelColor(0,0)==QColor(Qt::green) &&
              sheetTimeline.indexAt(99)==0 && sheetTimeline.indexAt(100)==1 &&
              sheetTimeline.indexAt(200)==0,"sheet cropping and looping");
        const auto *gifDef=catalog.find("gif");
        check(gifDef && gifDef->canvasSize==QSize(1,1),"GIF background");
        const auto gifTimeline=dsp::decodeArenaAnimation(gifDef->background);
        check(gifTimeline.frames.size()==2 && gifTimeline.ends==QList<qint64>{100,350} &&
              gifTimeline.frames.at(0).pixelColor(0,0)==QColor(Qt::red) &&
              gifTimeline.frames.at(1).pixelColor(0,0)==QColor(Qt::green) &&
              gifTimeline.indexAt(99)==0 && gifTimeline.indexAt(100)==1 &&
              gifTimeline.indexAt(349)==1 && gifTimeline.indexAt(350)==0,
              "GIF native frame delays and looping");
        const auto *compositeDef=catalog.find("composite");
        check(compositeDef && compositeDef->animations.size()==3 &&
              dsp::decodeArenaAnimation(compositeDef->animations.at(0)).frames.size()==2 &&
              dsp::decodeArenaAnimation(compositeDef->animations.at(1)).frames.size()==2 &&
              dsp::decodeArenaAnimation(compositeDef->animations.at(2)).frames.size()==1 &&
              !catalog.find("bad-sheet") && !catalog.find("bad-gif"),"mixed layer formats and validation");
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
