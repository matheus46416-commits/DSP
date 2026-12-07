#include "SpriteAction.h"
#include <QTemporaryDir>
#include <cassert>
int main() {
    QTemporaryDir dir; assert(dir.isValid());
    QImage image(32,32,QImage::Format_ARGB32); image.fill(Qt::red); assert(image.save(dir.filePath("sheet.png")));
    SpriteAction::Frame meta;
    QJsonObject frame{{"path","sheet.png"},{"rect",QJsonArray{0,0,16,16}},{"duration_ms",200},{"anchor",QJsonArray{0.5,0.75}}};
    auto loaded=SpriteAction::loadFrame(frame,QDir(dir.path()),QDir(dir.path()),meta);
    assert(loaded.size()==QSize(16,16)); assert(meta.ms==200); assert(meta.anchor.y()==.75);
    assert(SpriteAction::uniformFrame(4,0.,7.,true)==0);
    assert(SpriteAction::uniformFrame(4,.14,7.,true)==0);
    assert(SpriteAction::uniformFrame(4,.15,7.,true)==1);
    assert(SpriteAction::uniformFrame(4,.60,7.,true)==0);
    assert(SpriteAction::uniformFrame(4,.15,7.,false)==1);
    assert(SpriteAction::uniformFrame(4,10.,7.,false)==3);
    assert(SpriteAction::uniformFrame(0,1.,7.,true)==0);
    QList<SpriteAction::Frame> frames{meta,meta};
    assert(SpriteAction::sample(frames,.1,false)==0); assert(SpriteAction::sample(frames,.25,false)==1); assert(SpriteAction::sample(frames,.45,true)==0);
    frame["rect"]=QJsonArray{0,0,64,64}; assert(SpriteAction::loadFrame(frame,QDir(dir.path()),QDir(dir.path()),meta).isNull());
    assert(SpriteAction::loadFrame(QStringLiteral("../sheet.png"),QDir(dir.path()),QDir(dir.path()),meta).isNull());
}
