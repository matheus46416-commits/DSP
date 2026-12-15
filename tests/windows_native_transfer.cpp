#include "Core.h"
#include "OverlayWidget.h"
#include <QApplication>
#include <QCursor>
#include <QElapsedTimer>
#include <QScreen>
#include <QThread>
#include <QVariant>
#include "WindowsLayeredSurface.h"
#include <cstdio>

int windowsNativeTransfer() {
    // The baseline must belong to the very same pose as the transferred image.
    qputenv("DSP_WINDOWS_LAYERED_INDEPENDENT","1");
    qputenv("DSP_WINDOWS_INDEPENDENT_PBO","0");
    qputenv("DSP_RASTER_HUD","1");
    dsp::DemonCatalog catalog;
    QString error;
    if (!catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR)+"/catalog/demons.json",&error)) {
        std::fprintf(stderr,"%s\n",qPrintable(error));
        return 1;
    }
    const auto *s=catalog.find("Thor");
    if (!s) return 2;
    OverlayWidget widget;
    widget.setProperty("captureFullTransfer",true);
    widget.setModelPath(s->model,s->isStatic(),s->pitch,s->yaw,s->clipPath,
                        s->renderSize,s->viewportScale,s->animationClips,s->size,s->targetHeightPx);
    widget.setVisualSettings(s->visual);
    widget.setVitals(76,100,28,50);
    const auto work=QGuiApplication::primaryScreen()->availableGeometry();
    const int x=QCursor::pos().x()<work.center().x() ? work.right()-220 : work.left()+220;
    widget.move(x-widget.width()/2,work.center().y()-widget.height()/2-100);
    widget.show();
    QElapsedTimer timer;
    timer.start();
    quint64 last=0;
    int idle=0,full=0,restored=0,battle=0;
    while (timer.elapsed()<20000) {
        QApplication::processEvents();
        QThread::msleep(2);
        if (!widget.summonFinished() || widget.independentFramesPresented()==last) continue;
        last=widget.independentFramesPresented();
        const auto reference=widget.property("fullTransfer").value<QImage>();
        const auto transferred=widget.grabFramebuffer();
        if (reference.isNull() || transferred!=reference || widget.visualShape().isEmpty()
            || widget.vitalsPanelBounds().isEmpty()) {
            std::fprintf(stderr,"Native RGBA or HUD mismatch at frame %llu\n",(unsigned long long)last);
            return 3;
        }
        RECT r{};
        const auto hwnd=reinterpret_cast<HWND>(widget.independentWindowId());
        if (!hwnd || !GetWindowRect(hwnd,&r)) return 4;
        const bool cropped=r.right-r.left<reference.width() || r.bottom-r.top<reference.height();
        const bool expectCrop=widget.devicePixelRatioF()==1;
        if (idle<12) {
            if (cropped!=expectCrop) continue;
            if (++idle==12) widget.showImpact(12,false);
        } else if (!cropped && full<3) {
            ++full;
        } else if (restored==12) {
            if (cropped!=expectCrop) continue;
            if (++battle==6) {
                widget.setBattleFacing(true,true);
                widget.currentTurn=true;
                widget.showMoveName("physical");
                widget.setAnimation("attack",.35);
            }
            if (battle==12) {
                std::fprintf(stderr,"Battle HUD and attack match the full RGBA reference\n");
                widget.showImpact(21,false,"WEAK");
                widget.showBattleEffect("impact");
            }
            if (battle>12 && !widget.battleEffectBoundsForTest().isValid()) return 6;
            if (battle==15) {
                std::fprintf(stderr,"Battle effect and damage match the full RGBA reference\n");
                return 0;
            }
        } else if (full==3 && cropped==expectCrop && ++restored==12) {
            std::fprintf(stderr,"Native transfer matches full RGBA before, during and after impact\n");
            widget.setBattleFacing(false,true);
            widget.setTeam(1);
        }
    }
    std::fprintf(stderr,"Transfer timeout idle=%d full=%d restored=%d\n",idle,full,restored);
    return 5;
}
