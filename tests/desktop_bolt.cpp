#include "DesktopBolt.h"
#include "DesktopEncounter.h"
#include <QApplication>
#include <QPointer>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    for (const QRect monitor :
         {QRect(0, 0, 1920, 1080), QRect(-1440, -250, 1440, 900), QRect(1920, 180, 1600, 900)}) {
        for (int x : {8, monitor.width() / 2, monitor.width() - 10}) {
            const auto hit = monitor.topLeft() + QPoint(x, 650);
            const auto area = dsp::DesktopBolt::boltArea(monitor, hit);
            if (area.top() != monitor.top() || !area.contains(hit) || !monitor.contains(area))
                return 1;
        }
    }
    QWidget owner;
    owner.setGeometry(300, 350, 100, 110);
    owner.show();
    {
        const QRectF ground(10, 72, 80, 24);
        for (const QRect monitor : {QRect(0,0,1920,1080), QRect(-1440,-250,1440,900), QRect(1920,180,1600,900)}) {
            const auto origin = monitor.topLeft() + QPoint(300,350);
            const auto rect = dsp::DesktopEncounter::area(monitor,origin,ground);
            if (rect.top()!=monitor.top() || rect.bottom()+1!=origin.y()) return 5;
        }
        dsp::DesktopEncounter beam(&owner);
        const QPoint origin(300,350);
        const auto rect = dsp::DesktopEncounter::area(QRect(0,0,800,600),origin,ground);
        beam.present(rect,ground.translated(origin),.21f);
        const auto upper = beam.grab().toImage();
        if (!beam.isVisible() || !beam.windowFlags().testFlag(Qt::WindowTransparentForInput)) return 6;
        QImage lower(100,110,QImage::Format_ARGB32_Premultiplied);
        lower.fill(Qt::transparent);
        QPainter p(&lower);
        dsp::Encounter::paint(p,ground,.21f,-350);
        p.end();
        for (int y : {0,upper.height()-1}) {
            int alpha=0;
            for (int x=0;x<upper.width();++x) alpha+=qAlpha(upper.pixel(x,y));
            if (!alpha) return 7;
        }
        if (!qAlpha(lower.pixel(50,0)) || !qAlpha(lower.pixel(50,84))) return 8;
        owner.hide();
        if (beam.isVisible()) return 9;
        owner.show();
    }
    auto target = [&] { return owner.mapToGlobal(owner.rect().center()); };
    QPointer<dsp::DesktopBolt> bolt = new dsp::DesktopBolt(&owner, 1, target);
    QTimer::singleShot(40, &owner, [&] { owner.move(370, 390); });
    QTimer::singleShot(145, &owner, [&] {
        if (!bolt || !bolt->isWindow() || !bolt->isVisible() ||
            !bolt->windowFlags().testFlag(Qt::WindowTransparentForInput) ||
            bolt->geometry().top() != owner.screen()->geometry().top() ||
            bolt->geometry().top() >= owner.geometry().top()) {
            app.exit(2);
            return;
        }
        const auto image = bolt->grab().toImage();
        const QPoint hit = bolt->mapFromGlobal(target());
        if (!image.rect().contains(hit) || !qAlpha(image.pixel(hit.x(), 0)) ||
            !qAlpha(image.pixel(hit))) {
            app.exit(3);
            return;
        }
        if (argc > 1)
            image.save(argv[1]);
    });
    QTimer::singleShot(500, &owner, [&] { app.exit(bolt ? 4 : 0); });
    return app.exec();
}
