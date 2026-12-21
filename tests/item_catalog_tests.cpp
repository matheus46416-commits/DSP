#include "ItemCatalog.h"
#include "DesktopGround.h"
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
    const auto redEffect=d->effect;
    QImage narrow(128,128,QImage::Format_ARGB32);
    narrow.fill(Qt::transparent);
    QPainter swordPainter(&narrow);
    swordPainter.fillRect(QRect(60,45,8,36),Qt::white);
    swordPainter.end();
    QImage moved=narrow;
    QPainter movedPainter(&moved);
    movedPainter.fillRect(QRect(58,45,2,36),Qt::white);
    movedPainter.end();
    const auto trimmed=trimItemFrameMargins({narrow,moved});
    check(trimmed.size()==2 && trimmed[0].size()==QSize(10,36) &&
          trimmed[1].size()==trimmed[0].size(),"shared opaque bounds across frames");
    for (int bob : {-1,1}) {
        const QRect target=itemImageTargetRect(trimmed[0].size(),QSize(96,96),.94,bob);
        check(target.height()>=86 && target.width()>=20 &&
              QRect(0,0,96,96).contains(target),"large, proportional sword without clipping");
    }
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
    const QRect monitor(0,0,1920,1080), workArea(0,24,1920,1000);
    const QRect ground=desktopGroundArea(workArea,monitor);
    check(ground.bottom()==1079 && ground.top()==24,"dock does not shorten item/HUD floor");
    const QRect panel(10,50,100,34);
    const QPoint capped=capHudOrigin(QPoint(100,1100),panel,ground.bottom());
    check(panel.translated(capped).bottom()==ground.bottom(),"SP can reach exact monitor bottom");
    check(capHudOrigin(QPoint(100,300),panel,ground.bottom())==QPoint(100,300),"no premature HUD lift");
    ItemFall monitorFall;monitorFall.position={100,0};monitorFall.size=96;
    for(int i=0;i<100;++i)monitorFall.advance(.1,itemLandingLine(ground));
    check(monitorFall.landedAge>0 && monitorFall.bounds().bottom()==1080 &&
          monitorFall.position.y()+monitorFall.size-1==ground.bottom(),"item and HUD same last pixel");
    PendingItems pending;pending["a"].append({"red",redEffect});pending["a"].append({"red",redEffect});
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
    ItemCatalog actual;
    check(actual.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog").isEmpty(),"real pickup catalog loads");
    check(actual.ids().size()>=24,"all original pickups still present");
    // New Doom items + shared purple mushroom sprite
    check(actual.find("doom-helmet") && actual.find("doom-green-armor") &&
                 actual.find("doom-blue-armor") && actual.find("doom-stimpack") &&
                 actual.find("doom-medikit"), "doom items present");
    auto *stim = actual.find("doom-stimpack");
    check(stim && stim->effect.amount == 20 && stim->effect.resource == "hp" &&
                 stim->effect.apply(50, 100) == 70 && stim->effect.apply(95, 100) == 100,
                 "stimpack absolute heal clamps");
    auto *medi = actual.find("doom-medikit");
    check(medi && medi->effect.amount == 40 && medi->effect.target == "allies",
                 "medikit allies amount");
    auto *helm = actual.find("doom-helmet");
    check(helm && helm->effect.kind == "stage" && helm->effect.stat == "defense" &&
                 helm->effect.stages == 1 && helm->effect.personal && helm->effect.nextBattle,
                 "helmet personal defense");
    auto *vo = actual.find("venom-orb");
    auto *tp = actual.find("tainted-potion");
    check(vo && tp && !vo->frames.isEmpty() && !tp->frames.isEmpty() &&
                 vo->image.size() == tp->image.size(),
                 "shared purple mushroom sprite dimensions");
    check(vo->effect.target == "enemies" && tp->effect.target == "self" &&
                 vo->effect.condition == "poison" && tp->effect.condition == "poison" &&
                 vo->effect.turns == 4 && tp->effect.turns == 4,
                 "poison effects preserved"); /* DSP_ITEMS_UPDATE_V1 */
    for (const auto &id : actual.ids()) {
        const auto *item=actual.find(id);
        check(item && item->size>=12 && item->size<=128 && !item->frames.isEmpty(),"visible catalog pickup"); /* DSP_ITEMS_UPDATE_V1 */
        const auto frames=trimItemFrameMargins(item->frames);
        const auto target=itemImageTargetRect(frames.first().size(),QSize(item->size,item->size),.94,1);
        check(std::max(target.width(),target.height())>=50,"pickup visible span at minimum pulse"); /* DSP_ITEMS_UPDATE_V1 */
    }
    check(actual.find("attack-up") && actual.find("attack-up")->size>=68,"sword sized for desktop"); /* DSP_ITEMS_UPDATE_V1 */
    return 0;
}
