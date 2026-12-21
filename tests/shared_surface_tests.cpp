#include "SharedDesktopSurface.h"
#include <cstdio>
int main() {
    using Surface=dsp::SharedDesktopSurface;
    QVector<Surface::Layer> layers;
    layers.push_back({{},QPoint(10,20),{},QRegion(QRect(0,0,30,30))});
    layers.push_back({{},QPoint(25,35),{},QRegion(QRect(0,0,20,20))});
    if(Surface::hitLayer(layers,QPoint(30,40))!=1) return 1;
    if(Surface::hitLayer(layers,QPoint(11,21))!=0) return 2;
    if(Surface::hitLayer(layers,QPoint(0,0))!=-1) return 3;
    auto unionRegion=Surface::combinedRegion(layers);
    if(!unionRegion.contains(QPoint(44,54))||unionRegion.contains(QPoint(1,1)))return 4;
    layers[0].origin=QPoint(-50,-50);
    if(Surface::hitLayer(layers,QPoint(-49,-49))!=0)return 5;
    if(Surface::hitLayer(layers,QPoint(11,21))!=-1)return 6;
    if(OverlayWidget::actionFacingYaw(-45.F,45.F,false)!=-45.F)return 7;
    if(OverlayWidget::actionFacingYaw(45.F,-45.F,true)!=-45.F)return 8;
    // A completed image must retain its dimensions and data independently
    // of subsequent changes to the producer's temporary readback.
    QImage frame(32,32,QImage::Format_RGBA8888_Premultiplied);
    frame.fill(Qt::red);
    layers[0].image=frame;
    frame.fill(Qt::transparent);
    if(layers[0].image.pixelColor(0,0)!=QColor(Qt::red))return 9;
    // Moving a completed image does not require a new GL frame or a native
    // producer move. The frame retains its original canvas offset.
    for(int x=0;x<100;++x) {
        QPoint logical(x*3,200);
        auto origin=OverlayWidget::completedFrameOrigin(logical,QPoint(20,30));
        if(origin+QPoint(20,30)!=logical) return 10;
        const QRegion next(QRect(origin,QSize(32,32)));
        const QRegion old(QRect(origin-QPoint(3,0),QSize(32,32)));
        if(!Surface::dragPresentationRegion(old,next,true).contains(old.boundingRect()) ||
           !Surface::dragPresentationRegion(old,next,true).contains(next.boundingRect()) ||
           Surface::dragPresentationRegion(old,next,false)!=next) return 11;
    }
    QVector<Surface::Layer> before{{{},QPoint(10,20),QImage(32,32,QImage::Format_RGBA8888),QRegion(QRect(0,0,32,32))}};
    auto after=before;
    if(!Surface::changedLayerRegion(before,after).isEmpty())return 12;
    after[0].origin+=QPoint(50,0);
    const auto dirty=Surface::changedLayerRegion(before,after);
    if(!dirty.contains(QPoint(10,20))||!dirty.contains(QPoint(60,20))||dirty.contains(QPoint(500,500)))return 13;
    after=before;
    after[0].effectArea=QRect(10,0,25,20);
    after[0].summonMs=25;
    if(!Surface::changedLayerRegion(before,after).contains(QPoint(15,5)))return 14;
    before=after;
    after[0].summonMs=-1;
    after[0].effectArea={};
    if(!Surface::changedLayerRegion(before,after).contains(QPoint(15,5)))return 15;
    // Keep the root during alternating poses at the physical floor. A
    // horizontal walking step is not new vertical placement. Dragging
    // and an actual new Y position are allowed to reach the last pixel.
    dsp::StableHudFloor floor;
    const QRect display(0,0,1920,1080);
    const QRect deep(0,100,90,34), shallow(0,90,90,34);
    const QPoint origin(50,970);
    const auto anchored=floor.cap(origin,deep,1000,display,false);
    if(anchored.y()+deep.bottom()!=1079)return 16;
    for(int n=0;n<48;++n) {
        const QPoint walked(origin.x()+n,origin.y());
        if(floor.cap(walked,n%2?deep:shallow,1000,display,false).y()!=anchored.y())return 17;
    }
    const QPoint raised(50,940);
    if(floor.cap(raised,deep,970,display,false)!=raised)return 18;
    const auto dragged=floor.cap(origin,shallow,1000,display,true);
    if(dragged.y()+shallow.bottom()!=1079)return 19;
    if(dsp::groundFootWithReserve(280,dsp::ModelMotionReserve)!=309 ||
       dsp::groundFootWithReserve(280,dsp::SampledMotionReserve)!=301)return 20;
    // A contracted pose must keep the character root fixed AND draw the SP
    // panel at the physical floor. Exercise the native failure (5 px gap).
    dsp::StableHudFloor hudFloor;
    const QPoint raw(50,1170);
    const QRect deepHud(0,248,90,34), shallowHud(0,243,90,34);
    const auto deepRoot=hudFloor.cap(raw,deepHud,1179,display,false);
    const int alignedBottom=hudFloor.panelBottom(shallowHud.bottom(),raw,1179,display,false);
    const auto alignedHud=shallowHud.translated(0,alignedBottom-shallowHud.bottom());
    const auto shallowRoot=hudFloor.cap(raw,alignedHud,1179,display,false);
    if (deepRoot!=shallowRoot || alignedHud.bottom()+shallowRoot.y()!=display.bottom()) return 21;
    if (hudFloor.panelBottom(shallowHud.bottom(),raw,1178,display,false)!=shallowHud.bottom()) return 22;
    if (hudFloor.panelBottom(shallowHud.bottom(),raw,1179,display,true)!=shallowHud.bottom()) return 23;
    if (hudFloor.panelBottom(shallowHud.bottom(),raw,1179,QRect(0,0,1920,1200),false)!=shallowHud.bottom()) return 24;
    const QRect deeperHud(0,253,90,34);
    const auto deeperRoot=hudFloor.cap(raw,deeperHud,1179,display,false);
    if (deeperRoot.y()+deeperHud.bottom()!=display.bottom() ||
        hudFloor.panelBottom(shallowHud.bottom(),raw,1179,display,false)!=deeperHud.bottom()) return 25;
    std::puts("Shared desktop geometry, frame lifetime, drag continuity and facing passed");
    return 0;
}
