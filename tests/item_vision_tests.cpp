#include "Service.h"

#include <QApplication>
#include <QCoreApplication>
#include <QImage>
#include <QMap>
#include <QWidget>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPainter>
#include <QSaveFile>
#include <QScreen>
#include <QSurfaceFormat>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool ok, const QString &message) {
    if (!ok) throw std::runtime_error(message.toStdString());
}

void waitForEvents(int milliseconds) {
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < milliseconds) {
        QApplication::processEvents();
        QThread::msleep(10);
    }
}

QImage nativeScreenshot(QScreen &screen) {
    QApplication::processEvents();
    QImage image = screen.grabWindow(0).toImage().convertToFormat(QImage::Format_RGB32);
    require(!image.isNull(), "Native desktop screenshot unavailable");
    image.setDevicePixelRatio(1.0);
    return image;
}

int colorDistance(QRgb a, QRgb b) {
    return std::max({std::abs(qRed(a)-qRed(b)), std::abs(qGreen(a)-qGreen(b)),
                     std::abs(qBlue(a)-qBlue(b))});
}

bool neutralBackdrop(const QImage &image) {
    int total = 0, good = 0;
    for (int y = image.height()/8; y < image.height()*7/8; y += 16)
        for (int x = image.width()/8; x < image.width()*7/8; x += 16) {
            ++total;
            good += colorDistance(image.pixel(x,y), qRgb(36,36,36)) <= 8;
        }
    // An inactive or locked display must never pass as an invisible item.
    // The outer portion is excluded to allow ordinary desktop panels.
    return total > 0 && double(good)/total >= .90;
}

QRect captureRect(QRect logical, QRect monitor, QSize pixels) {
    const double sx = double(pixels.width())/monitor.width();
    const double sy = double(pixels.height())/monitor.height();
    logical.translate(-monitor.topLeft());
    return QRectF(logical.x()*sx, logical.y()*sy,
                  logical.width()*sx, logical.height()*sy).toAlignedRect();
}

QJsonArray rectJson(QRect r) { return {r.x(), r.y(), r.width(), r.height()}; }

struct Foreground {
    int count = 0;
    QRect bounds;
};

Foreground changedPixels(const QImage &image, const QImage &background, QRect region) {
    Foreground result;
    if (image.size() != background.size()) return result;
    region &= image.rect();
    for (int y = region.top(); y <= region.bottom(); ++y)
        for (int x = region.left(); x <= region.right(); ++x)
            if (colorDistance(image.pixel(x,y), background.pixel(x,y)) > 20) {
                ++result.count;
                result.bounds |= QRect(x,y,1,1);
            }
    return result;
}

// Reference pixels come from the decoded catalog images, never from the
// actual item window. Remove only the union of transparent source margins;
// preserve the registration of animated sprites across frames.
QList<QImage> referenceFrames(const QList<QImage> &source) {
    QRect unionBounds;
    for (const auto &image : source)
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (image.pixelColor(x,y).alpha() > 0)
                    unionBounds |= QRect(x,y,1,1);
    QList<QImage> result;
    if (!unionBounds.isValid()) return result;
    for (const auto &image : source)
        result.append(image.rect().contains(unionBounds) ? image.copy(unionBounds) : image);
    return result;
}

// At rest the item contract fits a sprite proportionally into its configured
// side minus four logical pixels, horizontally centers it, and aligns its
// lower raster edge with the physical floor. Match any catalog animation
// frame, allowing one native pixel of sampling/rounding difference.
double landedReferenceScore(const QImage &image, const QImage &background,
                            QRect logical, QRect monitor, const QList<QImage> &frames) {
    if (image.size() != background.size() || frames.isEmpty()) return 0.;
    const QRect region = captureRect(logical,monitor,image.size()) & image.rect();
    if (!region.isValid() || logical.width() <= 4 || logical.height() <= 4) return 0.;
    const QImage actual = image.copy(region);
    const QImage base = background.copy(region);
    const int actualCount = changedPixels(actual,base,actual.rect()).count;
    double best = 0.;
    for (const auto &frame : frames) {
        if (frame.isNull()) continue;
        QSize fitted = frame.size().scaled(logical.size()-QSize(4,4), Qt::KeepAspectRatio);
        fitted.setWidth(std::max(1,fitted.width()));
        fitted.setHeight(std::max(1,fitted.height()));
        const QRect targetLogical(logical.left()+(logical.width()-fitted.width())/2,
                                  logical.bottom()-fitted.height()+1,
                                  fitted.width(),fitted.height());
        const QRect target = captureRect(targetLogical,monitor,image.size()).translated(-region.topLeft());
        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
            QImage expected = base.copy();
            QPainter painter(&expected);
            painter.setRenderHint(QPainter::SmoothPixmapTransform,true);
            painter.drawImage(target.translated(dx,dy),frame);
            painter.end();
            int expectedCount = 0, matches = 0;
            for (int y = 0; y < expected.height(); ++y)
                for (int x = 0; x < expected.width(); ++x) {
                    const auto e = expected.pixel(x,y), b = base.pixel(x,y), a = actual.pixel(x,y);
                    if (colorDistance(e,b) <= 20) continue;
                    ++expectedCount;
                    if (colorDistance(a,b) > 20 && colorDistance(a,e) <= 40) ++matches;
                }
            const int denominator = std::max(expectedCount,actualCount);
            if (denominator > 0) best = std::max(best,double(matches)/denominator);
        }
    }
    return best;
}

QString catalogRoot() {
    const auto overridePath = qEnvironmentVariable("DSP_CATALOG_PATH");
    if (!overridePath.isEmpty()) {
        const QFileInfo selected(overridePath);
        return selected.isDir() ? selected.absoluteFilePath() : selected.absolutePath();
    }
    const QString installed = QCoreApplication::applicationDirPath()+"/catalog";
    if (QDir(installed).exists() || QFileInfo::exists(QCoreApplication::applicationDirPath()+"/models"))
        return installed;
    return QStringLiteral(JACKFROST_SOURCE_DIR)+"/catalog";
}

struct Preview {
    QString id, name;
    int configuredSize = 0;
    QImage reference, falling, landed;
};

void saveImage(const QImage &image, const QDir &output, const QString &name) {
    require(!image.isNull() && image.save(output.filePath(name)), "Save image: "+name);
}

void saveOverview(const QList<Preview> &previews, const QDir &output) {
    if (previews.isEmpty()) return;
    constexpr int columns = 3, w = 510, h = 214;
    const int rows = (int(previews.size())+columns-1)/columns;
    QImage sheet(columns*w,rows*h,QImage::Format_RGB32);
    sheet.fill(QColor("#191919"));
    QPainter p(&sheet);
    p.setPen(Qt::white);
    const auto thumbnail = [&](QRect area, const QImage &image) {
        p.fillRect(area,QColor("#242424"));
        if (image.isNull()) return;
        const QImage scaled = image.scaled(area.size(),Qt::KeepAspectRatio,Qt::FastTransformation);
        p.drawImage(area.topLeft()+QPoint((area.width()-scaled.width())/2,
                                        (area.height()-scaled.height())/2),scaled);
    };
    for (int i = 0; i < previews.size(); ++i) {
        const auto &entry = previews.at(i);
        const QPoint origin((i%columns)*w,(i/columns)*h);
        p.fillRect(QRect(origin+QPoint(4,4),QSize(w-8,h-8)),QColor("#292929"));
        p.drawText(QRect(origin+QPoint(10,9),QSize(w-20,36)),Qt::TextWordWrap,
                   entry.name+" ["+entry.id+"] - "+QString::number(entry.configuredSize)+" px");
        const QStringList labels{"Catalog reference","Falling (native)","Landed (native)"};
        const QList<QImage> images{entry.reference,entry.falling,entry.landed};
        for (int j=0;j<3;++j) {
            const int x=10+j*165;
            p.drawText(origin+QPoint(x,62),labels.at(j));
            thumbnail(QRect(origin+QPoint(x,68),QSize(160,136)),images.at(j));
        }
    }
    p.end();
    saveImage(sheet,output,"overview.png");
}
} // namespace

namespace dsp {
struct ItemVisionTestAccess {
    static int run(const QString &path) {
        auto *screen = QGuiApplication::primaryScreen();
        require(screen != nullptr,"Primary screen unavailable");
        const QRect monitor = screen->geometry();
        require(monitor.width() >= 800 && monitor.height() >= 600,"Desktop must be at least 800x600");
        require(QDir().mkpath(path),"Create audit output directory");
        QTemporaryDir runDirectory(QDir(path).filePath("run-XXXXXX"));
        require(runDirectory.isValid(),"Create isolated run directory");
        runDirectory.setAutoRemove(false);
        const QDir output(runDirectory.path());
        std::cout << "Native item audit artifacts: " << qPrintable(output.path()) << std::endl;

        QTemporaryDir data;
        require(data.isValid(),"Create isolated DSP data directory");
        qputenv("DSP_DATA_DIR",data.path().toUtf8());
        qputenv("DSP_BENCHMARK_CONTROLLED","1");
        qputenv("DSP_ITEMS_DISABLED","1");
        Service service;
        QString error;
        const bool started = service.start(&error);
        require(started,"Start production DSP: "+error);
        for (auto *timer : service.findChildren<QTimer *>(QString(),Qt::FindDirectChildrenOnly)) timer->stop();
        require(service.manager.instances.isEmpty(),"Controlled session must start empty");
        service.config.values["allowDesktopActions"] = false;
        service.config.values["wander"] = false;
        const QString root = catalogRoot();
        const auto invalid = service.itemCatalog.load(root);
        require(invalid.isEmpty(),"Invalid item definitions: "+invalid.join(", "));
        const auto ids = service.itemCatalog.ids();
        require(!ids.isEmpty(),"Production item catalog is empty");

        // A plain backdrop reveals the actual raster and alpha edges without
        // editing assets, hiding dock windows, or changing system settings.
        QWidget backdrop(nullptr,Qt::Window|Qt::FramelessWindowHint|Qt::WindowDoesNotAcceptFocus);
        backdrop.setAttribute(Qt::WA_ShowWithoutActivating);
        backdrop.setStyleSheet("background-color: #242424");
        backdrop.setGeometry(monitor);
        backdrop.show();
        backdrop.raise();
        waitForEvents(500);
        QImage baseline = nativeScreenshot(*screen);
        saveImage(baseline,output,"00-background.png");
        require(neutralBackdrop(baseline),"Native desktop is obstructed or asleep; see 00-background.png");

        QJsonArray results, errors;
        QList<Preview> previews;
        int failures = 0;
        QMap<QString,QList<QImage>> references;
        for (const auto &id : ids) references[id] = referenceFrames(service.itemCatalog.find(id)->frames);

        const auto report = [&] {
            QSaveFile file(output.filePath("report.json"));
            require(file.open(QIODevice::WriteOnly),"Open audit report");
            QJsonObject data{{"catalog",root},{"monitor",rectJson(monitor)},
                {"catalogItemCount",int(ids.size())},{"inspectedIndividualItems",int(previews.size())},
                {"failureCount",failures},{"errors",errors},{"samples",results}};
            const QByteArray bytes=QJsonDocument(data).toJson();
            require(file.write(bytes)==bytes.size() && file.commit(),"Save audit report");
            saveOverview(previews,output);
        };
        const auto reset = [&] {
            service.fallingItems.clear();
            waitForEvents(150);
            baseline = nativeScreenshot(*screen);
            require(neutralBackdrop(baseline),"Desktop became obstructed during item audit");
        };
        const auto spawn = [&](const QString &id,int x) {
            require(service.dropItem(id,x),"Production drop failed: "+id);
        };
        const auto step = [&] {
            // Advance the real physics pathway, keeping GUI and animation
            // events active while leaving unrelated game timers stopped.
            service.tickItems(.05);
            waitForEvents(10);
        };
        const auto land = [&] {
            for (int n=0;n<600;++n) {
                require(!service.fallingItems.empty(),"Items unexpectedly disappeared before landing");
                if (std::all_of(service.fallingItems.begin(),service.fallingItems.end(),
                        [](const auto &item){return item->fall.landedAge>0.;})) {
                    waitForEvents(110);
                    return;
                }
                step();
            }
            require(false,"Item did not land within bounded simulation");
        };
        const auto sample = [&](const Service::DesktopItem &item,const QImage &image,
                                const QString &filename,bool desktop) {
            const QRect logical=item.fall.bounds().toAlignedRect();
            const QRect region=captureRect(logical,monitor,image.size()) & image.rect();
            const QRect cropRegion=captureRect(logical.adjusted(-24,-24,24,24),monitor,image.size()) & image.rect();
            require(cropRegion.isValid(),"Item lies outside the captured monitor: "+item.definition.id);
            const QImage crop=image.copy(cropRegion);
            saveImage(crop,output,filename+".png");
            if (desktop) saveImage(image,output,filename+"-desktop.png");
            const auto foreground=changedPixels(image,baseline,region);
            const auto expanded=changedPixels(image,baseline,cropRegion);
            const bool backgroundOK=neutralBackdrop(image) && image.size()==baseline.size();
            const bool landed=item.fall.landedAge>0.;
            const bool referenceRequired=landed && item.definition.model.isEmpty();
            const double score=referenceRequired ? landedReferenceScore(image,baseline,logical,monitor,
                                                         references.value(item.definition.id)) : -1.;
            const bool geometryOK=!landed || logical.bottom()==monitor.bottom();
            const bool visible=backgroundOK && foreground.count>=std::max(8,region.width()*region.height()/100)
                && foreground.bounds.width()>=2 && foreground.bounds.height()>=2;
            const bool matched=!referenceRequired || score>=.68;
            const bool ok=visible && matched && geometryOK;
            if(!ok) {
                ++failures;
                if(!desktop) saveImage(image,output,filename+"-failure-desktop.png");
            }
            results.append(QJsonObject{{"id",item.definition.id},{"file",filename+".png"},
                {"configuredSizePx",item.definition.size},{"logicalBounds",rectJson(logical)},
                {"windowBounds",rectJson(item.window->geometry())},{"windowVisible",item.window->isVisible()},
                {"captureBounds",rectJson(region)},
                {"observedPixelBounds",rectJson(foreground.bounds)},{"visiblePixels",foreground.count},
                {"contextPixelBounds",rectJson(expanded.bounds)},
                {"outsideExpectedBoxPixels",std::max(0,expanded.count-foreground.count)},
                {"landed",landed},{"logicalFloorOK",geometryOK},
                {"physicalFloorGapPixels",landed && foreground.bounds.isValid() ? image.height()-1-foreground.bounds.bottom() : -1},
                {"backgroundValid",backgroundOK},{"visible",visible},
                {"referenceRequired",referenceRequired},{"referenceScore",score},{"passed",ok}});
            std::cout<<(ok?"PASS ":"FAIL ")<<qPrintable(filename)<<" "<<qPrintable(item.definition.id)
                <<" pixels="<<foreground.count<<" size="<<foreground.bounds.width()<<"x"<<foreground.bounds.height()
                <<" reference="<<score<<" background="<<backgroundOK<<std::endl;
            return crop;
        };

        const auto recordError = [&](const QString &stage,const std::exception &e) {
            ++failures;
            errors.append(QJsonObject{{"stage",stage},{"message",QString::fromUtf8(e.what())}});
            std::cerr<<"FAIL "<<qPrintable(stage)<<": "<<e.what()<<std::endl;
            saveImage(nativeScreenshot(*screen),output,stage+"-failure-desktop.png");
        };
        for (int i=0;i<ids.size();++i) {
            const QString id=ids.at(i);
            const auto *definition=service.itemCatalog.find(id);
            const QString prefix=QString("item-%1").arg(i+1,3,10,QChar('0'));
            Preview preview{id,definition->name,definition->size,{}, {}, {}};
            const auto raw=definition->frames;
            if (!raw.isEmpty()) {
                preview.reference=raw.first();
                for (int f=0;f<raw.size();++f) saveImage(raw.at(f),output,prefix+QString("-reference-%1.png").arg(f));
            }
            try {
                reset();
                spawn(id,monitor.left()+monitor.width()/4);
                require(service.fallingItems.size()==1,"Exactly one requested item must be spawned");
                for (int n=0;n<600 && service.fallingItems.front()->fall.bounds().center().y()<monitor.center().y();++n) {
                    step();
                    require(service.fallingItems.size()==1,"Item disappeared during fall");
                }
                for (int f=0;f<3;++f) {
                    waitForEvents(100);
                    require(service.fallingItems.size()==1,"Item missing during falling capture");
                    const auto &item=*service.fallingItems.front();
                    require(item.fall.landedAge==0.,"Falling checkpoint must precede landing");
                    QImage image=sample(item,nativeScreenshot(*screen),prefix+QString("-fall-%1").arg(f),f==0);
                    if(f==0) preview.falling=image;
                    step();
                }
                land();
                const int samples=std::max(6,2*int(raw.size()));
                for(int f=0;f<samples;++f) {
                    waitForEvents(145);
                    require(service.fallingItems.size()==1,"Item missing during landed capture");
                    const auto &item=*service.fallingItems.front();
                    QImage image=sample(item,nativeScreenshot(*screen),prefix+QString("-land-%1").arg(f),f==0);
                    // Preserve a failing appearance in the overview when one occurs.
                    if(f==0 || !results.last().toObject().value("passed").toBool()) preview.landed=image;
                }
            } catch(const std::exception &e) { recordError(prefix,e); }
            service.fallingItems.clear();
            previews.append(preview);
            report();
        }

        // The production drop cap is three; test all items in groups of up
        // to three, rather than changing the cap to build an artificial grid.
        for (int start=0;start<ids.size();start+=3) {
            const QString prefix=QString("group-%1").arg(start/3+1,3,10,QChar('0'));
            try {
                reset();
                const int count=std::min(3,int(ids.size())-start);
                for(int j=0;j<count;++j) spawn(ids.at(start+j),monitor.left()+monitor.width()*(j+1)/(count+1));
                require(int(service.fallingItems.size())==count,"All requested group items must spawn");
                for (int n=0;n<600;++n) {
                    require(int(service.fallingItems.size())==count,"Group item disappeared during fall");
                    if (std::all_of(service.fallingItems.begin(),service.fallingItems.end(),[&](const auto &item) {
                        return item->fall.bounds().center().y()>=monitor.center().y();
                    })) break;
                    step();
                }
                waitForEvents(100);
                const auto falling=nativeScreenshot(*screen);
                saveImage(falling,output,prefix+"-fall-desktop.png");
                for(int j=0;j<count;++j) {
                    require(service.fallingItems.at(j)->fall.landedAge==0.,"Group falling capture must precede landing");
                    sample(*service.fallingItems.at(j),falling,prefix+QString("-fall-item-%1").arg(j+1),false);
                }
                land();
                require(int(service.fallingItems.size())==count,"All group items must survive landing");
                const auto image=nativeScreenshot(*screen);
                saveImage(image,output,prefix+"-land-desktop.png");
                for(int j=0;j<count;++j) sample(*service.fallingItems.at(j),image,prefix+QString("-land-item-%1").arg(j+1),false);
            } catch(const std::exception &e) { recordError(prefix,e); }
            service.fallingItems.clear();
            report();
        }
        std::cout<<"Item audit: "<<ids.size()<<" catalog items, "<<results.size()<<" visual samples, "<<failures<<" failures. Artifacts: "<<qPrintable(output.path())<<std::endl;
        return failures==0 ? 0 : 1;
    }
};
} // namespace dsp

int main(int argc,char **argv) {
#ifdef Q_OS_LINUX
    if (qEnvironmentVariableIsEmpty("DISPLAY") && qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY")) {
        std::cerr<<"SKIP: native item audit requires a graphical desktop\n";
        return 77;
    }
#endif
    QSurfaceFormat format;
    format.setVersion(3,3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setAlphaBufferSize(8);
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc,argv);
    app.setApplicationName("DSP-item-vision-tests");
    app.setQuitOnLastWindowClosed(false);
    if (QGuiApplication::platformName()=="offscreen" || QGuiApplication::platformName()=="minimal") {
        std::cerr<<"SKIP: native item audit requires OS desktop screenshots\n";
        return 77;
    }
    try {
        return dsp::ItemVisionTestAccess::run(app.arguments().value(1,"native-item-vision"));
    } catch(const std::exception &e) {
        std::cerr<<"Native item audit failed: "<<e.what()<<std::endl;
        return 1;
    }
}
