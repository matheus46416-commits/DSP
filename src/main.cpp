#include "OverlayWidget.h"
#include "Service.h"
#include "WindowsRenderDefaults.h"
#include <QApplication>
#include <QFontDatabase>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QElapsedTimer>
#include <QImage>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QProcess>
#include <QScreen>
#include <QSurfaceFormat>
#include <QThread>
#include <QTimer>
#include <iostream>
#include <cstdio>
#include <vector>
#include <memory>
#include <algorithm>
#include <cmath>
#include <QRegion>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace {
void formatGL() {
    QSurfaceFormat f;
    f.setRenderableType(QSurfaceFormat::OpenGL);
    f.setProfile(QSurfaceFormat::CoreProfile);
    f.setVersion(3, 3);
    f.setAlphaBufferSize(8);
    f.setDepthBufferSize(24);
    f.setSwapInterval(0);
    QSurfaceFormat::setDefaultFormat(f);
}
// Isolated composition experiment; never starts the service or changes saved data.
int compositionProbe(QApplication &app, bool grouped) {
    const QDir assets(QCoreApplication::applicationDirPath());
    QFile definition(assets.filePath("catalog/characters/Thor.json"));
    if (!definition.open(QIODevice::ReadOnly)) return 3;
    const auto thor = QJsonDocument::fromJson(definition.readAll()).object();
    const QString model = assets.filePath(thor["model"].toString());
    const QString clips = assets.filePath(thor["clipPath"].toString());
    if (thor["id"].toString() != "Thor" || !QFile::exists(model) || !QFile::exists(clips))
        return 3;
    qInfo() << "DSP_COMPOSITION_MODEL" << model << clips;
    QWidget host;
    host.setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    host.setAttribute(Qt::WA_TranslucentBackground);
    std::vector<std::unique_ptr<OverlayWidget>> overlays;
    const QRect area = app.primaryScreen()->availableGeometry();
    host.setGeometry(area);
    QRegion region;
    for (int i = 0; i < 8; ++i) {
        auto overlay = std::make_unique<OverlayWidget>();
        overlay->setModelPath(thor["model"].toString(), false, 0, 0, thor["clipPath"].toString(),
                              float(thor["renderSize"].toDouble()),
                              float(thor["viewportScale"].toDouble(1)));
        overlay->setVisualSettings(thor["visual"].toObject());
        overlay->demonName = "Thor";
        const auto stats = thor["baseStats"].toObject();
        overlay->setVitals(stats["hp"].toInt(), stats["hp"].toInt(),
                           stats["sp"].toInt(), stats["sp"].toInt());
        if (grouped) {
            overlay->setParent(&host, Qt::Widget);
            overlay->setAttribute(Qt::WA_AlwaysStackOnTop);
        }
        const int x = (i % 4) * std::max(0, area.width() - overlay->width()) / 3;
        const int y = (i / 4) * std::max(0, area.height() - overlay->height());
        const QPoint pos(x, y);
        if (overlay->width() > area.width() || overlay->height() > area.height()) {
            qWarning() << "DSP_COMPOSITION viewport too small" << area << overlay->size();
            return 3;
        }
        overlay->move(grouped ? pos : area.topLeft() + pos);
        region |= QRect(pos, overlay->size());
        overlays.push_back(std::move(overlay));
    }
    if (grouped) { host.setMask(region); host.show(); }
    for (auto &overlay : overlays) overlay->show();
    QElapsedTimer animationClock;
    animationClock.start();
    QTimer animationTick;
    QObject::connect(&animationTick, &QTimer::timeout, &app, [&] {
        const double t = std::fmod(animationClock.elapsed() / 1000.0, 2.0);
        QRegion visible;
        for (auto &overlay : overlays) {
            overlay->setAnimation("idle", t);
            if (grouped) {
                // Use the actual alpha-derived shape, not the rectangular viewport.
                QRegion shape = overlay->visualShape().intersected(overlay->rect());
                const int pad = std::clamp(qEnvironmentVariableIntValue("DSP_MASK_PAD"), 0, 8);
                if (pad && !shape.isEmpty()) {
                    const QRegion original = shape;
                    for (int y : {-pad, 0, pad})
                        for (int x : {-pad, 0, pad})
                            shape |= original.translated(x, y);
                    shape &= overlay->rect();
                }
                if (!shape.isEmpty() && overlay->mask() != shape)
                    overlay->setMask(shape);
                visible |= shape.translated(overlay->pos());
            }
        }
        if (grouped && !visible.isEmpty() && host.mask() != visible)
            host.setMask(visible);
    });
    animationTick.start(16);
    QElapsedTimer measured;
    int frames = 0;
    for (auto &overlay : overlays)
        QObject::connect(overlay.get(), &QOpenGLWidget::frameSwapped, &app,
                         [&frames] { ++frames; });
    QTimer::singleShot(5000, &app, [&] {
        frames = 0;
        measured.start();
        QTimer::singleShot(60000, &app, [&] {
            bool ready = true;
            for (auto &overlay : overlays) ready &= overlay->rendererReady();
            qInfo() << "DSP_COMPOSITION grouped=" << grouped << "ready=" << ready
                    << "swapSignals=" << frames << "elapsedMs=" << measured.elapsed()
                    << "model=Thor count=8";
            app.exit(ready && frames > 0 ? 0 : 3);
        });
    });
    const int result = app.exec();
    overlays.clear();
    return result;
}
dsp::CommandResult request(const QStringList &args, bool start, bool defaultSpawn = false) {
    QLocalSocket socket;
    bool coldStart = false;
    socket.connectToServer(dsp::Service::endpoint());
    if (!socket.waitForConnected(200)) {
        if (!start)
            return {false, "DSP indisponível"};
        coldStart = true;
        QDir().mkpath(dsp::Service::dataPath());
        QProcess daemon;
#ifdef Q_OS_WIN
        daemon.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *args) {
            args->flags &= ~CREATE_NEW_CONSOLE;
            args->flags |= CREATE_NO_WINDOW;
        });
#endif
        daemon.setProgram(QCoreApplication::applicationFilePath());
        daemon.setArguments(defaultSpawn ? QStringList{"--daemon", "--default-spawn"} : QStringList{"--daemon"});
        daemon.setStandardInputFile(QProcess::nullDevice());
        daemon.setStandardOutputFile(dsp::Service::dataPath() + "/daemon.log", QIODevice::Append);
        daemon.setStandardErrorFile(dsp::Service::dataPath() + "/daemon.log", QIODevice::Append);
        if (!daemon.startDetached())
            return {false, "Não foi possível iniciar DSP"};
        // The full external catalog is validated before the daemon listens.
        // Keep the validation intact and allow large catalogs to finish.
        QElapsedTimer startupDeadline;
        startupDeadline.start();
        bool connected = false;
        while (startupDeadline.elapsed() < 60000) {
            socket.abort();
            socket.connectToServer(dsp::Service::endpoint());
            if (socket.waitForConnected(100)) {
                connected = true;
                break;
            }
            QThread::msleep(100);
        }
        if (!connected)
            return {false, "DSP não respondeu durante a inicialização em 60 segundos. Consulte " +
                               dsp::Service::dataPath() + "/daemon.log"};
    }
    const auto command = QJsonDocument(QJsonArray::fromStringList(args)).toJson(QJsonDocument::Compact) + '\n';
    if (socket.write(command) != command.size() ||
        (socket.bytesToWrite() && !socket.waitForBytesWritten(3000)))
        return {false, "Falha enviando comando"};
    QByteArray response;
    QElapsedTimer deadline;
    deadline.start();
    while (!response.contains('\n')) {
        response += socket.readAll();
        if (response.contains('\n'))
            break;
        if (socket.state() == QLocalSocket::UnconnectedState)
            return {false, "O renderizador encerrou a conexão antes de responder (consulte daemon.log)"};
        const auto remaining = (coldStart ? 60000 : 10000) - deadline.elapsed();
        if (remaining <= 0)
            return {false, "Tempo de espera da resposta local esgotado (consulte daemon.log)"};
        socket.waitForReadyRead(int(remaining));
    }
    QJsonParseError e;
    const auto doc = QJsonDocument::fromJson(response.left(response.indexOf('\n')), &e);
    if (e.error || !doc.isObject())
        return {false, "Resposta local inválida/incompleta"};
    auto j = doc.object();
    return {j["ok"].toBool(), j["text"].toString()};
}
} // namespace
int main(int argc, char **argv) {
    QStringList args;
    for (int i = 1; i < argc; ++i)
        args << QString::fromLocal8Bit(argv[i]);
    bool daemon = args.value(0) == "--daemon",
         capture = args.value(0) == "--capture-frame" || args.value(0) == "--capture-animation";
    const bool composition = args.value(0) == "--composition-probe";
    if (daemon || capture || composition) {
        if (daemon)
            dsp::applyWindowsRenderDefaults();
        formatGL();
        // Opt-in experiment: share GL contexts across top-level overlay windows.
        // Qt requires this attribute before QApplication construction.
        if (qEnvironmentVariableIntValue("DSP_SHARE_GL_CONTEXTS") == 1)
            QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
        QApplication app(argc, argv);
        app.setStyle("Fusion");
        const int pixelFont = QFontDatabase::addApplicationFont(":/vfx/arena/dsp-pixel.ttf");
        const auto families = QFontDatabase::applicationFontFamilies(pixelFont);
        if (!families.isEmpty()) {
            QFont font(families.first());
            font.setPixelSize(14);
            font.setStyleStrategy(QFont::NoAntialias);
            app.setFont(font);
        }
        app.setStyleSheet(QStringLiteral(R"(
QDialog, QMessageBox, QMenu { background: #020806; color: #43ff9a; font: 13px "DSP Pixel"; }
QLabel, QCheckBox { color: #43ff9a; }
QLabel#dspHeader { color: #38d6ff; background: #0a2a22; border: 1px solid #1d6b8a;
                   padding: 9px; font-weight: bold; }
QLabel#dspStatus { color: #38d6ff; padding: 4px 8px; }
QTabWidget::pane { border: 1px solid #1d6b8a; }
QTabBar::tab { background: #06130e; color: #a5cab9; border: 1px solid #1d6b8a; padding: 9px 16px; }
QTabBar::tab:selected { background: #43ff9a; color: #020806; font-weight: bold; }
QListWidget, QPlainTextEdit, QLineEdit, QComboBox {
    background: #06130e; color: #43ff9a; border: 1px solid #1d6b8a;
    selection-background-color: #0c3a2a; selection-color: #e0ffed; padding: 5px;
}
QListWidget::item { padding: 5px; border-bottom: 1px dotted #165440; }
QPushButton { background: #020806; color: #43ff9a; border: 1px solid #43ff9a; padding: 6px 10px; }
QPushButton:hover, QPushButton:focus { background: #43ff9a; color: #020806; }
QPushButton:disabled { background: #141c18; color: #809388; border-color: #40554a; }
QPushButton#invoke { background: #43ff9a; color: #020806; font-weight: bold; }
QPushButton#invoke:hover, QPushButton#invoke:focus { background: #afffd1; }
QPushButton#teamA, QPushButton#fight { border-color: #ff5a5a; color: #ff8383; }
QPushButton#teamB { border-color: #ffd24a; color: #ffd24a; }
QPushButton#fight, QPushButton#teamA:hover, QPushButton#teamA:focus { background: #ff5a5a; color: #020806; }
QPushButton#fight:hover, QPushButton#fight:focus { background: #ff9393; }
QPushButton#teamB:hover, QPushButton#teamB:focus { background: #ffd24a; color: #020806; }
QCheckBox { spacing: 6px; }
QCheckBox::indicator { width: 12px; height: 12px; border: 1px solid #43ff9a; background: #020806; }
QCheckBox::indicator:checked { background: #43ff9a; border: 2px solid #1d6b8a; }
QMenu { border: 1px solid #1d6b8a; padding: 3px; }
QMenu::item { padding: 5px 24px; }
QMenu::item:selected { background: #43ff9a; color: #020806; }
QMenu::separator { height: 1px; background: #1d6b8a; margin: 4px; }
)"));
        app.setWindowIcon(QIcon(":/icons/dsp.ico"));
        app.setDesktopFileName("dsp");
        args = app.arguments().mid(1);
        app.setApplicationName("DSP");
        app.setOrganizationName("DSP");
        app.setQuitOnLastWindowClosed(false);
        if (composition) {
            if (args.size() != 2 || (args[1] != "grouped" && args[1] != "separate")) return 2;
            return compositionProbe(app, args[1] == "grouped");
        }
        if (capture) {
            const bool animation = args[0] == "--capture-animation";
            if (args.size() != (animation ? 4 : 3)) {
                std::cerr << "--capture-frame MS PNG / --capture-animation NAME MS PNG\n";
                return 2;
            }
            bool valid;
            int ms = args[animation ? 2 : 1].toInt(&valid);
            if (!valid || ms < 0)
                return 2;
            OverlayWidget overlay;
            overlay.setProperty("previewTimeMs", animation ? 2400 : ms);
            if (animation)
                overlay.setAnimation(args[1], ms / 1000.);
            overlay.show();
            QTimer::singleShot(600, &app, [&] {
                auto frame = overlay.grabFramebuffer();
                bool saved = overlay.rendererReady() && !frame.isNull() && frame.save(args.last());
                app.exit(saved ? 0 : 3);
            });
            return app.exec();
        }
        qputenv("DSP_DEFAULT_STARTUP_SPAWN", args.contains("--default-spawn") ? "1" : "0");
        dsp::Service service;
        QString error;
        if (!service.start(&error)) {
            std::cerr << error.toStdString() << '\n';
            return 1;
        }
        return app.exec();
    }
#ifdef Q_OS_WIN
    if (!args.isEmpty()) {
        AttachConsole(ATTACH_PARENT_PROCESS);
        const auto reopenConsole = [](FILE *stream, DWORD id, const char *name, const char *mode) {
            if (GetFileType(GetStdHandle(id)) == FILE_TYPE_CHAR)
                std::freopen(name, mode, stream);
        };
        reopenConsole(stdin, STD_INPUT_HANDLE, "CONIN$", "r");
        reopenConsole(stdout, STD_OUTPUT_HANDLE, "CONOUT$", "w");
        reopenConsole(stderr, STD_ERROR_HANDLE, "CONOUT$", "w");
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    }
#endif
    QCoreApplication app(argc, argv);
    args = app.arguments().mid(1);
    app.setApplicationName("DSP");
    app.setOrganizationName("DSP");
    if (args.value(0) == "--help") {
        std::cout << "DSP [COMANDO ARGUMENTOS...]\nDSP sem argumentos inicia na bandeja. help lista os "
                     "comandos.\n--daemon: renderizador persistente; --capture-frame MS PNG: "
                     "verificação OpenGL.\nDSP_DATA_DIR define uma pasta de dados alternativa. "
                     "Use Abrir terminal no menu da bandeja para o prompt interativo.\n";
        return 0;
    }
    if (!args.isEmpty()) {
        auto r = request(args, true);
        (r.ok ? std::cout : std::cerr) << r.text.toStdString() << '\n';
        return r.ok ? 0 : 2;
    }
    const auto startup = request({"status"}, true, true);
    if (!startup.ok) {
#ifdef Q_OS_WIN
        MessageBoxW(nullptr, reinterpret_cast<LPCWSTR>(startup.text.utf16()), L"DSP", MB_OK | MB_ICONERROR);
#else
        std::cerr << startup.text.toStdString() << '\n';
#endif
    }
    return startup.ok ? 0 : 2;
}
