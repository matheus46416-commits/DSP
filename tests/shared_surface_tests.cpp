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
    std::puts("Shared desktop geometry, frame lifetime and facing passed");
    return 0;
}
