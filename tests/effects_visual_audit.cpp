#include "AttackEffect.h"
#include <QGuiApplication>
#include <QPainter>
#include <QJsonObject>
#include <cstdio>

int main(int argc,char **argv) {
    QGuiApplication app(argc,argv);
    if (argc!=3) return 1;
    const QString root=QString::fromLocal8Bit(argv[1]), out=QString::fromLocal8Bit(argv[2]);
    if (!QDir().mkpath(out)) return 2;
    QFile file(root+"/vfx/attacks/index.json");
    if (!file.open(QIODevice::ReadOnly)) return 3;
    const auto index=QJsonDocument::fromJson(file.readAll()).object();
    QFile report(QDir(out).filePath("frame-report.csv"));
    if (!report.open(QIODevice::WriteOnly|QIODevice::Truncate)) return 7;
    report.write("effect,frames,empty_frames,edge_frames,max_visible_pixels,first_visible,last_visible,internal_empty\n");
    constexpr int columns=4, rows=6, cellW=220, cellH=104;
    QImage sheet(columns*cellW,rows*cellH,QImage::Format_ARGB32_Premultiplied);
    int count=0, pages=0, emptyFrames=0, borderFrames=0, totalFrames=0;
    auto flush=[&] {
        if (count% (columns*rows)==0 && count>0) {
            if (!sheet.save(QDir(out).filePath(QString("effects-%1.png").arg(pages++,2,10,QChar('0'))))) return false;
        }
        return true;
    };
    for (auto it=index.begin();it!=index.end();++it) {
        if (count%(columns*rows)==0) sheet.fill(QColor("#252830"));
        const auto effect=dsp::AttackEffect::load(it.key(),root);
        if (!effect.frames) { std::fprintf(stderr,"missing: %s\n",qPrintable(it.key())); return 4; }
        const int cell=count%(columns*rows), x=(cell%columns)*cellW, y=(cell/columns)*cellH;
        QPainter p(&sheet);
        p.setPen(Qt::white);
        p.drawText(QRect(x+5,y+2,cellW-10,18),Qt::AlignLeft|Qt::AlignVCenter,it.key());
        for (int sample=0;sample<3;++sample) {
            const int frame=(effect.frames-1)*(sample+1)/4;
            const QRect source=(QRect((frame%effect.columns)*effect.side,(frame/effect.columns)*effect.side,effect.side,effect.side));
            p.drawImage(QRect(x+5+sample*70,y+23,68,68),effect.sheet,source);
        }
        p.end();
        int effectEmpty=0,effectEdges=0,maxPixels=0,firstVisible=-1,lastVisible=-1;
        QList<bool> visibleFrames;
        for (int i=0;i<effect.frames;++i) {
            const auto frame=effect.sheet.copy((i%effect.columns)*effect.side,(i/effect.columns)*effect.side,effect.side,effect.side);
            bool visible=false,border=false;
            int visiblePixels=0;
            for(int py=0;py<frame.height();++py) {
                const auto *line=reinterpret_cast<const QRgb *>(frame.constScanLine(py));
                for(int px=0;px<frame.width();++px) if(qAlpha(line[px])>8) {
                    visible=true;
                    ++visiblePixels;
                    if(px==0||py==0||px==frame.width()-1||py==frame.height()-1) border=true;
                }
            }
            ++totalFrames; emptyFrames+=!visible; borderFrames+=border;
            effectEmpty+=!visible; effectEdges+=border; maxPixels=std::max(maxPixels,visiblePixels);
            visibleFrames.append(visible);
            if (visible) { if(firstVisible<0) firstVisible=i; lastVisible=i; }
        }
        int internalEmpty=0;
        for(int i=firstVisible;i<=lastVisible && i>=0;++i) internalEmpty+=!visibleFrames[i];
        report.write(QString("%1,%2,%3,%4,%5,%6,%7,%8\n").arg(it.key()).arg(effect.frames).arg(effectEmpty).arg(effectEdges).arg(maxPixels).arg(firstVisible).arg(lastVisible).arg(internalEmpty).toUtf8());
        ++count;
        if (!flush()) return 5;
    }
    if (count%(columns*rows) && !sheet.save(QDir(out).filePath(QString("effects-%1.png").arg(pages++,2,10,QChar('0'))))) return 6;
    std::printf("effects=%d frames=%d empty_frames=%d edge_frames=%d pages=%d\n",count,totalFrames,emptyFrames,borderFrames,pages);
    return 0;
}
