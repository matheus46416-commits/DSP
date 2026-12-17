#include "OverlayWidget.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPixmap>
#include <QScreen>
#include <QSurfaceFormat>
#include <QTimer>
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
int main(int argc, char **argv) {
    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setAlphaBufferSize(8);
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    const bool layout = app.arguments().size() == 4 && app.arguments()[3] == "layout";
    const bool motion = app.arguments().size() == 4 && app.arguments()[3] == "motion";
    const bool roster = app.arguments().size() == 3 || layout || motion;
    if (app.arguments().size() != 2 && !roster)
        return 2;
    const QDir output(app.arguments()[1]);
    if (!QDir().mkpath(output.absolutePath()))
        return 2;
    OverlayWidget widget;
    if (roster) {
        // Preview the live external definition, never the historical manifest.
        QDir catalogDir(QDir(QCoreApplication::applicationDirPath()).filePath("catalog"));
        if (!catalogDir.exists())
            catalogDir = QDir(QStringLiteral(JACKFROST_SOURCE_DIR)+"/catalog");
        QJsonObject species;
        QDir characters(catalogDir.filePath("characters"));
        for (const auto &name : characters.entryList({"*.json"},QDir::Files,QDir::Name)) {
            QFile file(characters.filePath(name));
            if (!file.open(QIODevice::ReadOnly)) return 2;
            const auto entry = QJsonDocument::fromJson(file.readAll()).object();
            if (entry["id"].toString() == app.arguments()[2]) {
                species = entry;
                break;
            }
        }
        if (species.isEmpty())
            return 2;
        widget.setModelPath(species["model"].toString(), species["animations"].toArray().size() == 1, species["pitch"].toDouble(),
                            species["yaw"].toDouble(), species["clipPath"].toString(),
                            species["renderSize"].toDouble(),
                            species["viewportScale"].toDouble(1),
                            species["animationClips"].toObject(),species["size"].toDouble(1.),species["targetHeightPx"].toInt());
        widget.setVisualSettings(species["visual"].toObject());
        widget.setSpriteDefinitions(species["spriteActions"].toObject(),species["moveAnimations"].toObject());
        widget.setInteractionAnchors(species["interaction"].toObject());
    }
    widget.setProperty("previewTimeMs", 2400);
    widget.move(50, 50);
    widget.show();
    QTimer::singleShot(600, &app, [&] {
        if (!widget.rendererReady()) {
            app.exit(3);
            return;
        }
        if (motion) {
            const std::array<std::pair<QString, double>, 4> samples{{
                {"idle", .5}, {"attack", .54}, {"hurt", .12}, {"victory", .85}}};
            for (const auto &[name, t] : samples) {
                widget.setAnimation(name, 0);
                const auto rest = widget.grabFramebuffer();
                widget.setAnimation(name, t);
                const auto frame = widget.grabFramebuffer();
                if (rest.isNull() || frame.isNull() || rest == frame ||
                    !frame.save(output.filePath(name + ".png"))) {
                    std::cerr << name.toStdString() << " did not animate\n";
                    app.exit(5);
                    return;
                }
            }
            app.exit(0);
            return;
        }
        if (layout) {
            widget.setBattleFacing(true, true);
            const bool right = widget.grabFramebuffer().save(output.filePath("right.png"));
            widget.setBattleFacing(false, true);
            const bool left = widget.grabFramebuffer().save(output.filePath("left.png"));
            widget.setTeam(1);
            widget.showMoveName("E & I");
            const auto teamOne = widget.grabFramebuffer();
            widget.setTeam(2);
            const auto teamTwo = widget.grabFramebuffer();
            const bool labels = teamOne.save(output.filePath("team1.png")) &&
                                teamTwo.save(output.filePath("team2.png"));
            app.exit(right && left && labels ? 0 : 5);
            return;
        }
        QJsonArray results;
        int frames = 0;
        bool valid = true;
        const QStringList clips = {"hurt", "attack", "victory", roster ? "idle" : "exorcise"};
        for (const QString &clip : clips) {
            double duration = clip == "hurt"      ? .65
                              : clip == "attack"  ? 1.2
                              : clip == "victory" ? 2.4
                              : clip == "idle"    ? 2.0
                                                  : 1.6;
            output.mkpath(clip);
            for (int frame = 0; frame <= int(std::ceil(duration * 30)); ++frame) {
                const double t = std::min(frame / 30., duration);
                widget.setAnimation(clip, t);
                auto image = widget.grabFramebuffer().convertToFormat(QImage::Format_RGBA8888);
                int left = image.width(), top = image.height(), right = -1, bottom = -1;
                for (int y = 0; y < image.height(); ++y)
                    for (int x = 0; x < image.width(); ++x)
                        if (image.pixelColor(x, y).alpha() > 2) {
                            left = std::min(left, x);
                            right = std::max(right, x);
                            top = std::min(top, y);
                            bottom = std::max(bottom, y);
                        }
                bool inside = right < 0 || (left > 1 && top > 1 && right < image.width() - 2 &&
                                            bottom < image.height() - 2);
                valid = valid && inside && (clip == "exorcise" || right >= 0);
                bool saved = image.save(
                    output.filePath(clip + QString("/frame-%1.png").arg(frame, 3, 10, QChar('0'))));
                valid = valid && saved;
                results << QJsonObject{{"clip", clip},
                                       {"time", t},
                                       {"left", left},
                                       {"top", top},
                                       {"right", right},
                                       {"bottom", bottom},
                                       {"insideViewport", inside}};
                ++frames;
            }
        }
        QFile json(output.filePath("viewport-validation.json"));
        json.open(QIODevice::WriteOnly);
        json.write(QJsonDocument(results).toJson());
        std::cout << frames
                  << " rendered animation frames; viewport margins: " << (valid ? "PASS" : "FAIL")
                  << '\n';
        if (roster) {
            app.exit(valid ? 0 : 5);
            return;
        }
        widget.setAnimation("exorcise", .8);
        widget.repaint();
        QTimer::singleShot(250, &app, [&, valid]() mutable {
            const auto reference =
                widget.grabFramebuffer().convertToFormat(QImage::Format_RGBA8888);
            const auto geometry = widget.frameGeometry();
            auto native =
                widget.screen()
                    ->grabWindow(0, geometry.x(), geometry.y(), widget.width(), widget.height())
                    .toImage()
                    .convertToFormat(QImage::Format_RGBA8888);
            native.save(output.filePath("native-exorcise.png"));
            QJsonArray witnesses;
            for (bool right : {false, true}) {
                QPoint point(-1, -1);
                int strongest = 0;
                const int from = right ? int(widget.width() * .78) : 10;
                const int to = right ? widget.width() - 10 : int(widget.width() * .22);
                for (int y = int(widget.height() * .68); y < int(widget.height() * .95); ++y)
                    for (int x = from; x < to; ++x) {
                        const auto color = reference.pixelColor(x, y);
                        int score = color.blue() - color.red();
                        if (color.alpha() > 100 && score > strongest) {
                            strongest = score;
                            point = {x, y};
                        }
                    }
                bool visible = false;
                if (point.x() >= 0 && !native.isNull()) {
                    const int x = point.x() * native.width() / widget.width(),
                              y = point.y() * native.height() / widget.height();
                    const auto color = native.pixelColor(x, y);
                    visible = color.blue() > 60 && color.blue() > color.red() + 25;
                }
                witnesses << QJsonObject{{"side", right ? "right" : "left"},
                                         {"x", point.x()},
                                         {"y", point.y()},
                                         {"visibleOnDesktop", visible}};
                valid = valid && visible;
            }
            QFile file(output.filePath("native-seal-validation.json"));
            file.open(QIODevice::WriteOnly);
            file.write(QJsonDocument(witnesses).toJson());
            std::cout << "Native desktop seal edges: " << (valid ? "PASS" : "FAIL") << '\n';
            app.exit(valid ? 0 : 5);
        });
    });
    return app.exec();
}
