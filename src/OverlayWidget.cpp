#include "AlphaMask.h"
#include "MoveTiming.h"
#include <QCursor>
#include <QEvent>
#include <QGuiApplication>
#include <QLibrary>
#include <QVariant>
#include <QJsonDocument>
#include "OverlayWidget.h"
#include "NocturneVfx.h"
#include "StatusVfx.h"
#include "OverlayGeometry.h"
#include "OverlayMotionTraits.h"

#include <QApplication>
#include <QCache>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QOpenGLShaderProgram>
#include <QOpenGLFramebufferObject>
#include <QOpenGLPaintDevice>
#include <QPointer>
#include <QPainter>
#include <QPolygon>
#include <QRegion>
#include <QResizeEvent>
#include <QScreen>
#include <QShowEvent>
#include <QSurfaceFormat>
#include <QTimer>
#include <glm/gtc/constants.hpp>

#include <assimp/Importer.hpp>
#include <assimp/config.h>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <span>
#include <optional>
#include <string_view>
#include <vector>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLPaintDevice>
#include "WindowsLayeredSurface.h"
#endif

namespace {
#ifdef Q_OS_WIN
// QPainter may switch GL targets internally; always rebind the independent FBO.
class IndependentPaintDevice final : public QOpenGLPaintDevice {
    QOpenGLFramebufferObject &fbo;
public:
    explicit IndependentPaintDevice(QOpenGLFramebufferObject &target)
        : QOpenGLPaintDevice(target.size()), fbo(target) {}
    void ensureActiveTarget() override { fbo.bind(); }
};
// Experimental presentation on the Qt-owned HWND. Qt may repaint over it;
// keep the existing mask path available for comparison and recovery.
bool presentLayeredFrame(QWidget *widget, const unsigned char *rgba, QSize pixels) {
    if (!widget->isWindow() || pixels.isEmpty()) return false;
    HWND hwnd = reinterpret_cast<HWND>(widget->winId());
    RECT rect{};
    if (!GetWindowRect(hwnd, &rect) || rect.right-rect.left != pixels.width()
        || rect.bottom-rect.top != pixels.height()) return false;
    HDC screen = GetDC(nullptr);
    if (!screen) return false;
    HDC dc = CreateCompatibleDC(screen);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = pixels.width();
    info.bmiHeader.biHeight = -pixels.height();
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void *bits = nullptr;
    HBITMAP bitmap = dc ? CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    bool ok = false;
    if (bitmap && bits) {
        auto *dst = static_cast<unsigned char *>(bits);
        for (int y=0; y<pixels.height(); ++y) {
            const auto *src = rgba + size_t(pixels.height()-1-y)*pixels.width()*4;
            for (int x=0; x<pixels.width(); ++x, src+=4, dst+=4) {
                const unsigned char a = src[3];
                dst[0]=std::min(src[2],a); dst[1]=std::min(src[1],a);
                dst[2]=std::min(src[0],a); dst[3]=a;
            }
        }
        HGDIOBJ old = SelectObject(dc, bitmap);
        if (old && old != HGDI_ERROR) {
            const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
            if (!(style & WS_EX_LAYERED)) SetWindowLongPtrW(hwnd, GWL_EXSTYLE, style | WS_EX_LAYERED);
            POINT pos{rect.left,rect.top}, origin{0,0};
            SIZE size{pixels.width(),pixels.height()};
            BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
            ok = UpdateLayeredWindow(hwnd,screen,&pos,&size,dc,&origin,0,&blend,ULW_ALPHA);
            if (!ok && !(style & WS_EX_LAYERED)) SetWindowLongPtrW(hwnd,GWL_EXSTYLE,style);
            SelectObject(dc,old);
        }
    }
    if (bitmap) DeleteObject(bitmap);
    if (dc) DeleteDC(dc);
    ReleaseDC(nullptr,screen);
    return ok;
}
#endif

glm::mat4 rotateAt(glm::vec3 pivot, float angle, glm::vec3 axis) {
    const glm::mat4 identity(1.F);
    return glm::translate(identity, pivot) * glm::rotate(identity, angle, axis) *
           glm::translate(identity, -pivot);
}

glm::mat4 toGlm(const aiMatrix4x4 &matrix) {
    glm::mat4 result(1.0F);
    result[0][0] = matrix.a1;
    result[1][0] = matrix.a2;
    result[2][0] = matrix.a3;
    result[3][0] = matrix.a4;
    result[0][1] = matrix.b1;
    result[1][1] = matrix.b2;
    result[2][1] = matrix.b3;
    result[3][1] = matrix.b4;
    result[0][2] = matrix.c1;
    result[1][2] = matrix.c2;
    result[2][2] = matrix.c3;
    result[3][2] = matrix.c4;
    result[0][3] = matrix.d1;
    result[1][3] = matrix.d2;
    result[2][3] = matrix.d3;
    result[3][3] = matrix.d4;
    return result;
}

aiMatrix4x4 sceneTransform(const aiNode *node) {
    aiMatrix4x4 transform;
    for (; node; node = node->mParent)
        transform = node->mTransformation * transform;
    return transform;
}

void applyStaticSkin(const aiScene &scene, const aiNode &node) {
    for (unsigned int meshIndex : std::span(node.mMeshes, node.mNumMeshes)) {
        auto &mesh = *scene.mMeshes[meshIndex];
        if (!mesh.HasBones())
            continue;

        // Flattening node transforms alone loses the pose of COLLADA skin controllers.
        const aiMatrix4x4 toLocal = sceneTransform(&node).Inverse();
        std::vector<aiVector3D> positions(mesh.mNumVertices), normals(mesh.mNumVertices);
        std::vector<float> weights(mesh.mNumVertices);
        for (const aiBone *bone : std::span(mesh.mBones, mesh.mNumBones)) {
            const aiNode *joint = scene.mRootNode->FindNode(bone->mName);
            if (!joint)
                continue;
            const auto skin = toLocal * sceneTransform(joint) * bone->mOffsetMatrix;
            const auto normalTransform = aiMatrix3x3(skin).Inverse().Transpose();
            for (const auto &influence : std::span(bone->mWeights, bone->mNumWeights)) {
                const unsigned int index = influence.mVertexId;
                positions[index] += (skin * mesh.mVertices[index]) * influence.mWeight;
                if (mesh.HasNormals())
                    normals[index] += (normalTransform * mesh.mNormals[index]) * influence.mWeight;
                weights[index] += influence.mWeight;
            }
        }
        for (unsigned int i = 0; i < mesh.mNumVertices; ++i) {
            if (weights[i] > 0) {
                mesh.mVertices[i] = positions[i] / weights[i];
                if (mesh.HasNormals() && normals[i].SquareLength() > 0)
                    mesh.mNormals[i] = normals[i].Normalize();
            }
        }
    }
    for (const aiNode *child : std::span(node.mChildren, node.mNumChildren))
        applyStaticSkin(scene, *child);
}

} // namespace

OverlayWidget::OverlayWidget(QWidget *parent)
    : QOpenGLWidget(parent), m_importer(std::make_unique<Assimp::Importer>()) {
    // Request a real depth attachment for QOpenGLWidget's backing FBO.
    // Do not depend on platform defaults for animated 3D mesh occlusion.
    QSurfaceFormat surfaceFormat = QSurfaceFormat::defaultFormat();
    surfaceFormat.setDepthBufferSize(std::max(surfaceFormat.depthBufferSize(), 24));
    surfaceFormat.setStencilBufferSize(std::max(surfaceFormat.stencilBufferSize(), 8));
#ifdef Q_OS_LINUX
    surfaceFormat.setSamples(0);
#endif
    setFormat(surfaceFormat);

    m_asyncMaskPbo = qEnvironmentVariableIntValue("DSP_ASYNC_MASK_PBO") == 1;
#ifdef Q_OS_WIN
    m_independentRequested = qEnvironmentVariableIntValue("DSP_WINDOWS_LAYERED_INDEPENDENT") == 1;
    if (m_independentRequested) m_asyncMaskPbo = false;
    m_independentPboEnabled = m_independentRequested &&
        qEnvironmentVariableIntValue("DSP_WINDOWS_INDEPENDENT_PBO") == 1;
#endif
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
#ifdef Q_OS_LINUX
    setWindowFlag(Qt::WindowDoesNotAcceptFocus);
#endif
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_NoSystemBackground);
    setAutoFillBackground(false);
    setFocusPolicy(Qt::NoFocus);
#ifdef Q_OS_LINUX
    setUpdateBehavior(QOpenGLWidget::PartialUpdate);
#else
    setUpdateBehavior(QOpenGLWidget::NoPartialUpdate);
#endif
    // A compact initial size keeps the demon unobtrusive while preserving a
    // readable silhouette on ordinary desktop resolutions.
    setFixedSize(OverlaySize);
    setMask(QRegion(QRect(-1, -1, 1, 1)));
    setMouseTracking(true);

    m_renderTimer = new QTimer(this);
    m_renderTimer->setTimerType(Qt::PreciseTimer);
    m_renderTimer->setInterval(1000 / 30);
    connect(m_renderTimer, &QTimer::timeout, this, &OverlayWidget::renderTick);
    // Observe Qt composition, without introducing a wait or changing cadence.
    if (qEnvironmentVariableIntValue("DSP_PERF") == 1) {
        qtComposeConnection = connect(this, &QOpenGLWidget::aboutToCompose, this, [this] {
            if (qtComposeSample) qtComposeSample->cancel();
            qtComposeSample.emplace(qtComposeProbe, "qtComposeToSwap", true);
        });
        qtSwapConnection = connect(this, &QOpenGLWidget::frameSwapped, this, [this] {
            qtComposeSample.reset();
            PerformanceProbe::Sample pulse(qtSwapProbe, "qtFrameSwapped", true);
        });
    }
}

OverlayWidget::~OverlayWidget() {
    QObject::disconnect(qtComposeConnection);
    QObject::disconnect(qtSwapConnection);
    if (qtComposeSample) qtComposeSample->cancel();
    qtComposeSample.reset();
#ifdef Q_OS_WIN
    m_independentSurface.reset();
#endif
    if (context()) {
        makeCurrent();
#ifdef Q_OS_WIN
        releaseIndependentGl();
#endif
        m_linuxFrameDevice.reset();
        m_linuxFrameFbo.reset();
        resetAsyncMaskReadback();
        destroyGlResources();
        doneCurrent();
    }
}

void OverlayWidget::setVitals(int hp, int maxHp, int sp, int maxSp) {
    const QString hpText = QString("HP %1/%2").arg(hp).arg(maxHp);
    const QString spText = QString("SP %1/%2").arg(sp).arg(maxSp);
    if (hpText != m_hpText || spText != m_spText) {
        m_hpText = hpText;
        m_spText = spText;
        updateInputMask();
    }
}

void OverlayWidget::clearVitals() {
    if (m_hpText.isEmpty() && m_spText.isEmpty()) return;
    m_hpText.clear();
    m_spText.clear();
    m_vitalsPanelBounds = {};
    updateInputMask();
}
void OverlayWidget::showBattleEffect(const QString &effect, const QString &skill) {
    const auto key = dsp::nocturne::resolve(effect, skill);
    m_sharedBoltStrikes = dsp::nocturne::desktopBolt(key) ?
        (key.endsWith("dyne") ? 3 : key.endsWith("onga") ? 2 : 1) : 0;
    m_statusBurst = dsp::status::burst(effect, key);
    if (!QStringList{"hama", "heal", "cleanse", "revive"}.contains(m_statusBurst))
        m_statusBurst.clear();
    if (m_statusBurst == "revive")
        m_introFinished = true;
    m_attackEffect = m_statusBurst.isEmpty() ? dsp::nocturne::clip(key) : dsp::AttackEffect{};
    static const auto rows = [] {
        QMap<QString, int> result;
        QFile manifest(":/vfx/smt_inspired_vfx_atlas.json");
        if (manifest.open(QIODevice::ReadOnly))
            for (const auto &value : QJsonDocument::fromJson(manifest.readAll()).object()["rows"].toArray()) {
                const auto row = value.toObject();
                result.insert(row["id"].toString(), row["row"].toInt());
            }
        return result;
    }();
    m_battleEffectRow = rows.value(effect, rows.value("impact", 11));
    m_battleEffectBody = {};
    m_battlePresentationDuration = !m_statusBurst.isEmpty() ? dsp::status::duration(m_statusBurst) :
        m_attackEffect.frames ? m_attackEffect.duration() : (8 * 1000 + 11) / 12;
    if (m_sharedBoltStrikes)
        m_battlePresentationDuration = std::max(m_battlePresentationDuration, 360 + 150 * (m_sharedBoltStrikes - 1));
    m_battleEffectClock.restart();
    m_battlePresentationClock.restart();
    update();
}

void OverlayWidget::showImpact(int damage, bool missed, const QString &indicator) {
    m_impactIndicator = indicator;
    m_impactText = damage ? QString::number(damage) : missed && indicator.isEmpty() ? QStringLiteral("MISS") : QString();
    m_impactColor = missed ? QColor("#bdbdbd") : QColor("#ff4747");
    m_impactClock.restart();
    updateInputMask();
}

void OverlayWidget::setInteractionAnchors(const QJsonObject &anchors) {
    const auto read = [&](const QString &key, InteractionAnchor &anchor) {
        const auto values = anchors[key].toArray();
        if (values.size() == 4)
            anchor = {{values[0].toDouble(), values[1].toDouble()},
                      {values[2].toDouble(), values[3].toDouble()}};
    };
    read("right", m_rightAnchor);
    read("left", m_leftAnchor);
    const auto size = anchors["size"].toArray();
    if (size.size() == 2)
        m_chestSize = {size[0].toDouble(), size[1].toDouble()};
    m_chestJoint = anchors["joint"].toString();
}

void OverlayWidget::showMoveName(const QString &name) {
    m_moveSprite = m_moveSprites.value(name);
    const auto timing = dsp::moveTiming(m_customMoveAnimations.value(name), m_customSpriteActions);
    m_moveDuration = timing ? timing->duration : 1.2;
    const auto displayName = name == "physical" ? QStringLiteral("ATTACK") : name;
    m_moveName = displayName.toUpper().normalized(QString::NormalizationForm_C);
    m_moveClock.restart();
    updateInputMask();
}

void OverlayWidget::setTeam(int team) {
    if (m_team == team)
        return;
    m_team = team;
    if (!team) {
        m_moveClock.invalidate();
        m_moveSprite.clear();
    }
    updateInputMask();
}

void OverlayWidget::setCombatStatus(const QString &status) {
    const bool pause = status == "freeze" || status == "stone" || status == "sleep";
    const auto now = m_clock.isValid() ? m_clock.elapsed() : 0;
    if (pause && !m_posePaused)
        m_pauseStarted = now;
    else if (!pause && m_posePaused)
        m_pausedTime += now - m_pauseStarted;
    m_posePaused = pause;
    m_combatStatus = status;
}

void OverlayWidget::contextMenuEvent(QContextMenuEvent *event) {
    if (event->reason() != QContextMenuEvent::Mouse) {
        event->ignore();
        return;
    }
    if (!battleReport.isEmpty()) {
        if (onAction)
            onAction("dismiss-report");
        event->accept();
        return;
    }
    if (m_levelBlocked) {
        event->accept();
        return;
    }
    if (event->reason() == QContextMenuEvent::Mouse && !acceptsVisualInput(event->pos())) {
        event->ignore();
        return;
    }
    QMenu menu;
    QAction *replay = menu.addAction(QStringLiteral("Repetir invocação"));
    QMap<QAction *, QString> actions;
    for (const QString &name : {"attack", "hurt", "victory", "exorcise", "ask"})
        if (!m_staticModel || name == "ask" || name == "exorcise")
            actions[menu.addAction(name == "ask" ? QStringLiteral("Pesquisar pergunta no navegador")
                                             : name)] = name;
    actions[menu.addAction(m_wanderIndividual ? "Pausar passeio" : "Ativar passeio")] = "wander-toggle";
    menu.addSeparator();
    if (m_manualTurn)
        actions[menu.addAction("Escolher movimento")] = "manual-move";
    if (!m_menuBattle) {
        if (m_modelPath == "models/Snowman/boneco.glb") {
            auto *gestures = menu.addMenu("Boneco de Neve");
            actions[gestures->addAction("Dançar")] = "snow-dance";
            actions[gestures->addAction("Acenar")] = "snow-wave";
            actions[gestures->addAction("Sentar")] = "snow-sit";
        }
        if (m_modelPath.startsWith("models/Crash/")) {
            auto *crash = menu.addMenu("Crash Bandicoot");
            const QList<QPair<QString, QString>> commands{
                {"Girar","spin"}, {"Pular","jump"}, {"Acenar","wave"}, {"Andar","walk"},
                {"Correr","run"}, {"Sentar","sit"}, {"Dormir","sleep"}, {"Ficar parado","stand"},
                {"Vem cá!","come"}, {"Alternar seguir cursor","follow"},
                {"Alternar autonomia","autonomous"}, {"Alternar posição na barra","floor"},
                {"Ficar parado","stand"}};
            for (const auto &[label, command] : commands)
                actions[crash->addAction(label)] = "crash-" + command;
            auto *skins = crash->addMenu("Aparência");
            for (const auto &skin : {"Original", "Crash2", "Bluey", "Greeny", "Reddy"})
                actions[skins->addAction(skin)] = "crash-skin-" + QString(skin).toLower();
            auto *sizes = crash->addMenu("Tamanho");
            const QStringList sizesText{"Pequeno", "Médio", "Grande", "Gigante"};
            for (int i = 0; i < sizesText.size(); ++i)
                actions[sizes->addAction(sizesText[i])] = QString("crash-size-%1").arg(i);
        }
        auto *tactics = menu.addMenu("Tática");
        const QStringList labels{"Suporte / cura", "Agir livremente", "Apenas ataque", "Controle manual"};
        const QStringList keys{"support", "free", "attack", "manual"};
        for (qsizetype i = 0; i < keys.size(); ++i) {
            auto *entry = tactics->addAction(labels[i]);
            entry->setCheckable(true);
            entry->setChecked(m_tactic == keys[i]);
            actions[entry] = "tactic-" + keys[i];
        }
    }
    auto *teams = menu.addMenu("Atribuir time");
    const QStringList teamNames{"Sem time", "Time A", "Time B"};
    for (int i = 0; i < teamNames.size(); ++i) {
        auto *entry = teams->addAction(teamNames[i]);
        entry->setCheckable(true);
        entry->setChecked(i == m_assignedTeam);
        actions[entry] = QString("assign-team-%1").arg(i);
    }
    actions[menu.addAction("Batalhar")] = "battle-assigned";
    actions[menu.addAction("Abrir painel do DSP")] = "panel";
    QAction *quit = menu.addAction(QStringLiteral("Encerrar DSP"));
    QAction *selected = menu.exec(event->globalPos());
    if (replay && selected == replay && m_ready && !m_inBattle && m_action == "idle") {
        m_clock.restart();
        m_introFinished = false;
        updateInputMask();
        update();
    } else if (selected == quit) {
        if (onAction)
            onAction("quit");
        else
            QCoreApplication::quit();
    } else if (actions.contains(selected)) {
        const QString name = actions[selected];
        if (name == "ask") {
            bool ok = false;
            const auto text = QInputDialog::getText(this, "DSP", "Pesquisar pergunta no navegador",
                                                    QLineEdit::Normal, {}, &ok);
            if (ok && !text.isEmpty() && onCommand)
                qInfo().noquote() << onCommand("ask " + text);
        } else if (onAction)
            onAction(name);
    }
}

bool OverlayWidget::event(QEvent *event) {
#ifdef Q_OS_LINUX
    if (event->type()==QEvent::WinIdChange)
        setProperty("_dspInputCanvas",QVariant());
#endif
    if (event->type() == QEvent::UpdateRequest) {
        PerformanceProbe::Sample sample(qtUpdateProbe, "qtUpdateRequest", true);
        return QOpenGLWidget::event(event);
    }
    return QOpenGLWidget::event(event);
}

void OverlayWidget::paintEvent(QPaintEvent *event) {
    PerformanceProbe::Sample sample(qtPaintProbe, "qtPaintEvent", true);
    QOpenGLWidget::paintEvent(event);
    const int flash = sharedBoltFlashOpacity();
    if (flash <= 0) return;
    const auto body = visualShape().intersected(
        QRegion(logicalVisualBounds().translated(canvasOriginOffset())));
    if (body.isEmpty()) return;
    QPainter painter(this);
    painter.setClipRegion(body);
    painter.setOpacity(flash / 255.);
    painter.fillRect(body.boundingRect(), Qt::white);
}

void OverlayWidget::resizeEvent(QResizeEvent *event) {
#ifdef Q_OS_LINUX
    // Qt can recreate the native surface even with unchanged alpha runs.
    setProperty("_dspInputCanvas",QVariant());
#endif
    QOpenGLWidget::resizeEvent(event);
    if (qEnvironmentVariableIntValue("DSP_PERF") == 1)
        qInfo() << "DSP_PERF_CANVAS" << m_modelPath << size() << "dpr" << devicePixelRatioF();
    updateInputMask();
}

void OverlayWidget::refreshRenderInterval() {
    const int fps = dsp::visualRenderFps(m_visual, m_action,
                                        qEnvironmentVariableIntValue("DSP_RENDER_FPS"));
    int interval = renderIntervalMs(m_modelPath.endsWith(".png", Qt::CaseInsensitive), fps);
#ifdef Q_OS_WIN
    if(property("_dspSharedProducer").toBool() && !property("previewTimeMs").isValid() && qEnvironmentVariableIntValue("DSP_WINDOWS_UNLIMITED_RENDER")==0)
        interval=std::max(interval, 40); // 25 FPS ceiling per producer on older hardware
#endif
    // Updating an active QTimer restarts it; avoid that when the cadence
    // is unchanged. The central clock reads the same live interval.
    if (m_renderTimer && m_renderTimer->interval() != interval)
        m_renderTimer->setInterval(interval);
}

void OverlayWidget::showEvent(QShowEvent *event) {
#ifdef Q_OS_LINUX
    setProperty("_dspInputCanvas",QVariant());
#endif
    QOpenGLWidget::showEvent(event);
    m_renderFrameClock.invalidate();
    refreshRenderInterval();
    if (qEnvironmentVariableIntValue("DSP_CENTRAL_RENDER_TICK") == 1) {
        // A single application-owned clock coordinates visible overlays.
        // Connections are automatically removed when an overlay is destroyed.
        static QTimer *clock = [] {
            auto *timer = new QTimer(QCoreApplication::instance());
            timer->setTimerType(Qt::PreciseTimer);
            timer->start(1);
            return timer;
        }();
        m_renderTimer->stop();
        QObject::disconnect(m_centralRenderConnection);
        m_centralRenderConnection = connect(clock, &QTimer::timeout, this, [this, last = QElapsedTimer{}]() mutable {
            if (!isVisible()) { last.invalidate(); return; }
            if (!last.isValid() || last.elapsed() >= m_renderTimer->interval()) {
                last.restart();
                renderTick();
            }
        });
    } else {
        m_renderTimer->start();
    }
    updateInputMask();
}

void OverlayWidget::hideEvent(QHideEvent *event) {
    if (qtComposeSample) qtComposeSample->cancel();
    qtComposeSample.reset();
    QObject::disconnect(m_centralRenderConnection);
    m_renderTimer->stop();
#ifdef Q_OS_WIN
    if (m_independentSurface) m_independentSurface->hide();
    m_independentPboReset = true;
#endif
    QOpenGLWidget::hideEvent(event);
}

QPaintDevice *OverlayWidget::renderPaintDevice() {
    if (m_linuxFrameActive && m_linuxFrameDevice) return m_linuxFrameDevice.get();
#ifdef Q_OS_WIN
    if (m_independentPaintDevice) return m_independentPaintDevice;
#endif
    return this;
}

void OverlayWidget::setStraightAlphaBlend() {
#if defined(Q_OS_LINUX) || defined(Q_OS_WIN)
    if (m_linuxFrameActive) {
        glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        return;
    }
#endif
#ifdef Q_OS_WIN
    if (m_independentPaintDevice) {
        // Straight shader output over premultiplied pixels; avoid squaring alpha.
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        return;
    }
#endif
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
}

void OverlayWidget::renderTick() {
    PerformanceProbe::Sample tick(renderTickProbe, "renderTick", true);
#ifdef Q_OS_WIN
    if (m_independentRequested && !property("_dspSharedProducer").toBool() && isWindow() && !property("previewTimeMs").isValid()
        && isVisible() && context() && m_ready) {
        if (renderIndependentFrame()) return;
    }
#endif
    update();
}

#ifdef Q_OS_WIN
void OverlayWidget::resetIndependentReadback() {
    if (m_independentFence) {
        glDeleteSync(m_independentFence);
        m_independentFence = nullptr;
    }
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    if (m_independentPbo) {
        glDeleteBuffers(1, &m_independentPbo);
        m_independentPbo = 0;
    }
    m_independentPboRect = {};
    m_independentPboReset = false;
}

bool OverlayWidget::readIndependentPixels(QSize pixels) {
    const int x=m_independentReadRect.x();
    const int y=m_independentFbo->height()-m_independentReadRect.bottom()-1;
    const auto byteCount = GLsizeiptr(std::size_t(pixels.width()) * pixels.height() * 4);
    const auto syncRead = [&] {
        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        if (m_independentPboEnabled) {
            PerformanceProbe::Sample sync(independentPboSyncProbe, "independentPboSync", true);
            glReadPixels(x, y, pixels.width(), pixels.height(), GL_RGBA, GL_UNSIGNED_BYTE, m_shapePixels.data());
        } else {
            glReadPixels(x, y, pixels.width(), pixels.height(), GL_RGBA, GL_UNSIGNED_BYTE, m_shapePixels.data());
        }
    };
    // Only stable idle can be a frame behind. State changes, hover, battles,
    // drag, effects and visibility changes must present the freshly rendered image.
    const bool eligible = m_independentPboEnabled && m_introFinished &&
        m_action == "idle" && !m_inBattle && !m_menuBattle && !m_team &&
        !m_shapeDirty && !m_leftPressed && !m_dragging &&
        !m_moveClock.isValid() && !m_impactClock.isValid() &&
        !m_battleEffectClock.isValid() && battleReport.isEmpty() &&
        !independentPointerOver();
    if (m_independentPboReset || (m_independentPbo && (!eligible || m_independentPboRect != m_independentReadRect)))
        resetIndependentReadback();
    if (!eligible) {
        syncRead();
        return glGetError() == GL_NO_ERROR;
    }

    const QRectF currentBody = m_inputBody;
    bool consumed = false;
    if (m_independentFence) {
        const GLenum ready = glClientWaitSync(m_independentFence, 0, 0);
        if (ready == GL_ALREADY_SIGNALED || ready == GL_CONDITION_SATISFIED) {
            PerformanceProbe::Sample sample(independentPboConsumeProbe, "independentPboConsume", true);
            glBindBuffer(GL_PIXEL_PACK_BUFFER, m_independentPbo);
            const void *mapped = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, byteCount, GL_MAP_READ_BIT);
            if (mapped) {
                std::memcpy(m_shapePixels.data(), mapped, std::size_t(byteCount));
                consumed = glUnmapBuffer(GL_PIXEL_PACK_BUFFER) == GL_TRUE;
            }
            if (!consumed) sample.cancel();
        }
        // Never wait for an unfinished fence or reuse a busy buffer's storage.
        if (!consumed) resetIndependentReadback();
        else {
            glDeleteSync(m_independentFence);
            m_independentFence = nullptr;
        }
    }
    if (!m_independentPbo) {
        glGenBuffers(1, &m_independentPbo);
        if (!m_independentPbo) return false;
        glBindBuffer(GL_PIXEL_PACK_BUFFER, m_independentPbo);
        glBufferData(GL_PIXEL_PACK_BUFFER, byteCount, nullptr, GL_STREAM_READ);
        m_independentPboRect = m_independentReadRect;
    }
    glBindBuffer(GL_PIXEL_PACK_BUFFER, m_independentPbo);
    glReadPixels(x, y, pixels.width(), pixels.height(), GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    m_independentFence = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glFlush();
    if (!m_independentFence || glGetError() != GL_NO_ERROR) return false;

    if (consumed) {
        m_inputBody = m_independentPendingBody;
        ++m_independentPboConsumed;
    } else {
        // Bootstrap or a late GPU: keep the current frame, never present stale
        // or uninitialized bytes. The next tick can consume this submission.
        syncRead();
    }
    m_independentPendingBody = currentBody;
    return glGetError() == GL_NO_ERROR;
}

void OverlayWidget::releaseIndependentGl() {
    resetIndependentReadback();
    m_independentDevice.reset();
    m_independentFbo.reset();
    m_independentOffscreen.reset();
}

void OverlayWidget::disableIndependentPresentation(const char *reason) {
    qWarning() << "DSP independent layered fallback:" << demonName << reason;
    m_independentRequested = false;
    m_independentActive = false;
    if (m_independentSurface) m_independentSurface->hide();
    m_leftPressed = m_dragging = m_dragMoved = false;
    m_independentSurface.reset();
    m_shapeDirty = true;
    m_hasMaskSample = false;
    if (context() && context()->isValid()) {
        makeCurrent();
        releaseIndependentGl();
        doneCurrent();
    }
    setUpdatesEnabled(true);
    update();
}

QImage OverlayWidget::grabFramebuffer() {
    if (!m_independentActive || !m_independentFbo) return QOpenGLWidget::grabFramebuffer();
    const QSize pixels = m_independentPresentedRect.size();
    if (m_shapePixels.size() != std::size_t(pixels.width()) * pixels.height() * 4) return {};
    QImage raw(m_shapePixels.data(), pixels.width(), pixels.height(), pixels.width()*4,
               QImage::Format_RGBA8888_Premultiplied);
    auto image = raw.mirrored(false, true);
    if (pixels!=m_independentFbo->size()) {
        QImage canvas(m_independentFbo->size(),image.format());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        painter.drawImage(m_independentPresentedRect.topLeft(),image);
        painter.end();
        image=std::move(canvas);
    }
    image.setDevicePixelRatio(devicePixelRatioF());
    return image;
}

void OverlayWidget::raise() {
    QOpenGLWidget::raise();
    if (m_independentSurface) m_independentSurface->raise();
}

quintptr OverlayWidget::independentWindowId() const {
    return m_independentSurface ? reinterpret_cast<quintptr>(m_independentSurface->handle()) : 0;
}

bool OverlayWidget::independentPointerOver() const {
    return m_independentSurface && m_independentSurface->pointerOver();
}

bool OverlayWidget::renderIndependentFrame() {
    PerformanceProbe::Sample total(independentFrameProbe, "independentFrame");
    // Qt stays logically visible for Service geometry and lifecycle. After the
    // first native frame its region is empty and automatic paints are disabled.
    // Rendering uses the initialized context on an independent offscreen surface.
    if (!m_independentOffscreen) {
        m_independentOffscreen = std::make_unique<QOffscreenSurface>(screen());
        m_independentOffscreen->setFormat(context()->format());
        m_independentOffscreen->create();
    }
    bool current;
    {
        PerformanceProbe::Sample contextSample(independentContextProbe, "independentContext");
        current = m_independentOffscreen->isValid() && context()->makeCurrent(m_independentOffscreen.get());
        if (!current) contextSample.cancel();
    }
    if (!current) {
        total.cancel();
        disableIndependentPresentation("offscreen context unavailable");
        return false;
    }
    const qreal dpr = devicePixelRatioF();
    const QSize pixels = size() * dpr;
    RECT nativeRect{};
    if (pixels.isEmpty() || !GetWindowRect(reinterpret_cast<HWND>(winId()), &nativeRect)
        || nativeRect.right-nativeRect.left != pixels.width()
        || nativeRect.bottom-nativeRect.top != pixels.height()) {
        context()->doneCurrent();
        total.cancel();
        disableIndependentPresentation("native geometry/DPI mismatch");
        return false;
    }
    {
    PerformanceProbe::Sample setup(independentSetupProbe, "independentSetup");
    // Clear residual errors from Qt's initial backing-FBO paint; validate this frame separately.
    for (int j=0; j<16 && glGetError()!=GL_NO_ERROR; ++j) {}
    if (!m_independentFbo || m_independentFbo->size() != pixels) {
        m_independentDevice.reset();
        QOpenGLFramebufferObjectFormat format;
        format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
        format.setInternalTextureFormat(GL_RGBA8);
        m_independentFbo = std::make_unique<QOpenGLFramebufferObject>(pixels, format);
        m_independentDevice = std::make_unique<IndependentPaintDevice>(*m_independentFbo);
    }
    if (!m_independentFbo->isValid() || !m_independentFbo->bind()) {
        context()->doneCurrent();
        total.cancel();
        setup.cancel();
        disableIndependentPresentation("offscreen framebuffer unavailable");
        return false;
    }
    m_independentDevice->setDevicePixelRatio(dpr);
    m_independentPaintDevice = m_independentDevice.get();
    glViewport(0, 0, pixels.width(), pixels.height());
    glClearColor(0.F, 0.F, 0.F, 0.F);
    resizeGL(width(), height());
    }
    m_independentReadRect=QRect(QPoint(),pixels);
    m_independentPixelsReady=false;
    paintGL();
    m_independentPaintDevice = nullptr;
    if (!m_independentFbo->bind()) {
        context()->doneCurrent();
        total.cancel();
        disableIndependentPresentation("offscreen framebuffer lost");
        return false;
    }
    const auto transfer=m_independentReadRect.size();
    m_shapePixels.resize(std::size_t(transfer.width())*transfer.height()*4);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
#ifdef DSP_TEST_NATIVE_TRANSFER
    if (property("captureFullTransfer").toBool()) {
        QImage reference(pixels,QImage::Format_RGBA8888_Premultiplied);
        glReadPixels(0,0,pixels.width(),pixels.height(),GL_RGBA,GL_UNSIGNED_BYTE,reference.bits());
        setProperty("fullTransfer",reference.mirrored(false,true));
    }
#endif
    if (m_independentPixelsReady) {
        // A pending GPU snapshot must not outlive the transition to CPU composition.
        if (m_independentPbo || m_independentPboReset) resetIndependentReadback();
    } else {
        PerformanceProbe::Sample read(independentReadProbe, "independentRead", true);
        if (!readIndependentPixels(transfer)) {
            read.cancel();
            total.cancel();
            m_independentFbo->release();
            context()->doneCurrent();
            disableIndependentPresentation("independent pixel readback failed");
            return false;
        }
    }
    const GLenum readError = glGetError();
    {
        PerformanceProbe::Sample release(independentReleaseProbe, "independentRelease");
        m_independentFbo->release();
        context()->doneCurrent();
    }
    if (readError != GL_NO_ERROR) {
        qWarning() << "DSP independent GL error:" << Qt::hex << readError;
        total.cancel();
        disableIndependentPresentation("OpenGL rendering/readback error");
        return false;
    }
    if (!m_independentSurface) {
        m_independentSurface = std::make_unique<dsp::WindowsLayeredSurface>();
        m_independentSurface->setInput([this](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) -> std::optional<LRESULT> {
            if (msg == WM_CAPTURECHANGED) {
                if (m_leftPressed) {
                    const bool ended = m_dragging && m_dragMoved;
                    m_leftPressed = m_dragging = m_dragMoved = false;
                    if (ended && onDragEnd) onDragEnd();
                }
                return 0;
            }
            if (msg == WM_SETCURSOR && LOWORD(lp) == HTCLIENT) {
                const int id = m_dragging && m_dragMoved ? 32649 :
                    (m_introFinished && m_action != "exorcise" && acceptsVisualInput(mapFromGlobal(QCursor::pos())) ? 32649 : 32512);
                SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(id)));
                return TRUE;
            }
            if (msg != WM_MOUSEMOVE && msg != WM_LBUTTONDOWN && msg != WM_LBUTTONUP &&
                msg != WM_LBUTTONDBLCLK && msg != WM_RBUTTONUP) return std::nullopt;
            const QPoint global = QCursor::pos();
            const qreal scale = devicePixelRatioF();
            const QPointF local((GET_X_LPARAM(lp)+m_independentPresentedRect.x())/scale,
                                (GET_Y_LPARAM(lp)+m_independentPresentedRect.y())/scale);
            const auto modifiers = QGuiApplication::queryKeyboardModifiers();
            if (msg == WM_RBUTTONUP) {
                QContextMenuEvent event(QContextMenuEvent::Mouse, local.toPoint(), global, modifiers);
                contextMenuEvent(&event);
                return 0;
            }
            Qt::MouseButtons buttons = Qt::NoButton;
            if (wp & MK_LBUTTON) buttons |= Qt::LeftButton;
            if (wp & MK_RBUTTON) buttons |= Qt::RightButton;
            if (wp & MK_MBUTTON) buttons |= Qt::MiddleButton;
            const QEvent::Type type = msg == WM_MOUSEMOVE ? QEvent::MouseMove :
                msg == WM_LBUTTONUP ? QEvent::MouseButtonRelease :
                msg == WM_LBUTTONDBLCLK ? QEvent::MouseButtonDblClick : QEvent::MouseButtonPress;
            QMouseEvent event(type, local, QPointF(global), msg == WM_MOUSEMOVE ? Qt::NoButton : Qt::LeftButton, buttons, modifiers);
            switch (msg) {
            case WM_MOUSEMOVE: mouseMoveEvent(&event); break;
            case WM_LBUTTONDOWN: mousePressEvent(&event); break;
            case WM_LBUTTONUP: mouseReleaseEvent(&event); break;
            case WM_LBUTTONDBLCLK: mouseDoubleClickEvent(&event); break;
            }
            return 0;
        });
    }
    bool ok;
    {
        PerformanceProbe::Sample present(independentPresentProbe, "independentPresent", true);
        ok = m_independentSurface->present(m_shapePixels.data(), transfer.width(), transfer.height(),
            POINT{nativeRect.left+m_independentReadRect.x(),nativeRect.top+m_independentReadRect.y()});
        if (!ok) present.cancel();
    }
    if (!ok) {
        total.cancel();
        disableIndependentPresentation("UpdateLayeredWindow failed");
        return false;
    }
    m_independentPresentedRect=m_independentReadRect;
    // Preserve existing Service/effect geometry without applying an HWND mask.
    {
        PerformanceProbe::Sample shape(independentShapeProbe, "independentShape");
        static const bool fastAlphaScan = qEnvironmentVariable("DSP_ALPHA_SCAN_FAST") != "0";
        dsp::alphaMaskBands(m_shapePixels.data(), transfer, dpr==1 ? transfer : size(), dpr, m_shapeBands, fastAlphaScan);
        for(auto &band:m_shapeBands) band.translate(m_independentPresentedRect.topLeft());
        dsp::refreshAlphaRegion(m_shapeBands, m_cachedShapeBands, m_visibleShape);
    }
    m_hasMaskSample = true;
    m_shapeDirty = false;
    ++m_independentFrames;
    if (!m_independentActive) {
        m_independentActive = true;
        setMask(QRegion(QRect(-1, -1, 1, 1)));
        setUpdatesEnabled(false);
        qInfo() << "DSP independent layered active:" << demonName;
    }
    return true;
}
#endif

QString OverlayWidget::assetPath() const {
    const QString modelName = m_modelPath.isEmpty() ? QStringLiteral("model.DAE") : m_modelPath;
    const QStringList locations{
        QDir(QCoreApplication::applicationDirPath()).absoluteFilePath(modelName),
        QDir::current().absoluteFilePath(modelName),
        QDir(QStringLiteral(JACKFROST_SOURCE_DIR)).absoluteFilePath(modelName),
    };

    for (const QString &path : locations) {
        if (QFileInfo(path).isFile()) {
            return path;
        }
    }
    return {};
}

bool OverlayWidget::loadModel() {
    const QString model = assetPath();
    if (model.isEmpty()) {
        qCritical() << "Model not found:" << m_modelPath;
        return false;
    }

    unsigned int flags = aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                         aiProcess_JoinIdenticalVertices | aiProcess_LimitBoneWeights |
                         aiProcess_ImproveCacheLocality;
    m_scene = m_importer->ReadFile(model.toUtf8().constData(), flags);
    if (!m_scene || !m_scene->mRootNode) {
        qCritical().noquote() << "Assimp could not load" << model << ':'
                              << m_importer->GetErrorString();
        return false;
    }

    // Assimp retains COLLADA's root node as the centimetre-to-metre and
    // up-axis conversion. Bone offsets are expressed before that conversion,
    // so it must stay in the final skinning matrices. Cancelling it would
    // render this model about 39 times too large and entirely outside camera.
    if (!m_animationClips.isEmpty() && !m_clips.loadAssimp(m_scene, m_animationClips, model)) {
        qCritical() << "GLB animation mapping does not match embedded animation names in" << model;
        return false;
    }
    m_globalInverse = glm::mat4(1.0F);
    std::fill(m_boneMatrices.begin(), m_boneMatrices.end(), glm::mat4(1.0F));

    Assimp::Importer fittingImporter;
    const aiScene *fittingScene = m_scene;
    if (m_clips.usesImportedAnimations()) {
        const auto yaw = glm::rotate(glm::mat4(1.F), glm::radians(m_modelYaw), glm::vec3(0, 1, 0));
        const auto orientation = glm::rotate(yaw, glm::radians(m_modelPitch), glm::vec3(1, 0, 0));
        if (!AnimationLibrary::fitAssimp(m_scene, m_renderSize > 0.F ? m_renderSize : 2.55F,
                                         orientation, m_modelFit)) {
            qCritical() << "Invalid embedded-model bounds:" << model;
            return false;
        }
    } else if (m_staticModel || !m_clipPath.isEmpty()) {
        auto &importer = m_staticModel || !m_clips.rig().isEmpty() ? *m_importer : fittingImporter;
        const auto rig = m_clips.rig();
        if (!rig.isEmpty()) {
            // Preserve mesh identities for rigid props while flattening model transforms.
            importer.SetPropertyBool(AI_CONFIG_PP_PTV_KEEP_HIERARCHY, true);
        } else if (!m_staticModel) {
            QString fittingModel = model;
            if (m_modelPath.startsWith("models/Minecraft/Steve/gear-"))
                fittingModel = QFileInfo(model).dir().absoluteFilePath("../steve.dae");
            fittingScene = importer.ReadFile(fittingModel.toUtf8().constData(), flags);
        }
        if (!fittingScene)
            return false;
        applyStaticSkin(*fittingScene, *fittingScene->mRootNode);
        fittingScene = importer.ApplyPostProcessing(aiProcess_PreTransformVertices);
        if (!fittingScene)
            return false;
        if (m_staticModel || !rig.isEmpty())
            m_scene = fittingScene;
        const auto yaw = glm::rotate(glm::mat4(1.0F), glm::radians(m_modelYaw),
                                     glm::vec3(0, 1, 0));
        const auto orientation = glm::rotate(yaw, glm::radians(m_modelPitch), glm::vec3(1, 0, 0));
        glm::vec3 low(std::numeric_limits<float>::max());
        glm::vec3 high(std::numeric_limits<float>::lowest());
        for (const aiMesh *mesh : std::span(fittingScene->mMeshes, fittingScene->mNumMeshes)) {
            for (const aiVector3D &vertex : std::span(mesh->mVertices, mesh->mNumVertices)) {
                const glm::vec3 point = orientation * glm::vec4(vertex.x, vertex.y, vertex.z, 1);
                low = glm::min(low, point);
                high = glm::max(high, point);
            }
        }
        const glm::vec3 size = high - low;
        const float extent = std::max(size.y, std::hypot(size.x, size.z));
        if (!std::isfinite(extent) || extent <= 0)
            return false;
        const glm::vec3 ground = {(low.x + high.x) / 2, low.y, (low.z + high.z) / 2};
        const float scale = (m_renderSize > 0 ? m_renderSize : 2.55F) / extent;
        const auto centered = glm::translate(glm::mat4(1.0F), -ground) * orientation;
        if (!rig.isEmpty()) {
            m_rigFit = glm::scale(glm::mat4(1.0F), glm::vec3(1.0F / size.y)) * centered;
            m_modelFit = glm::scale(glm::mat4(1.0F), glm::vec3(size.y * scale));
        } else {
            m_modelFit = glm::scale(glm::mat4(1.0F), glm::vec3(scale)) * centered;
        }
    } else if (m_renderSize > 0) {
        m_modelFit = glm::scale(glm::mat4(1.0F), glm::vec3(m_renderSize));
    }

    const auto rig = m_clips.rig();
    if (!rig.isEmpty()) {
        const auto coordinates = [](const QJsonValue &value) {
            const auto p = value.toArray();
            return glm::vec3(p[0].toDouble(), p[1].toDouble(), p[2].toDouble());
        };
        for (auto it = rig.constBegin(); it != rig.constEnd(); ++it) {
            const auto segment = it.value().toArray();
            if (segment.size() != 2 || segment[0].toArray().size() != 3 ||
                segment[1].toArray().size() != 3)
                return false;
            const auto start = coordinates(segment[0]), end = coordinates(segment[1]);
            if (glm::dot(end - start, end - start) < 1.e-8F)
                return false;
            m_rig.push_back({it.key(), start, end, boneIndex(it.key().toStdString())});
        }
        if (m_rig.size() < 2)
            return false;
    }
    std::vector<const aiNode *> owners(m_scene->mNumMeshes);
    const auto collectOwners = [&](auto &&self, const aiNode *node) -> void {
        for (auto mesh : std::span(node->mMeshes, node->mNumMeshes))
            owners[mesh] = node;
        for (const auto *child : std::span(node->mChildren, node->mNumChildren))
            self(self, child);
    };
    collectOwners(collectOwners, m_scene->mRootNode);

    m_meshes.reserve(m_scene->mNumMeshes);
    for (unsigned int index = 0; index < m_scene->mNumMeshes; ++index) {
        if (!createMesh(index, owners[index]))
            return false;
    }

    if (m_clips.usesImportedAnimations()) prepareImportedCanvas();
    qInfo() << "Loaded" << m_scene->mNumMeshes << "meshes and" << m_bones.size()
            << "weighted joints from" << model;
    return true;
}

void OverlayWidget::prepareImportedCanvas() {
    // Use actual native clips and the same skin offsets as the renderer.
    // Sample once at load, with a conservative geometric envelope and guard
    // space for HUD and interpolation between sampled poses.
    int headRank=-1;
    const auto findAnchors=[&](auto &&self,const aiNode *node)->void {
        const QString name=QString::fromUtf8(node->mName.C_Str());
        QString normalized=name.toLower(); normalized.remove(' '); normalized.remove('_');
        int rank=-1;
        if(normalized=="hhead") rank=100;
        else if(normalized.endsWith("headnub")) rank=80;
        else if(normalized.endsWith("head")) rank=60;
        else if(normalized.contains("head")&&!normalized.contains("cover")) rank=20;
        if(rank>headRank) {headRank=rank;m_hudHeadJoint=name;}
        if((normalized.contains("foot")||normalized.contains("toe")) &&
           !normalized.contains("print")&&!normalized.contains("step"))
            m_hudFootJoints.append(name);
        for(unsigned j=0;j<node->mNumChildren;++j) self(self,node->mChildren[j]);
    };
    findAnchors(findAnchors,m_scene->mRootNode);
    const QSize base=OverlaySize*m_viewportScale;
    double needed=dsp::animationCanvasPadding(m_visual);
    for(auto action=m_animationClips.constBegin();action!=m_animationClips.constEnd();++action) {
        const QString clip=action.key();
        const double duration=m_clips.duration(clip,0.);
        if(!std::isfinite(duration)||duration<=0.) continue;
        const int steps=std::max(1,int(std::min(720.,std::ceil(duration*60.))));
        const float scale=m_characterSize*float(dsp::visualNumber(m_visual,"scale",1,.1,4)*
            dsp::visualNumber(dsp::visualAction(m_visual,clip),"scale",1,.1,4));
        const auto offset=dsp::visualModelOffset(m_visual,clip);
        const double extra=std::max(std::abs(offset.x()),std::abs(offset.y()));
        for(int frame=0;frame<=steps && needed<768.;++frame) {
            const double time=duration*frame/steps;
            const auto visit=[&](auto &&self,const aiNode *node,const glm::mat4 &parent)->void {
                const std::string key=node->mName.C_Str();
                const QString name=QString::fromStdString(key);
                const auto local=m_clips.hasImportedNodeChannel(clip,name)
                    ?m_clips.sampleImportedNode(clip,name,time,false):toGlm(node->mTransformation);
                const auto global=parent*local;
                if(const auto found=m_importedBoneIndices.find(key);found!=m_importedBoneIndices.end())
                    for(int slot:found->second) {
                        const auto transform=m_modelFit*global*m_bones[slot].offset;
                        m_skinBounds[slot].corners([&](glm::vec3 point){
                            const glm::vec3 p(transform*glm::vec4(point,1.F));
                            needed=std::max(needed,dsp::animationExtentPadding(p,base,scale)+extra);
                        });
                    }
                for(unsigned j=0;j<node->mNumChildren;++j) self(self,node->mChildren[j],global);
            };
            visit(visit,m_scene->mRootNode,glm::mat4(1.F));
        }
    }
    m_animationPadding=dsp::boundedCanvasPadding(needed);
    qInfo()<<"DSP animation canvas padding:"<<m_animationPadding<<m_modelPath;
    if(needed>=768.) qWarning()<<"DSP animation envelope reached canvas limit:"<<m_modelPath;
    // Qt may be initializing its FBO here. Resize outside initializeGL.
    QTimer::singleShot(0,this,[this]{setViewportScale(m_viewportScale);});
}

void OverlayWidget::weightRigVertex(Vertex &vertex, int rigidJoint) const {
    if (rigidJoint >= 0) {
        vertex.boneIds[0] = rigidJoint;
        vertex.weights.x = 1.0F;
        return;
    }
    // Blend the nearest segments. Equal positions get equal weights on UV seams.
    std::array<std::pair<float, int>, 3> closest;
    closest.fill({std::numeric_limits<float>::infinity(), 0});
    for (const auto &joint : m_rig) {
        const auto span = joint.end - joint.start;
        const auto fromStart = vertex.position - joint.start;
        const auto t = std::clamp(glm::dot(fromStart, span) / glm::dot(span, span), 0.0F, 1.0F);
        const auto delta = fromStart - t * span;
        auto candidate = std::pair{glm::dot(delta, delta), joint.index};
        for (auto &entry : closest) {
            if (candidate.first < entry.first)
                std::swap(candidate, entry);
        }
    }
    float total = 0;
    for (int i = 0; i < static_cast<int>(closest.size()); ++i) {
        const auto [distance, index] = closest[i];
        const float softened = distance + .0014F;
        vertex.boneIds[i] = index;
        vertex.weights[i] = 1.0F / (softened * softened);
        total += vertex.weights[i];
    }
    vertex.weights /= total;
}

bool OverlayWidget::createMesh(unsigned int meshIndex, const aiNode *owner) {
    const aiMesh *source = m_scene->mMeshes[meshIndex];
    std::vector<Vertex> vertices(source->mNumVertices);
    std::vector<unsigned int> indices;
    indices.reserve(source->mNumFaces * 3U);
    int rigidJoint = -1;
    const bool imported = m_clips.usesImportedAnimations();
    if (imported) {
        if (!owner) return false;
        if (!source->HasBones()) {
            rigidJoint = importedBoneIndex(owner->mName.C_Str(), glm::mat4(1.F));
            if (rigidJoint < 0) return false;
        }
    } else if (!m_rig.empty()) {
        const auto binding = m_clips.rigidRigMeshes().value(source->mName.C_Str()).toString();
        if (!binding.isEmpty()) {
            const auto joint = m_boneIndices.find(binding.toStdString());
            if (joint == m_boneIndices.end())
                return false;
            rigidJoint = joint->second;
        }
    } else if (!m_staticModel && !source->HasBones() && owner) {
        // Rigid COLLADA parts (such as the wheels) still follow their scene node.
        rigidJoint = boneIndex(owner->mName.C_Str());
    }

    for (unsigned int vertexIndex = 0; vertexIndex < source->mNumVertices; ++vertexIndex) {
        Vertex &vertex = vertices[vertexIndex];
        const aiVector3D &position = source->mVertices[vertexIndex];
        vertex.position = {position.x, position.y, position.z};

        if (source->HasNormals()) {
            const aiVector3D &normal = source->mNormals[vertexIndex];
            vertex.normal = {normal.x, normal.y, normal.z};
        }
        if (!m_rig.empty()) {
            vertex.position = glm::vec3(m_rigFit * glm::vec4(vertex.position, 1));
            vertex.normal = glm::mat3(m_rigFit) * vertex.normal;
            weightRigVertex(vertex, rigidJoint);
        } else if (rigidJoint >= 0) {
            vertex.boneIds[0] = rigidJoint;
            vertex.weights.x = 1.0F;
        }
        if (source->HasTextureCoords(0)) {
            const aiVector3D &uv = source->mTextureCoords[0][vertexIndex];
            vertex.texCoord = {uv.x, uv.y};
        }
    }

    for (unsigned int boneNumber = 0; boneNumber < source->mNumBones; ++boneNumber) {
        const aiBone *sourceBone = source->mBones[boneNumber];
        const auto offset = toGlm(sourceBone->mOffsetMatrix);
        const int index = imported ? importedBoneIndex(sourceBone->mName.C_Str(), offset)
                                   : boneIndex(sourceBone->mName.C_Str());
        if (index < 0) return false;
        m_bones[index].offset = offset;

        for (unsigned int weightNumber = 0; weightNumber < sourceBone->mNumWeights;
             ++weightNumber) {
            const aiVertexWeight &weight = sourceBone->mWeights[weightNumber];
            if (weight.mVertexId >= vertices.size()) return false;
            Vertex &vertex = vertices[weight.mVertexId];
            for (int slot = 0; slot < 4; ++slot) {
                if (vertex.weights[slot] == 0.0F) {
                    vertex.boneIds[slot] = index;
                    vertex.weights[slot] = weight.mWeight;
                    break;
                }
            }
        }
    }

    for (const aiFace &face : std::span(source->mFaces, source->mNumFaces)) {
        for (unsigned int index : std::span(face.mIndices, face.mNumIndices)) {
            indices.push_back(index);
        }
    }

    // A mesh with no bones is valid in Assimp. Give it an identity influence.
    for (Vertex &vertex : vertices) {
        if (m_clips.usesImportedAnimations()) {
            const float total = vertex.weights.x + vertex.weights.y + vertex.weights.z + vertex.weights.w;
            if (!std::isfinite(total) || total < 0.F) return false;
            if (total > 0.F) vertex.weights /= total;
            else {
                if (rigidJoint < 0)
                    rigidJoint = importedBoneIndex(owner->mName.C_Str(), glm::mat4(1.F));
                if (rigidJoint < 0) return false;
                vertex.boneIds[0] = rigidJoint;
                vertex.weights.x = 1.F;
            }
        }
        if (vertex.weights.x == 0.0F && vertex.weights.y == 0.0F && vertex.weights.z == 0.0F &&
            vertex.weights.w == 0.0F) {
            vertex.boneIds[0] = MaxBones - 1;
            vertex.weights.x = 1.0F;
        }
    }

    for (const auto &vertex : vertices)
        for (int slot=0;slot<4;++slot)
            if (vertex.weights[slot]>0.F && vertex.boneIds[slot]>=0 && vertex.boneIds[slot]<MaxBones)
                m_skinBounds[vertex.boneIds[slot]].include(vertex.position);
    Mesh mesh;
    if(m_modelPath=="models/Minecraft/Enderman/enderman.obj") {
        const QString part=QString::fromUtf8(source->mName.C_Str())+" "+(owner?QString::fromUtf8(owner->mName.C_Str()):QString());
        if(part.contains("leftArm",Qt::CaseInsensitive)) mesh.carryPart=-1;
        else if(part.contains("rightArm",Qt::CaseInsensitive)) mesh.carryPart=1;
        else if(part.contains("head",Qt::CaseInsensitive)||part.contains("hat",Qt::CaseInsensitive)) mesh.carryPart=2;
    }
    if (imported) {
        // glTF defaults to single-sided materials. Thor's cape has matching
        // front/back surfaces with opposite winding; drawing both causes
        // coplanar depth contention.
        int doubleSided = 0;
        m_scene->mMaterials[source->mMaterialIndex]->Get(AI_MATKEY_TWOSIDED, doubleSided);
        mesh.cullBackFaces = !doubleSided;
    }
    if (const auto cached = m_materialTextures.find(source->mMaterialIndex);
        cached != m_materialTextures.end()) {
        mesh.texture = cached->second.first;
        mesh.translucentOverlay = cached->second.second;
    } else {
        mesh.texture = loadTextureForMaterial(source->mMaterialIndex, mesh.translucentOverlay);
        m_materialTextures.emplace(source->mMaterialIndex,
                                  std::make_pair(mesh.texture, mesh.translucentOverlay));
    }
    if (!m_ghastShootingTexture && m_modelPath == "models/Minecraft/Ghast/ghast.obj") {
        bool overlay = false;
        m_ghastShootingTexture = loadTextureForMaterial(source->mMaterialIndex, overlay, "ghast_shooting.png");
    }
    if (!m_chargedTexture && m_modelPath == "models/Minecraft/Creeper/Creeper.obj") {
        bool overlay = false;
        m_chargedTexture = loadTextureForMaterial(source->mMaterialIndex, overlay, "creeper_energy.png");
    }
    mesh.indexCount = static_cast<int>(indices.size());

    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);
    glGenBuffers(1, &mesh.ebo);

    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)), indices.data(),
                 GL_STATIC_DRAW);

    constexpr GLsizei stride = sizeof(Vertex);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void *>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void *>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void *>(offsetof(Vertex, texCoord)));
    glEnableVertexAttribArray(3);
    glVertexAttribIPointer(3, 4, GL_INT, stride,
                           reinterpret_cast<void *>(offsetof(Vertex, boneIds)));
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void *>(offsetof(Vertex, weights)));
    glBindVertexArray(0);

    m_meshes.push_back(mesh);
    return true;
}

// External model textures are decoded once per process. GPU objects remain
// context-local; only immutable CPU pixels are shared across character instances.
namespace {
QImage sharedTextureImage(const QString &path) {
    static QCache<QString, QImage> cache(64 * 1024); // KiB
    const QFileInfo info(path);
    const QString key = info.absoluteFilePath() + QLatin1Char('#') +
                        QString::number(info.size()) + QLatin1Char('#') +
                        QString::number(info.lastModified().toMSecsSinceEpoch());
    if (const auto *cached = cache.object(key))
        return *cached;
    QImage image(path);
    if (!image.isNull()) {
        const qsizetype cost = (image.sizeInBytes() + 1023) / 1024;
        if (cost > 0 && cost <= cache.maxCost())
            cache.insert(key, new QImage(image), int(cost));
    }
    return image;
}
} // namespace

unsigned int OverlayWidget::loadTextureForMaterial(unsigned int materialIndex,
                                                   bool &translucentOverlay, const QString &overrideImage) {
    const bool importedMaterials = m_staticModel || m_clips.usesImportedMaterials();
    const aiMaterial *material = m_scene->mMaterials[materialIndex];
    aiString importedPath;
    aiTextureMapMode modes[] = {aiTextureMapMode_Wrap, aiTextureMapMode_Wrap,
                                aiTextureMapMode_Wrap};
    const auto getTexture = [&](aiTextureType type) {
        return material->GetTexture(type, 0, &importedPath, nullptr, nullptr, nullptr, nullptr,
                                    modes) == aiReturn_SUCCESS;
    };
    const bool hasTexture = getTexture(aiTextureType_BASE_COLOR) || getTexture(aiTextureType_DIFFUSE);

    QImage image;
    if (!hasTexture && m_modelPath == "models/Minecraft/Creeper/Creeper.obj")
        image = sharedTextureImage(resolveTexturePath("creeper.png"));
    if (hasTexture) {
        const QString resolved = resolveTexturePath(QString::fromUtf8(importedPath.C_Str()).trimmed());
        if (const aiTexture *embedded = m_scene->GetEmbeddedTexture(importedPath.C_Str())) {
            if (embedded->mHeight == 0) {
                image = QImage::fromData(reinterpret_cast<const uchar *>(embedded->pcData),
                                         qsizetype(embedded->mWidth));
            } else {
                image = QImage(int(embedded->mWidth), int(embedded->mHeight), QImage::Format_RGBA8888);
                for (unsigned y = 0; y < embedded->mHeight; ++y) {
                    auto *row = image.scanLine(int(y));
                    for (unsigned x = 0; x < embedded->mWidth; ++x) {
                        const auto &texel = embedded->pcData[y * embedded->mWidth + x];
                        *row++ = texel.r;
                        *row++ = texel.g;
                        *row++ = texel.b;
                        *row++ = texel.a;
                    }
                }
            }
        } else {
            image = sharedTextureImage(resolved);
        }
        if (image.isNull() && m_modelPath == "models/Minecraft/Creeper/Creeper.obj")
            image.load(resolveTexturePath("creeper.png"));
        if (image.isNull()) {
            qWarning().noquote() << "Texture could not be loaded:" << importedPath.C_Str()
                                 << "(resolved as" << resolved << ')';
        }
    }

    if (overrideImage.isEmpty() && !gearTexture.isEmpty()) {
        QImage replacement = sharedTextureImage(resolveTexturePath(gearTexture));
        if (!replacement.isNull())
            image = std::move(replacement);
    }
    if (image.isNull()) {
        image = QImage(1, 1, QImage::Format_RGBA8888);
        aiColor3D diffuse(1, 1, 1);
        if (m_clips.usesImportedAnimations()) {
            aiColor4D baseColor(1.F,1.F,1.F,1.F);
            if (material->Get(AI_MATKEY_BASE_COLOR,baseColor)==aiReturn_SUCCESS)
                diffuse=aiColor3D(baseColor.r,baseColor.g,baseColor.b);
            else material->Get(AI_MATKEY_COLOR_DIFFUSE,diffuse);
        } else if (importedMaterials)
            material->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse);
        image.fill(QColor::fromRgbF(std::clamp(diffuse.r, 0.f, 1.f),
                                    std::clamp(diffuse.g, 0.f, 1.f),
                                    std::clamp(diffuse.b, 0.f, 1.f)));
    }
    // Some materials use one color image and a second texture as a cutout mask.
    aiString opacityPath;
    if (importedMaterials &&
        material->GetTexture(aiTextureType_OPACITY, 0, &opacityPath) == aiReturn_SUCCESS &&
        opacityPath != importedPath) {
        const QImage mask = sharedTextureImage(resolveTexturePath(QString::fromUtf8(opacityPath.C_Str())));
        if (!mask.isNull()) {
            translucentOverlay = true;
            const QSize size = image.size().expandedTo(mask.size());
            image = image.scaled(size, Qt::IgnoreAspectRatio, Qt::FastTransformation);
            const auto format = mask.hasAlphaChannel() ? QImage::Format_Alpha8
                                                       : QImage::Format_Grayscale8;
            image.setAlphaChannel(mask.convertToFormat(format).scaled(
                size, Qt::IgnoreAspectRatio, Qt::FastTransformation));
        }
    }
    if (!overrideImage.isEmpty()) {
        image = sharedTextureImage(resolveTexturePath(overrideImage));
        if (image.isNull())
            return 0;
    }
    image = image.convertToFormat(QImage::Format_RGBA8888);
    aiString materialName;
    material->Get(AI_MATKEY_NAME,materialName);
    const QString materialKey = QString::fromUtf8(materialName.C_Str());
    const bool nativeGlb = m_clips.usesImportedAnimations();
    if (nativeGlb) {
        const double lighten = dsp::visualNumber(m_visual.value("materialLighten").toObject(),materialKey,0.,0.,1.);
        if (lighten > 0.) {
            for (int y=0;y<image.height();++y) {
                auto *row=image.scanLine(y);
                for (int x=0;x<image.width();++x)
                    for (int channel=0;channel<3;++channel) {
                        auto &v=row[4*x+channel];
                        v=uchar(qRound(v+(255-v)*lighten));
                    }
            }
        }
    }
    // The Crash GLBs carry atlas UVs in the image's top-left convention.
    if (!m_modelPath.startsWith("models/Crash/"))
        image = image.mirrored(false, true);

    unsigned int texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    const auto wrapMode = [this](aiTextureMapMode mode) {
        if ((!m_staticModel && m_clipPath.isEmpty()) || mode == aiTextureMapMode_Clamp)
            return GL_CLAMP_TO_EDGE;
        if (mode == aiTextureMapMode_Mirror)
            return GL_MIRRORED_REPEAT;
        if (mode == aiTextureMapMode_Decal)
            return GL_CLAMP_TO_BORDER;
        return GL_REPEAT;
    };
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode(modes[0]));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode(modes[1]));
    const bool explicitSmooth=nativeGlb && (m_modelPath.endsWith("/HellBiker.glb",Qt::CaseInsensitive) ||
        m_visual.value("smoothMaterials").toObject().value(materialKey).toBool(false));
    bool smooth=explicitSmooth;
#ifdef Q_OS_WIN
    aiString mode;
    const bool gltf=m_modelPath.endsWith(".glb",Qt::CaseInsensitive)||m_modelPath.endsWith(".gltf",Qt::CaseInsensitive);
    QString alphaMode;
    if(gltf) {
        if(material->Get("$mat.gltf.alphaMode",0,0,mode)==aiReturn_SUCCESS)
            alphaMode=QString::fromUtf8(mode.C_Str()).toUpper();
        else alphaMode="OPAQUE"; // glTF specification default
    }
    float cutoff=.5F, opacity=1.F;
    material->Get("$mat.gltf.alphaCutoff",0,0,cutoff);
    if(gltf) {
        aiColor4D base(1,1,1,1);
        if(material->Get(AI_MATKEY_BASE_COLOR,base)==aiReturn_SUCCESS) opacity=base.a;
    } else material->Get(AI_MATKEY_OPACITY,opacity);
    // OBJ/DAE atlases can pack unrelated faces into adjacent texels.
    // Preserve legacy atlas sampling; smooth opaque non-atlas glTF.
    const bool atlas=!gltf || m_modelPath.startsWith("models/Minecraft/") || m_modelPath.startsWith("models/Crash/");
    auto policy=dsp::materialRenderPolicy(alphaMode,image,translucentOverlay,atlas,explicitSmooth,cutoff,opacity);
    if(qEnvironmentVariableIntValue("DSP_WINDOWS_PIXEL_TEXTURES")==1) policy.smooth=explicitSmooth;
    translucentOverlay=policy.alpha==dsp::MaterialAlpha::Blend;
    m_texturePolicies[texture]=policy;
    smooth=policy.smooth;
#endif
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, smooth ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, image.width(), image.height(), 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, image.constBits());
    if (smooth) glGenerateMipmap(GL_TEXTURE_2D);
    return texture;
}

QString OverlayWidget::resolveTexturePath(const QString &importedPath) const {
    const QFileInfo modelInfo(assetPath());
    const QDir modelDirectory = modelInfo.dir();
    const QString direct = modelDirectory.absoluteFilePath(importedPath);
    if (QFileInfo(direct).isFile()) {
        return direct;
    }

    // The source DAE refers to ./images/, while the supplied PNG files are
    // deliberately next to it. Resolve by basename, preserving the original.
    const QString basename = QFileInfo(importedPath).fileName();
    const QString besideModel = modelDirectory.absoluteFilePath(basename);
    if (QFileInfo(besideModel).isFile()) {
        return besideModel;
    }

    for (const QFileInfo &candidate : modelDirectory.entryInfoList(QDir::Files)) {
        if (candidate.fileName().compare(basename, Qt::CaseInsensitive) == 0) {
            return candidate.absoluteFilePath();
        }
    }
    return besideModel;
}

int OverlayWidget::boneIndex(const std::string &name) {
    if (const auto existing = m_boneIndices.find(name); existing != m_boneIndices.end()) {
        return existing->second;
    }
    if (m_bones.size() >= MaxBones - 1) {
        qFatal("The model has more joints than the shader supports.");
    }
    const int newIndex = static_cast<int>(m_bones.size());
    m_boneIndices.emplace(name, newIndex);
    m_bones.emplace_back();
    return newIndex;
}

int OverlayWidget::importedBoneIndex(const std::string &name, const glm::mat4 &offset) {
    // A joint may use a different inverse-bind transform in another mesh.
    auto &indices = m_importedBoneIndices[name];
    for (const int index : indices)
        if (m_bones[index].offset == offset) return index;
    if (m_bones.size() >= MaxBones - 1) {
        qCritical() << "Embedded model exceeds the skinning palette capacity:" << m_modelPath;
        return -1;
    }
    const int index = int(m_bones.size());
    m_bones.push_back({offset});
    indices.push_back(index);
    return index;
}

void OverlayWidget::updatePose(float seconds) {
    PerformanceProbe::Sample perf(poseProbe, "pose");
    // Two-second dance cycle.  sin(phase) is positive during the toe-rise
    // half and negative during the heel-support half, with smooth neutral
    // crossings at 0, 1 and 2 seconds.
    m_phase = m_inBattle ? 0.0F : std::sin(seconds * glm::pi<float>());
    if (m_action != "idle" && m_clips.contains(activeClip())) {
        const double fallbackDuration = m_action == "victory"  ? 2.4
                                : m_action == "hurt"   ? .65
                                : m_action == "attack" ? 1.2
                                                       : 1.6;
        const double duration = m_clips.duration(activeClip(), fallbackDuration);
        double blend = std::clamp(m_actionTime / .12, 0., 1.);
        if (m_action != "exorcise")
            blend = std::min(blend, std::clamp((duration - m_actionTime) / .12, 0., 1.));
        m_phase *= float(1.0 - blend);
    }
    m_mobPoseSeconds = seconds;
    m_hudHeadWorld.reset(); m_hudFeetWorld.clear(); m_gripWorld.clear();
    std::fill(m_boneMatrices.begin(), m_boneMatrices.end(), glm::mat4(1.0F));
    if (m_rig.empty()) {
        evaluateNode(m_scene->mRootNode, glm::mat4(1.0F));
    } else {
        const bool animated = m_clips.contains(activeClip());
        const QString clip = animated ? activeClip() : QStringLiteral("idle");
        const double time = animated && !(m_inBattle && m_action == "idle") ? visualClipTime() : 0;
        for (const auto &joint : m_rig)
            m_boneMatrices[joint.index] = m_clips.sample(clip, joint.name, time);
    }
}

void OverlayWidget::evaluateNode(const aiNode *node, const glm::mat4 &parentTransform) {
    const std::string name = node->mName.C_Str();
    const QString boneName = QString::fromStdString(name);
    const bool importedAnimation = m_clips.usesImportedAnimations();
    const double animationTime = m_inBattle && m_action == "idle" && !m_clips.continuousIdle()
        ? 0. : visualClipTime();
    glm::mat4 offset = importedAnimation || !m_clipPath.isEmpty()
        ? glm::mat4(1.0F) : proceduralOffset(name);
    if (!importedAnimation && m_clips.contains(activeClip()))
        offset *= m_clips.sample(activeClip(), boneName, animationTime);
    else if (!importedAnimation && !m_clipPath.isEmpty())
        offset *= m_clips.sample("idle", boneName, 0);
    if (m_modelPath.startsWith("models/Crash/") && boneName == "head" &&
        !m_inBattle && (m_action == "idle" || m_action == "walk" || m_action == "run" || m_action == "sit")) {
        const QPoint p = mapFromGlobal(QCursor::pos()) - QPoint(width() / 2, height() / 2);
        if (p.manhattanLength() < 225) {
            offset = glm::rotate(offset, std::clamp(p.x() / 220.F, -.45F, .45F), glm::vec3(0, 1, 0));
            offset = glm::rotate(offset, std::clamp(p.y() / 260.F, -.3F, .3F), glm::vec3(1, 0, 0));
        }
    }
    const bool idleMob = m_action == "idle" || m_action == "walk" || m_action == "fly";
    const float pace = float(std::clamp(std::abs(m_wanderVelocity.x()) / 55., 0., 1.));
    if (endermanHolding && m_modelPath == "models/Minecraft/Enderman/enderman.obj" &&
        (boneName.startsWith("rightArm") || boneName.startsWith("leftArm"))) {
        constexpr float liftDegrees = 25.F;
        const glm::vec3 shoulder(boneName.startsWith("right") ? .3125F : -.3125F, 2.375F, 0.F);
        offset = rotateAt(shoulder, glm::radians(liftDegrees), glm::vec3(1, 0, 0));
    }
    if (m_modelPath == "models/Minecraft/Blaze/blaze.obj" && boneName.startsWith("upperBodyParts")) {
        bool valid = false;
        const int rod = boneName.mid(14).toInt(&valid);
        if (valid && rod >= 0 && rod < 12) {
            const float speed = rod < 4 ? 2.4F : rod < 6 ? -1.8F : rod < 10 ? 1.4F : -1.2F;
            offset *= glm::rotate(glm::mat4(1.F), std::fmod(m_mobPoseSeconds * speed, glm::two_pi<float>()),
                                  glm::vec3(0.F, 1.F, 0.F));
        }
    } else if (m_modelPath == "models/Minecraft/IronGolem/irongolem.obj") {
        if (m_action == "attack" && (name == "arm0" || name == "arm1")) {
            const float up = float(std::clamp(proceduralTime() / .20, 0., 1.));
            const float down = float(std::clamp((1.2 - proceduralTime()) / .85, 0., 1.));
            const float swing = std::min(up, down);
            const float eased = swing * swing * (3.F - 2.F * swing);
            const glm::vec3 shoulder(name == "arm0" ? -.6875F : .6875F, 2.09375F, 0.F);
            offset *= rotateAt(shoulder, glm::radians(-135.F) * eased, glm::vec3(1.F, 0.F, 0.F));
        }
    } else if (usesHumanoidMobMotion(m_modelPath)) {
        const bool steve = m_modelPath.endsWith(".dae");
        const bool right = name == "rightArm" || name == "rightLeg" || name == "leg0";
        const bool left = name == "leftArm" || name == "leftLeg" || name == "leg1";
        if (right || left) {
            const bool arm = boneName.endsWith("Arm");
            const glm::vec3 pivot = steve ? glm::vec3(0.F) :
                glm::vec3((right ? 1.F : -1.F) * (arm ? .375F : .125F), arm ? 1.5F : .75F, 0.F);
            if (arm && m_modelPath.startsWith("models/Minecraft/MinecraftZombie/")) {
                const float sway = idleMob ? 5.F * pace * std::sin(m_mobPoseSeconds * 9.F) :
                    m_action == "attack" ? 16.F * std::sin(glm::pi<float>() *
                        float(std::clamp(proceduralTime() / 1.2, 0., 1.))) : 0.F;
                offset *= rotateAt(pivot, glm::radians(90.F + sway), glm::vec3(1, 0, 0));
            } else if (idleMob) {
                const float sign = (right == arm) ? -1.F : 1.F;
                offset *= rotateAt(pivot, glm::radians(32.F) * pace * sign *
                    std::sin(m_mobPoseSeconds * 9.F), glm::vec3(1, 0, 0));
            } else if (m_action == "attack" && name == "rightArm") {
                const float phase = float(std::clamp(proceduralTime() / 1.2, 0., 1.));
                const float swing = phase < .38F ? phase / .38F : (1.F - phase) / .62F;
                const float eased = swing * swing * (3.F - 2.F * swing);
                const glm::vec3 diagonal = glm::normalize(steve ? glm::vec3(1.F, -.24F, 0.F) :
                                                                 glm::vec3(1.F, 0.F, .24F));
                offset *= rotateAt(pivot, glm::radians(145.F) * eased, diagonal);
            }
        }
    } else if ((m_modelPath == "models/Minecraft/Spider/spider.obj" ||
                m_modelPath == "models/Minecraft/CaveSpider/spider.obj") && boneName.startsWith("leg")) {
        struct Leg { glm::vec3 base; glm::vec3 tip; };
        static const std::array<Leg, 8> legs{{
            {{.216F,.563F,.072F},{.754F,.563F,.916F}},
            {{-.216F,.562F,.072F},{-.754F,.575F,.915F}},
            {{.193F,.563F,.036F},{1.100F,.563F,.459F}},
            {{-.195F,.563F,.034F},{-1.082F,.563F,.495F}},
            {{.188F,.563F,.011F},{1.173F,.563F,-.163F}},
            {{-.188F,.563F,.008F},{-1.179F,.563F,-.122F}},
            {{.208F,.563F,-.016F},{.883F,.563F,-.754F}},
            {{-.208F,.563F,-.016F},{-.883F,.563F,-.754F}},
        }};
        bool valid = false;
        const int index = boneName.mid(3).toInt(&valid);
        if (valid && index >= 0 && index < int(legs.size())) {
            const auto &leg = legs[index];
            const auto axis = glm::normalize(glm::cross(leg.tip - leg.base, glm::vec3(0, -1, 0)));
            const float stride = m_mobPoseSeconds * 11.F + ((index / 2 + index % 2) % 2) * glm::pi<float>();
            const float moving = idleMob ? pace : 0.F;
            offset *= rotateAt(leg.base, glm::radians(31.F - 15.F * moving * std::sin(stride)), axis);
            offset *= rotateAt(leg.base, glm::radians(13.F) * moving * std::cos(stride), glm::vec3(0, 1, 0));
        }
    } else if (idleMob && m_modelPath == "models/Minecraft/EnderDragon/ender_dragon.obj" &&
               boneName.startsWith("wing")) {
        const bool left = boneName.startsWith("wing1") || boneName.startsWith("wingtip1");
        const float side = left ? -1.F : 1.F;
        const glm::vec3 pivot(left ? -.74F : .75F, left ? 1.17F : 1.19F, 0.F);
        offset = glm::translate(glm::mat4(1.F), pivot) *
            glm::rotate(glm::mat4(1.F), side * glm::radians(33.F) *
                std::sin(m_mobPoseSeconds * 4.5F), glm::vec3(0, 0, 1)) *
            glm::translate(glm::mat4(1.F), -pivot) * offset;
    }
    const QString poseClip = importedAnimation && !m_clips.contains(activeClip())
        ? QStringLiteral("idle") : activeClip();
    const bool importedLoop = poseClip == "idle" || poseClip == "idle_low_hp" ||
                              poseClip == "walk" || poseClip == "run";
    const double importedTime = importedLoop ? m_mobPoseSeconds :
        dsp::importedReactionTime(m_visual,poseClip,animationTime,m_clips.duration(poseClip,0.));
    const glm::mat4 nodeTransform = importedAnimation
        ? (m_clips.hasImportedNodeChannel(poseClip, boneName)
            ? m_clips.sampleImportedNode(poseClip, boneName, importedTime, importedLoop)
            : toGlm(node->mTransformation))
        : toGlm(node->mTransformation) * offset;
    const glm::mat4 globalTransform = parentTransform * nodeTransform;
    if (m_modelPath == "models/Minecraft/Enderman/enderman.obj" &&
        (boneName.startsWith("rightArm") || boneName.startsWith("leftArm"))) {
        const float x=boneName.startsWith("right") ? .3125F : -.3125F;
        const auto hand=globalTransform*glm::vec4(x,.5F,0.F,1.F);
        m_gripWorld.push_back(glm::vec3(hand));
    }
    if(importedAnimation) {
        if(boneName==m_hudHeadJoint) m_hudHeadWorld=glm::vec3(globalTransform[3]);
        if(m_hudFootJoints.contains(boneName)) m_hudFeetWorld.push_back(glm::vec3(globalTransform[3]));
    }
    if (boneName == m_chestJoint) {
        m_chestPose = glm::vec3(globalTransform[3]);
        m_hasChestPose = true;
    }

    if (const auto found = m_boneIndices.find(name); found != m_boneIndices.end()) {
        m_boneMatrices[found->second] =
            m_globalInverse * globalTransform * m_bones[found->second].offset;
    }

    if (const auto found = m_importedBoneIndices.find(name); found != m_importedBoneIndices.end())
        for (const int index : found->second)
            m_boneMatrices[index] = globalTransform * m_bones[index].offset;

    for (unsigned int index = 0; index < node->mNumChildren; ++index) {
        evaluateNode(node->mChildren[index], globalTransform);
    }
}

glm::mat4 OverlayWidget::proceduralOffset(const std::string &nodeName) const {
    glm::mat4 transform(1.0F);
    const float toeRise = std::max(m_phase, 0.0F);
    const float heelSupport = std::max(-m_phase, 0.0F);
    constexpr float ColladaUnitsPerMeter = 1.0F / 0.0254F;
    const float bodyLift = 0.13F * toeRise;

    // Bone5 is the body root. Its local X axis points upwards after COLLADA's
    // axis conversion. During the first half of the cycle it raises the body
    // as a whole; the legs below receive the exact inverse translation.
    if (nodeName == "node-Bone5") {
        transform =
            glm::translate(transform, glm::vec3(bodyLift * ColladaUnitsPerMeter, 0.0F, 0.0F));
        // In the heel-supported half, lean the complete character backward
        // around the body root. Bone5's local Y is the character's lateral
        // axis, so this is a backward pitch, not an independent torso twist.
        transform =
            glm::rotate(transform, glm::radians(-7.0F * heelSupport), glm::vec3(0.0F, 1.0F, 0.0F));
    }

    // The imported rig's two lower-leg chains are Bone7 -> Bone86 -> Bone87
    // and Bone8 -> Bone82 -> Bone83. Bone7/8 cancel the body translation so
    // the planted foot does not travel across the desktop.
    if (nodeName == "node-Bone7" || nodeName == "node-Bone8") {
        transform =
            glm::translate(transform, glm::vec3(bodyLift * ColladaUnitsPerMeter, 0.0F, 0.0F));
    }

    // The local Y axes of the ankles point sideways. Rotating around them is
    // a true foot pitch: positive heel support lifts the toes, while negative
    // toe support raises the heels. A small vertical compensation retains the
    // active contact point instead of making the foot slide.
    if (nodeName == "node-Bone87" || nodeName == "node-Bone83") {
        const float footLift = 0.145F * toeRise + 0.105F * heelSupport;
        transform =
            glm::translate(transform, glm::vec3(-footLift * ColladaUnitsPerMeter, 0.0F, 0.0F));
        transform = glm::rotate(transform, glm::radians(-14.0F * toeRise + 11.0F * heelSupport),
                                glm::vec3(0.0F, 1.0F, 0.0F));
    }

    return transform;
}

QRectF OverlayWidget::summonGroundRect() const {
    if (m_targetHeightPx > 0 && m_referenceBodyWidth > 0.) {
        const QPointF center = m_summonAnchor ? *m_summonAnchor + QPointF(canvasOriginOffset()) : QPointF(width()/2., m_visualPadding+RestingBounds.bottom()*m_viewportScale);
        const qreal diameter = std::max({32., m_referenceBodyWidth*1.45, m_effectiveReferenceHeight*.85});
        return QRectF(center-QPointF(diameter/2.,diameter*.19), QSizeF(diameter,diameter*.38));
    }
    const qreal inset = m_action == "exorcise" ? 8.0 : 0.0;
    const qreal footprintHeight = (height()-2*m_visualPadding)*.29;
    const qreal groundY = m_visualPadding + RestingBounds.bottom()*m_viewportScale + dsp::visualNumber(m_visual,"groundOffsetY",0,-500,500);
    return QRectF(m_visualPadding + inset, groundY-footprintHeight/2., width()-2*m_visualPadding-2*inset, footprintHeight);
}
void OverlayWidget::resetAsyncMaskReadback() {
    for (auto &fence : m_maskPboFences) {
        if (fence) {
            glDeleteSync(fence);
            fence = nullptr;
        }
    }
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glDeleteBuffers(GLsizei(m_maskPbos.size()), m_maskPbos.data());
    m_maskPbos.fill(0);
    m_maskPboSize = {};
    m_hasMaskSample = false;
}

void OverlayWidget::syncVisibleShape() {
#ifdef Q_OS_WIN
    if (m_independentPaintDevice || m_independentActive) return;
    // Opt-in cadence experiment; keep the native silhouette, never a rectangle.
    const int nativeShapeMs = qEnvironmentVariableIntValue("DSP_WINDOWS_SHAPE_MS");
    if (qEnvironmentVariableIntValue("DSP_WINDOWS_NATIVE_SHAPE") == 1
        && nativeShapeMs >= 16 && nativeShapeMs <= 250
        && m_hasMaskSample && m_shapeRefresh.isValid()
        && m_shapeRefresh.elapsed() < nativeShapeMs) {
        return;
    }
#endif
    PerformanceProbe::Sample perf(maskProbe, "mask", true);
    m_shapeRefresh.restart();
    // The mask includes the composed alpha and HUD. Keep the synchronous
    // implementation as the default; explicitly opt in to the PBO experiment.
    const qreal dpr = devicePixelRatioF();
    const QSize pixels = size() * dpr;
    const int pitch = 4 * pixels.width();
    const size_t byteCount = size_t(pitch) * size_t(pixels.height());
    m_shapePixels.resize(byteCount);
    // Qt and QPainter share the context. Do not inherit pixel-pack strides
    // or a buffer binding from another pass.
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    glPixelStorei(GL_PACK_ALIGNMENT,4);
    glPixelStorei(GL_PACK_ROW_LENGTH,0);
    glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    glPixelStorei(GL_PACK_SKIP_ROWS,0);

    if (!property("_dspSharedProducer").toBool() && m_asyncMaskPbo && !dsp::synchronousAlpha(!m_spriteFrames.isEmpty(),m_clips.usesImportedAnimations(),!m_introFinished || m_action == "exorcise",!m_staticModel || m_action != "idle") && pixels.width() > 0 && pixels.height() > 0) {
        if (m_maskPboSize != pixels) {
            resetAsyncMaskReadback();
            m_maskPboSize = pixels;
            glGenBuffers(GLsizei(m_maskPbos.size()), m_maskPbos.data());
            for (const GLuint pbo : m_maskPbos) {
                glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo);
                glBufferData(GL_PIXEL_PACK_BUFFER, GLsizeiptr(byteCount), nullptr, GL_STREAM_READ);
            }
            glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        }
        bool consumed = false;
        // Poll with zero timeout: never force a GPU/CPU sync to read a PBO.
        for (size_t i = 0; i < m_maskPbos.size(); ++i) {
            auto &fence = m_maskPboFences[i];
            if (!fence) continue;
            const GLenum ready = glClientWaitSync(fence, 0, 0);
            if (ready != GL_ALREADY_SIGNALED && ready != GL_CONDITION_SATISFIED)
                continue;
            glBindBuffer(GL_PIXEL_PACK_BUFFER, m_maskPbos[i]);
            const void *mapped = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0,
                                                  GLsizeiptr(byteCount), GL_MAP_READ_BIT);
            if (mapped) {
                std::memcpy(m_shapePixels.data(), mapped, byteCount);
                glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
                consumed = true;
            }
            glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
            glDeleteSync(fence);
            fence = nullptr;
        }
        // Issue the current frame's transfer into an available slot. A busy
        // slot is never overwritten, so pending GPU reads remain valid.
        for (size_t i = 0; i < m_maskPbos.size(); ++i) {
            if (m_maskPboFences[i]) continue;
            glBindBuffer(GL_PIXEL_PACK_BUFFER, m_maskPbos[i]);
            { PerformanceProbe::Sample submit(maskSubmitProbe, "maskSubmit", true);
              glReadPixels(0, 0, pixels.width(), pixels.height(), GL_RGBA,
                           GL_UNSIGNED_BYTE, nullptr); }
            glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
            m_maskPboFences[i] = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
            break;
        }
        if (!consumed && !m_hasMaskSample) {
            // The first frame must establish a real clickable/window region.
            // This is the only intentional synchronous bootstrap read.
            PerformanceProbe::Sample read(maskReadProbe, "maskReadBootstrap", true);
            glReadPixels(0, 0, pixels.width(), pixels.height(), GL_RGBA,
                         GL_UNSIGNED_BYTE, m_shapePixels.data());
            consumed = true;
        }
        if (!consumed) {
            // Preserve the previous valid mask until the GPU completes a read;
            // retry on the next frame rather than blocking the GUI thread.
            m_shapeDirty = true;
            return;
        }
    } else {
        PerformanceProbe::Sample read(maskReadProbe, "maskRead", true);
        glReadPixels(0, 0, pixels.width(), pixels.height(), GL_RGBA,
                     GL_UNSIGNED_BYTE, m_shapePixels.data());
    }

    m_hasMaskSample = true;
    PerformanceProbe::Sample region(shapeRegionProbe, "shapeRegion", true);
    {
        static thread_local PerformanceProbe scanProbe;
        PerformanceProbe::Sample scan(scanProbe, "alphaScan", true);
        static const bool fastAlphaScan = qEnvironmentVariable("DSP_ALPHA_SCAN_FAST") != "0";
        dsp::alphaMaskBands(m_shapePixels.data(), pixels, size(), dpr, m_shapeBands, fastAlphaScan);
    }
#ifdef Q_OS_WIN
    // Keep image, hit region and canvas offset together during capture.
    // Outside a drag, transparent intro and removal frames are intentional.
    if (m_dragging && m_shapeBands.empty() && !m_sharedCompletedFrame.isNull()
        && property("_dspSharedProducer").toBool()) {
        m_shapeDirty=true;
        return;
    }
#endif
    {
        static thread_local PerformanceProbe buildProbe;
        PerformanceProbe::Sample build(buildProbe, "alphaRegionBuild", true);
        dsp::refreshAlphaRegion(m_shapeBands, m_cachedShapeBands, m_visibleShape);
    }
    QRegion visible = m_visibleShape;
    if (property("_dspSharedProducer").toBool()) {
        QImage raw(m_shapePixels.data(),pixels.width(),pixels.height(),pitch,QImage::Format_RGBA8888_Premultiplied);
        m_sharedCompletedFrame=raw.mirrored(false,true);
        m_sharedCompletedFrame.setDevicePixelRatio(dpr);
        m_sharedFrameCanvasOffset=canvasOriginOffset();
        m_sharedFrameVitalsPanel=m_vitalsPanelBounds;
        m_sharedFrameOrigin=completedFrameOrigin(m_desktopPosition.value_or(mapToGlobal(canvasOriginOffset())),m_sharedFrameCanvasOffset);
        m_shapeDirty=false;
        return;
    }
#ifdef Q_OS_LINUX
    // Coalesce input changes after the full GL callback returns. Window
    // geometry and native shapes must never mutate a framebuffer in use.
    m_nativeShapeSamplePixels=pixels;
    m_nativeShapeSampleDpr=dpr;
    if(m_linuxFrameActive)m_linuxShapeSamplePending=true;
    else queueLinuxShapeCommit();
    m_shapeDirty=false;
    return;
#endif
#ifdef Q_OS_WIN
    if (qEnvironmentVariableIntValue("DSP_WINDOWS_LAYERED") == 1 && !m_asyncMaskPbo) {
        static thread_local PerformanceProbe layeredProbe;
        PerformanceProbe::Sample present(layeredProbe, "layeredPresent", true);
        if (presentLayeredFrame(this, reinterpret_cast<const unsigned char *>(m_shapePixels.data()), pixels)) {
            if (!mask().isEmpty()) clearMask();
            m_shapeDirty = false;
            return;
        }
        static bool warned = false;
        if (!warned) { qWarning() << "DSP layered presentation failed; using native mask"; warned = true; }
    }
    // Use the native window region for actual click-through, including other
    // processes. Never substitute a rectangular diagnostic mask in this mode.
    if (qEnvironmentVariableIntValue("DSP_WINDOWS_NATIVE_SHAPE") == 1) {
        if (visible.isEmpty()) visible = QRegion(QRect(-1, -1, 1, 1));
        if (visible != mask()) {
            PerformanceProbe::Sample apply(applyMaskProbe, "applyMask", true);
            setMask(visible);
        }
        m_shapeDirty = false;
        return;
    }
#endif
    visible=qtPresentationMask(visible);
    if (visible != mask()) {
        PerformanceProbe::Sample apply(applyMaskProbe, "applyMask", true);
        setMask(visible);
    }
    m_shapeDirty = false;
}


QRegion OverlayWidget::qtPresentationMask(QRegion visible) const {
    const auto hit = dsp::visualHitbox(m_visual, m_inputBody.isValid() ? m_inputBody : QRectF(visible.boundingRect()));
    if (m_introFinished && m_action != "exorcise" && hit.isValid())
        visible += QRegion(hit.toAlignedRect().intersected(rect()));
    if (qEnvironmentVariableIntValue("DSP_DIAGNOSTIC_RECT_MASK") == 1)
        visible = QRegion(rect());
    // Diagnostic: retain a stable conservative envelope between shape updates.
    if (qEnvironmentVariableIntValue("DSP_DIAGNOSTIC_ENVELOPE_MASK") == 1) {
        visible = QRegion(visible.boundingRect().adjusted(-12, -12, 12, 12).intersected(rect()));
        if (!mask().isEmpty() && mask().boundingRect().contains(visible.boundingRect()))
            visible = mask();
        else
            visible |= mask();
    }
    return visible;
}

#ifdef Q_OS_LINUX
void OverlayWidget::queueLinuxShapeCommit() {
    if(m_nativeShapeCommitQueued)return;
    m_nativeShapeCommitQueued=true;
    QTimer::singleShot(0,this,&OverlayWidget::commitLinuxShape);
}
void OverlayWidget::commitLinuxShape() {
    if (!isVisible()) {m_nativeShapeCommitQueued=false;return;}
    auto pixels=size()*devicePixelRatioF();
    auto dpr=devicePixelRatioF();
    if (m_nativeShapeSamplePixels!=pixels || m_nativeShapeSampleDpr!=dpr) {
        m_nativeShapeCommitQueued=false;
        updateInputMask();update();return;
    }
    const bool explicitInputShape=qEnvironmentVariableIntValue("DSP_X11_INPUT_SHAPE")==1;
    const bool autoInputShape=!qEnvironmentVariableIsSet("DSP_X11_INPUT_SHAPE");
    if ((explicitInputShape || autoInputShape) && isWindow() &&
        QGuiApplication::platformName()==QStringLiteral("xcb")) {
        struct NativeRect {short x,y;unsigned short width,height;};
        using Combine=void(*)(void*,unsigned long,int,int,int,NativeRect*,int,int,int);
        using CombineMask=void(*)(void*,unsigned long,int,int,int,unsigned long,int);
        using Query=int(*)(void*,int*,int*);
        using Flush=int(*)(void*);
        using Sync=int(*)(void*,int);
        using OpenDisplay=void*(*)(const char*);
        using CloseDisplay=int(*)(void*);
        using DefaultScreen=int(*)(void*);
        using InternAtom=unsigned long(*)(void*,const char*,int);
        using SelectionOwner=unsigned long(*)(void*,unsigned long);
        static QLibrary shapeLibrary(QStringLiteral("libXext.so.6"));
        static QLibrary xLibrary(QStringLiteral("libX11.so.6"));
        static const auto combine=reinterpret_cast<Combine>(shapeLibrary.resolve("XShapeCombineRectangles"));
        static const auto combineMask=reinterpret_cast<CombineMask>(shapeLibrary.resolve("XShapeCombineMask"));
        static const auto query=reinterpret_cast<Query>(shapeLibrary.resolve("XShapeQueryExtension"));
        static const auto flush=reinterpret_cast<Flush>(xLibrary.resolve("XFlush"));
        static const auto sync=reinterpret_cast<Sync>(xLibrary.resolve("XSync"));
        static const auto openDisplay=reinterpret_cast<OpenDisplay>(xLibrary.resolve("XOpenDisplay"));
        static const auto closeDisplay=reinterpret_cast<CloseDisplay>(xLibrary.resolve("XCloseDisplay"));
        static const auto defaultScreen=reinterpret_cast<DefaultScreen>(xLibrary.resolve("XDefaultScreen"));
        static const auto internAtom=reinterpret_cast<InternAtom>(xLibrary.resolve("XInternAtom"));
        static const auto selectionOwner=reinterpret_cast<SelectionOwner>(xLibrary.resolve("XGetSelectionOwner"));
        static std::unique_ptr<void,void(*)(void*)> connection(openDisplay?openDisplay(nullptr):nullptr,
            [](void *p){if(p&&closeDisplay)closeDisplay(p);});
        auto *display=connection.get();
        if(autoInputShape && !property("_dspCompositorAvailable").isValid()) {
            bool composited=false;
            if(display&&defaultScreen&&internAtom&&selectionOwner) {
                const auto name=QByteArray("_NET_WM_CM_S")+QByteArray::number(defaultScreen(display));
                const auto atom=internAtom(display,name.constData(),1);
                composited=atom&&selectionOwner(display,atom);
            }
            setProperty("_dspCompositorAvailable",composited);
            qInfo()<<"DSP X11 compositor:"<<composited<<m_modelPath;
        }
        static const bool shapeAvailable=[&] {
            int eventBase=0,errorBase=0;
            return display&&query&&query(display,&eventBase,&errorBase);
        }();
        if((explicitInputShape || property("_dspCompositorAvailable").toBool()) &&
            shapeAvailable && combine && combineMask && flush && sync) {
            auto window=winId();
            const bool reset=!mask().isEmpty() ||
                property("_dspInputWindow").toULongLong()!=qulonglong(window) ||
                property("_dspInputCanvas").toSize()!=pixels;
            if(reset) {
                QPointer<OverlayWidget> guard(this);
                if(!mask().isEmpty())clearMask();
                QGuiApplication::sync();
                if(!guard)return;
                if(!isVisible()) {m_nativeShapeCommitQueued=false;return;}
                window=winId();
                pixels=size()*devicePixelRatioF();
                dpr=devicePixelRatioF();
                if(m_nativeShapeSamplePixels!=pixels || m_nativeShapeSampleDpr!=dpr) {
                    m_nativeShapeCommitQueued=false;
                    updateInputMask();update();return;
                }
                // Visual and clip shapes are rectangular; only the input
                // region follows the alpha of the completed RGBA frame.
                combineMask(display,window,0,0,0,0,0);
                combineMask(display,window,1,0,0,0,0);
            }
            const QRegion visible=m_visibleShape;
            if(reset || property("_dspInputRegion").value<QRegion>()!=visible) {
                std::vector<NativeRect> rectangles;
                rectangles.reserve(visible.rectCount());
                for(const QRect &r:visible) {
                    const auto p=QRectF(r.x()*dpr,r.y()*dpr,r.width()*dpr,r.height()*dpr).toAlignedRect();
                    rectangles.push_back({short(p.x()),short(p.y()),
                        static_cast<unsigned short>(p.width()),static_cast<unsigned short>(p.height())});
                }
                combine(display,window,2,0,0,rectangles.data(),int(rectangles.size()),0,0);
                if(reset || property("previewTimeMs").isValid())sync(display,0);
                else flush(display);
                setProperty("_dspInputWindow",QVariant::fromValue(qulonglong(window)));
                setProperty("_dspInputCanvas",pixels);
                setProperty("_dspInputRegion",QVariant::fromValue(visible));
            }
            m_nativeShapeCommitQueued=false;
            return;
        }
    }
    // Non-composited desktops retain the legacy silhouette presentation.
    setProperty("_dspInputRegion",QVariant());
    setProperty("_dspInputCanvas",QVariant());
    setProperty("_dspInputWindow",QVariant());
    const auto visible=qtPresentationMask(m_visibleShape);
    if(visible!=mask()) {
        PerformanceProbe::Sample apply(applyMaskProbe,"applyMask",true);
        setMask(visible);
    }
    m_nativeShapeCommitQueued=false;
}
#endif
