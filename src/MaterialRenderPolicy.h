#pragma once
#include <QString>
#include <QImage>
#include <algorithm>
namespace dsp {
enum class MaterialAlpha { Opaque=0, Cutout=1, Blend=2 };
struct MaterialRenderPolicy {
    MaterialAlpha alpha=MaterialAlpha::Opaque;
    float cutoff=.5F;
    float opacity=1.F;
    bool smooth=false;
};
inline MaterialRenderPolicy materialRenderPolicy(const QString &mode,const QImage &rgba,
    bool separateMask,bool atlas,bool requestedSmooth,float cutoff=.5F,float opacity=1.F) {
    MaterialRenderPolicy p;
    p.cutoff=std::clamp(cutoff,0.F,1.F);
    p.opacity=std::clamp(opacity,0.F,1.F);
    if(mode=="OPAQUE") {p.alpha=MaterialAlpha::Opaque;p.opacity=1.F;}
    else if(mode=="MASK") p.alpha=MaterialAlpha::Cutout;
    else if(mode=="BLEND" || p.opacity<.999F || separateMask) p.alpha=MaterialAlpha::Blend;
    else {
        // Legacy assets have no explicit alpha mode. Preserve their actual
        // cutouts, but do not make solid texels partially transparent.
        const auto image=rgba.convertToFormat(QImage::Format_RGBA8888);
        for(int y=0;y<image.height() && p.alpha==MaterialAlpha::Opaque;++y) {
            const auto *row=image.constScanLine(y);
            for(int x=0;x<image.width();++x) if(row[4*x+3]<255) {
                p.alpha=MaterialAlpha::Cutout;break;
            }
        }
    }
    // Never interpolate across atlas cells or cutout edges by default.
    p.smooth=requestedSmooth || (!atlas && p.alpha==MaterialAlpha::Opaque);
    return p;
}
}
