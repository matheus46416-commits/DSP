#pragma once
#include <QImage>
#include <QColor>
#include <QRect>
#include <cstdio>
namespace dsp::test {
// Search relative to the actual rendered silhouette, not a fixed screen
// rectangle that changes when model fit, facing or DPI changes.
inline int silhouetteTop(const QImage &base) {
    if (base.isNull()) return -1;
    for (int y=0; y<base.height(); ++y) {
        int first=base.width(), last=-1;
        for (int x=0; x<base.width(); ++x)
            if (base.pixelColor(x,y).alpha()>48) {
                if (first==base.width()) first=x;
                last=x;
            }
        if (last-first>=2) return y;
    }
    return -1;
}
inline bool impactAboveModel(const QImage &base, const QImage &frame, const QColor &color) {
    const int top=silhouetteTop(base);
    if (top<0 || frame.isNull() || base.size()!=frame.size()) return false;
    int count=0;
    QRect found;
    for (int y=0; y<frame.height(); ++y)
        for (int x=0; x<frame.width(); ++x)
            if (frame.pixelColor(x,y)==color && base.pixelColor(x,y).alpha()<=2) {
                found |= QRect(x,y,1,1);
                if (y<top) ++count;
            }
    std::fprintf(stderr,"HUD impact %s: body top=%d, new color bounds=(%d,%d %dx%d), pixels above=%d\n",
                 qPrintable(color.name()),top,found.x(),found.y(),found.width(),found.height(),count);
    return count>=6 && !found.isEmpty() && found.top()<top;
}
inline bool containsColor(const QImage &frame, const QColor &color) {
    for (int y=0; y<frame.height(); ++y)
        for (int x=0; x<frame.width(); ++x)
            if (frame.pixelColor(x,y)==color) return true;
    return false;
}
}
