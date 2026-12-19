#include "ItemCatalog.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QPainter>
#include <cstdlib>
#include <iostream>
using namespace dsp;
static void check(bool ok,const char *label){if(!ok){std::cerr<<"FAIL: "<<label<<'\n';std::exit(1);}}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    QTemporaryDir root;check(root.isValid(),"temp directory");
    QDir dir(root.path());check(dir.mkdir("items"),"items directory");
    QFile f(dir.filePath("items/test.json"));
    check(f.open(QIODevice::WriteOnly),"write definition");
    f.write(R"({"id":"red","visual":{"type":"square","color":"#ff0000","sizePx":28},"effect":{"trigger":"nextBattle","resource":"hp","percent":20}})");f.close();
    ItemCatalog c;check(c.load(root.path()).isEmpty(),"load external definition");
    auto *d=c.find("red");check(d && d->effect.nextBattle && !d->image.isNull(),"deferred red square");
    check(d->effect.apply(50,100)==70 && d->effect.apply(95,100)==100,"heal clamped");
    check(dir.mkpath("items/assets"),"asset directory");
    QImage atlas(8,4,QImage::Format_ARGB32_Premultiplied);
    atlas.fill(Qt::transparent);
    QPainter atlasPainter(&atlas);
    atlasPainter.fillRect(QRect(0,0,4,4),Qt::red);
    atlasPainter.fillRect(QRect(4,0,4,4),Qt::blue);
    atlasPainter.end();
    check(atlas.save(dir.filePath("items/assets/atlas.png")),"save sprite atlas");
    QFile animated(dir.filePath("items/animated.json"));
    check(animated.open(QIODevice::WriteOnly),"write animated definition");
    animated.write(R"({"id":"animated","visual":{"type":"image","path":"assets/atlas.png","rect":[0,0,8,4],"frameCount":2,"frameWidth":4,"frameHeight":4},"effect":{"trigger":"nextBattle","resource":"hp","percent":20}})");
    animated.close();
    check(c.load(root.path()).isEmpty(),"load animated atlas definition");
    auto *animatedItem=c.find("animated");
    check(animatedItem && animatedItem->frames.size()==2 &&
          animatedItem->frames.at(0).size()==QSize(4,4) &&
          animatedItem->frames.at(1).pixelColor(0,0)==QColor(Qt::blue),
          "crop and sequence atlas frames");
    ItemEffect drain{"sp",-20,false};check(drain.apply(5,100)==0,"damage clamped");
    ItemFall fall;fall.position={10,0};fall.velocity=480;
    auto sweep=fall.advance(.25,400);
    check(sweep.intersects(QRectF(10,60,28,5)),"swept pickup prevents tunneling");
    for(int i=0;i<100;++i)fall.advance(.1,400);
    check(fall.bounds().bottom()==400 && fall.landedAge>0,"land at shared floor");
    PendingItems pending;pending["a"].append({"red",d->effect});pending["a"].append({"red",d->effect});
    check(takeBattleItems(pending,"b").isEmpty() && pending.contains("a"),"nonparticipant retains effect");
    check(takeBattleItems(pending,"a").size()==2 && takeBattleItems(pending,"a").isEmpty(),"one-shot consumption");
    QFile condition(dir.filePath("items/condition.json"));
    check(condition.open(QIODevice::WriteOnly),"write condition");
    condition.write(R"({"id":"sleep","visual":{"type":"square"},"effect":{"kind":"condition","trigger":"nextBattle","condition":"sleep","target":"enemies","turns":3}})");condition.close();
    check(c.load(root.path()).isEmpty(),"load condition definition");
    auto *sleep=c.find("sleep");
    check(sleep && sleep->effect.condition=="sleep" && sleep->effect.target=="enemies" && sleep->effect.turns==3,"condition metadata");
    QFile::remove(condition.fileName());
    QFile::remove(animated.fileName());
    QFile::remove(f.fileName());
    QFile::remove(dir.filePath("items/assets/atlas.png"));
    check(c.load(root.path()).isEmpty()&&c.ids().isEmpty(),"removed definition stays absent");
    return 0;
}
