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
    std::puts("Shared desktop geometry and z-order passed");
    return 0;
}
