#include "MoveTiming.h"
#include <QCursor>
#include <QCache>
#include <QJsonDocument>
#include "OverlayWidget.h"
#include "NocturneVfx.h"
#include "StatusVfx.h"
#include "OverlayGeometry.h"
#include "OverlayMotionTraits.h"
#if defined(Q_OS_WIN) && defined(__SSE2__)
#include <emmintrin.h>
#endif

#include <QApplication>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QOpenGLShaderProgram>
#include <QPainter>
#include <QPolygon>
#include <QRegion>
#include <QResizeEvent>
#include <QScreen>
#include <QShowEvent>
#include <QSurfaceFormat>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLPaintDevice>
#include <QTimer>
#include <QVarLengthArray>
#include <cstring>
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
#include <limits>
#include <span>
#include <optional>
#include <string_view>

namespace {
class LinuxFramePaintDevice final : public QOpenGLPaintDevice {
    QOpenGLFramebufferObject &m_target;
public:
    explicit LinuxFramePaintDevice(QOpenGLFramebufferObject &target)
        : QOpenGLPaintDevice(target.size()),m_target(target) {}
    void ensureActiveTarget() override {m_target.bind();}
};
// Both readbacks run sequentially on the GUI thread; no per-character duplication.
QByteArray &auxiliaryReadPixels() { static QByteArray buffer; return buffer; }

// Three-by-five bitmap glyphs keep the HUD sharp without a system font.
QRect drawPixelText(QPainter &painter, const QString &text, int center, int y, int scale,
                   const QColor &color, bool panel) {
    constexpr std::string_view alphabet = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/ &-'";
    constexpr std::array<unsigned, 41> glyphs{
        075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,
        025755,065656,034443,065556,074647,074644,034553,055755,072227,011153,
        055655,044447,057555,075555,025552,065644,025573,065655,074717,072222,
        055557,055552,055775,055255,055222,071247,011244,0,026357,006000,022000};
    if (text.isEmpty())
        return {};
    const int cells = 4 * int(text.size()) - 1;
    scale = std::min(scale, (painter.window().width() - 8) / cells);
    if (scale < 1)
        return {};
    const int width = cells * scale;
    const int left = std::clamp(center - width / 2, 4, std::max(4, painter.window().width() - width - 4));
    const QString normalized = text.normalized(QString::NormalizationForm_C);
    const auto draw = [&](bool outline) {
        // Batch glyph rectangles instead of issuing a separate painter call per pixel.
        QList<QRect> cells;
        cells.reserve(normalized.size() * 18);
        const auto pixel = [&](int x, int row) {
            const QRect cell(left + x * scale, y + row * scale, scale, scale);
            cells.append(outline ? cell.adjusted(-1, -1, 1, 1) : cell);
        };
        for (qsizetype i = 0; i < normalized.size(); ++i) {
            const QString parts = QString(normalized[i]).normalized(QString::NormalizationForm_D);
            const auto index = alphabet.find(parts.front().toLatin1());
            if (index == alphabet.npos)
                continue;
            const unsigned glyph = glyphs[index];
            const int x = 4 * int(i);
            for (int row = 0; row < 5; ++row)
                for (int col = 0; col < 3; ++col)
                    if (glyph & (1U << (14 - (3 * row + col))))
                        pixel(x + col, row);
            if (parts.size() == 1)
                continue;
            switch (parts[1].unicode()) {
            case 0x0300: pixel(x, -2); pixel(x + 1, -1); break;
            case 0x0301: pixel(x + 2, -2); pixel(x + 1, -1); break;
            case 0x0302: pixel(x, -1); pixel(x + 1, -2); pixel(x + 2, -1); break;
            case 0x0303: pixel(x, -1); pixel(x + 1, -2); pixel(x + 2, -2); break;
            case 0x0308: pixel(x, -2); pixel(x + 2, -2); break;
            case 0x0327: pixel(x + 1, 5); pixel(x, 6); break;
            }
        }
        if (!cells.isEmpty()) {
            painter.save();
            painter.setPen(Qt::NoPen);
            painter.setBrush(outline ? QColor(Qt::black) : color);
            painter.drawRects(cells.constData(), int(cells.size()));
            painter.restore();
        }
    };
    QRect panelBounds;
    if (panel) {
        const bool accented = normalized.normalized(QString::NormalizationForm_D) != normalized;
        const int padding = accented ? 2 * scale : 0;
        panelBounds = QRect(left - 4, y - 2 - padding, width + 8, 5 * scale + 4 + 2 * padding);
        painter.fillRect(panelBounds, Qt::black);
    }
    if (!panel)
        draw(true);
    draw(false);
    return panel ? panelBounds : QRect(left-1,y-2*scale-1,width+2,7*scale+2);
}

constexpr char VertexShader[] = R"GLSL(
#version 330 core
layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in ivec4 aBoneIds;
layout (location = 4) in vec4 aWeights;

uniform mat4 uProjection;
uniform mat4 uView;
uniform mat4 uModel;
uniform float uShell;
layout(std140) uniform Skinning {
    mat4 uBones[MAX_BONES];
};

out vec2 vTexCoord;
out vec3 vNormal;
out vec3 vWorldPosition;

void main() {
    mat4 skin = aWeights.x * uBones[aBoneIds.x]
              + aWeights.y * uBones[aBoneIds.y]
              + aWeights.z * uBones[aBoneIds.z]
              + aWeights.w * uBones[aBoneIds.w];
    vec4 worldPosition = uModel * skin * vec4(aPosition, 1.0);
    vNormal = mat3(uModel * skin) * aNormal;
    if (uShell > 0.0)
        worldPosition.xyz += normalize(vNormal) * uShell;
    vWorldPosition = worldPosition.xyz;
    vTexCoord = aTexCoord;
    gl_Position = uProjection * uView * worldPosition;
}
)GLSL";

constexpr char FragmentShader[] = R"GLSL(
#version 330 core
in vec2 vTexCoord;
in vec3 vNormal;
in vec3 vWorldPosition;

uniform sampler2D uDiffuse;
uniform float uSummoningWhite;
uniform float uOpacity;
uniform int uMaterialAlpha;
uniform float uAlphaCutoff;
uniform float uMaterialOpacity;
uniform vec4 uTint;
uniform float uLevelShade;
uniform float uEnergyTime;
uniform float uShell;

out vec4 fragColor;

void main() {
    if (uShell > 0.0) {
        vec4 energy = texture(uDiffuse, vTexCoord + vec2(uEnergyTime * 0.11, -uEnergyTime * 0.19));
        float pulse = 0.66 + 0.34 * sin(vWorldPosition.y * 15.0 - uEnergyTime * 10.0);
        if (energy.a < 0.08)
            discard;
        vec3 cyan = mix(vec3(0.05, 0.61, 0.91), vec3(0.77, 1.0, 1.0), energy.b * pulse);
        fragColor = vec4(mix(cyan, vec3(0.18), uLevelShade), energy.a * pulse * uOpacity * 0.76);
        return;
    }
    vec4 albedo = texture(uDiffuse, vTexCoord);
    if (uMaterialAlpha == 0) albedo.a = 1.0;
    else if (uMaterialAlpha == 1) {
        if (albedo.a * uMaterialOpacity < uAlphaCutoff) discard;
        albedo.a = 1.0;
    } else {
        albedo.a *= uMaterialOpacity;
        if (albedo.a < 0.02) discard;
    }

    vec3 lightDirection = normalize(vec3(-0.35, 0.75, 0.55));
    float diffuse = max(dot(normalize(vNormal), lightDirection), 0.0);
    float illumination = 0.52 + 0.48 * diffuse;
    vec3 color = mix(albedo.rgb * illumination, uTint.rgb, uTint.a);
    fragColor = vec4(mix(mix(color, vec3(1.0), uSummoningWhite), vec3(0.18), uLevelShade), albedo.a * uOpacity);
}
)GLSL";

// Loaded sprite sheets are immutable. Share decoded pixels among identical
// characters, while bounding retained frames to 24 MiB. QImage copies are
// implicitly shared, so recoloring a frame in paintGL detaches safely.
QImage sharedSpriteFrame(const QString &path) {
    static QCache<QString, QImage> cache(24 * 1024); // KiB
    const QFileInfo info(path);
    // Modifying a sprite file in the character editor invalidates this key.
    const QString key = info.absoluteFilePath() + QLatin1Char('#') +
                        QString::number(info.size()) + QLatin1Char('#') +
                        QString::number(info.lastModified().toMSecsSinceEpoch());
    if (const auto *cached = cache.object(key))
        return *cached;
    QImage frame(path);
    if (!frame.isNull()) {
        const qsizetype cost = (frame.sizeInBytes() + 1023) / 1024;
        if (cost > 0 && cost <= cache.maxCost())
            cache.insert(key, new QImage(frame), int(cost));
    }
    return frame;
}

} // namespace

void OverlayWidget::initializeGL() {
    initializeOpenGLFunctions();
    // A recreated Qt context must never reuse an FBO from the old one.
    m_linuxFrameDevice.reset();
    m_linuxFrameFbo.reset();
    m_linuxShapeSamplePending=false;
    if (qEnvironmentVariableIntValue("DSP_PERF") == 1) {
        const auto string = [this](GLenum name) {
            const auto *value = glGetString(name);
            return value ? QString::fromLatin1(reinterpret_cast<const char *>(value)) : QString();
        };
        qInfo() << "DSP_PERF_CONTEXT" << m_modelPath << "vendor" << string(GL_VENDOR)
                << "renderer" << string(GL_RENDERER) << "version" << string(GL_VERSION)
                << "swapInterval" << context()->format().swapInterval()
                << "platform" << QGuiApplication::platformName();
    }

    GLint depthBits = 0;
    glGetIntegerv(GL_DEPTH_BITS, &depthBits);
    qInfo() << "DSP OpenGL depth buffer:" << depthBits << "bits";
    if (depthBits < 16)
        qWarning() << "DSP 3D rendering has insufficient depth precision.";

    glClearColor(0.0F, 0.0F, 0.0F, 0.0F);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    setStraightAlphaBlend();
    glDisable(GL_CULL_FACE);

    // Decode the same 16 immutable seal images once per process, rather than
    // loading 16 copies for every summoned character. QImage assignment here
    // shares pixel memory until a caller explicitly modifies a frame.
    static const auto sharedSealFrames = [] {
        std::array<QImage, 16> images;
        for (int i = 0; i < int(images.size()); ++i)
            images[i].load(QStringLiteral(":/seal/frame_%1.png").arg(
                i + 1, 2, 10, QLatin1Char('0')));
        return images;
    }();
    m_sealFrames = sharedSealFrames;
    if (m_modelPath.endsWith(".png", Qt::CaseInsensitive)) {
        const QDir folder = QFileInfo(assetPath()).absoluteDir();
        int widest = 1, tallest = 1;
        for (const QString &action : {QString("idle"), QString("attack"), QString("hurt"),
                                      QString("exorcise"), QString("victory"), QString("walk"), QString("run"),
                                      QString("fly"), QString("float"), QString("fall")}) {
            auto &frames = m_spriteFrames[action];
            for (const auto &file : folder.entryList({action + "-*.png"}, QDir::Files, QDir::Name)) {
                QImage frame = sharedSpriteFrame(folder.filePath(file));
                if (frame.isNull())
                    continue;
                // The raised weapon extends above the regular Doomguy frames.
                if (action != "victory" || m_modelPath != "models/Doom/DoomMarine/idle.png") {
                    widest = std::max(widest, frame.width());
                    tallest = std::max(tallest, frame.height());
                }
                frames.push_back(frame);
            }
            if (frames.isEmpty()) {
                if ((action == "idle" || action == "attack" || action == "hurt" || action == "exorcise") && !m_customSpriteActions.contains(action))
                    return;
                m_spriteFrames.remove(action);
            }
        }
        QFile moveManifest(folder.filePath("move-sprites.json"));
        if (moveManifest.open(QIODevice::ReadOnly)) {
            const auto moves = QJsonDocument::fromJson(moveManifest.readAll()).object();
            for (auto it = moves.begin(); it != moves.end(); ++it) {
                const auto variant = it.value().toString();
                const QString action = "move-" + variant;
                if (variant.isEmpty() || variant.contains('/') || variant.contains('\\'))
                    continue;
                if (!m_spriteFrames.contains(action)) {
                    QList<QImage> frames;
                    for (const auto &file : folder.entryList({action + "-*.png"}, QDir::Files, QDir::Name)) {
                        QImage frame = sharedSpriteFrame(folder.filePath(file));
                        if (!frame.isNull())
                            frames.append(frame);
                    }
                    if (frames.isEmpty())
                        continue;
                    m_spriteFrames.insert(action, frames);
                }
                m_moveSprites.insert(it.key(), action);
            }
        }
        // Explicit frame lists override conventional files only when all frames load.
        for (auto it = m_customSpriteActions.begin(); it != m_customSpriteActions.end(); ++it) {
            QList<QImage> frames;
            QList<SpriteAction::Frame> metadata;
            const auto paths = it.value().toArray();
            if (paths.isEmpty() || paths.size() > 256) continue;
            bool timed = false;
            for (const auto &value : paths) {
                SpriteAction::Frame meta;
                auto frame = SpriteAction::loadFrame(value, QDir(QCoreApplication::applicationDirPath()), QDir(QStringLiteral(JACKFROST_SOURCE_DIR)), meta);
                if (frame.isNull()) { frames.clear(); break; }
                timed |= value.isObject();
                frames.append(frame); metadata.append(meta);
            }
            if (!frames.isEmpty()) {
                m_spriteFrames.insert(it.key(), frames);
                if (timed) m_frameMetadata.insert(it.key(), metadata);
            }
        }
        for (const QString &required : {QString("idle"), QString("attack"), QString("hurt"), QString("exorcise")})
            if (!m_spriteFrames.contains(required)) { m_spriteFrames.clear(); return; }
        for (auto it = m_customMoveAnimations.begin(); it != m_customMoveAnimations.end(); ++it) {
            const auto action = dsp::moveAction(it.value());
            if (m_spriteFrames.contains(action)) m_moveSprites.insert(it.key(), action);
        }
        // Doom sheets use smaller source pixels. Reserve more of the overlay for them.
        const bool doom = m_modelPath.startsWith("models/Doom/");
        const double fitHeight=dsp::visualNumber(m_visual,"spriteFitHeight",doom?200.:150.,1.,2000.);
        const double fitWidth=dsp::visualNumber(m_visual,"spriteFitWidth",doom?210.:160.,1.,2000.);
        m_spriteScale = std::min(fitHeight/tallest,fitWidth/widest)*m_viewportScale;
        if (m_targetHeightPx>0) {
            // Measure visible pixels, not transparent sheet padding. One
            // reference factor for all frames keeps animations proportional.
            double refW=0.,refH=0.;
            const auto &idle=m_spriteFrames.constFind("idle").value();
            const auto metadata=m_frameMetadata.value("idle");
            for (qsizetype index=0;index<idle.size();++index) {
                const auto alpha=idle[index].convertToFormat(QImage::Format_Alpha8);
                const double frameScale=metadata.value(index).scale;
                int left=alpha.width(),right=-1,top=alpha.height(),bottom=-1;
                for(int y=0;y<alpha.height();++y) {
                    const auto *row=alpha.constScanLine(y);
                    for(int x=0;x<alpha.width();++x) if(row[x]>48) {
                        left=std::min(left,x);right=std::max(right,x);
                        top=std::min(top,y);bottom=std::max(bottom,y);
                    }
                }
                if(right>=left) {
                    // The first visible idle frame is also the full-size
                    // reference at the end of the summoning stretch.
                    refW=double(right-left+1)*frameScale;
                    refH=double(bottom-top+1)*frameScale;
                    break;
                }
            }
            if(refH<=0. || refW<=0.) {
                qCritical()<<"Empty sprite height reference:"<<m_modelPath;
                return;
            }
            m_spriteScale=dsp::desktopHeightScale(QSizeF(refW,refH),
                m_targetHeightPx,m_desktopScale,heightReferenceScreen());
            m_effectiveReferenceHeight=refH*m_spriteScale;
            m_referenceBodyWidth=refW*m_spriteScale;
            m_heightCalibrated=true;
        } else m_spriteScale*=m_desktopScale;
#ifdef Q_OS_LINUX
        // Never resize Qt's widget while initializeGL is constructing its FBO.
        QTimer::singleShot(0,this,[this]{setViewportScale(m_viewportScale);});
#else
        setViewportScale(m_viewportScale);
#endif
        m_ready = true;
        m_clock.start();
        return;
    }
    if (!m_staticModel && m_animationClips.isEmpty()) {
        const QString path = m_clipPath.isEmpty() ? QStringLiteral("animations/clips.json") : m_clipPath;
        if (!m_clips.load(QDir(QCoreApplication::applicationDirPath()).filePath(path)))
            m_clips.load(QDir(QStringLiteral(JACKFROST_SOURCE_DIR)).filePath(path));
    }
    m_ready = loadShaders() && loadModel();
    if (m_ready) {
        for (auto it = m_customMoveAnimations.begin(); it != m_customMoveAnimations.end(); ++it)
            if (m_clips.contains(dsp::moveAction(it.value()))) m_moveSprites.insert(it.key(), dsp::moveAction(it.value()));
        m_clock.start();
    } else {
        qCritical() << "Could not initialize Jack Frost's renderer.";
    }
}

void OverlayWidget::resizeGL(int width, int height) {
    const float fieldOfView = m_clipPath.isEmpty() || m_clips.usesImportedMaterials() ? 42.0F : 46.0F;
    m_projection = dsp::canvasProjection(OverlaySize*m_viewportScale,QSize(width,height),fieldOfView);
}

void OverlayWidget::projectInteraction(const glm::mat4 &camera, const glm::mat4 &model, float yaw) {
    // The same reference points work at any viewport scale. During the
    // animated moves, offset them by the projected motion of the torso joint.
    const double blend = std::clamp((yaw + DefaultYaw) / (2. * DefaultYaw), 0., 1.);
    const auto mapPoint = [&](QPointF point) {
        return QPointF(m_visualPadding + point.x() * (width()-2*m_visualPadding) / OverlaySize.width(),
                       m_visualPadding + point.y() * (height()-2*m_visualPadding) / OverlaySize.height());
    };
    QPointF offset;
    if (m_hasChestPose) {
        if (!m_chestRest || (m_action == "idle" && m_actionTime == 0))
            m_chestRest = m_chestPose;
        const auto project = [&](glm::vec3 point) {
            const auto p = camera * model * glm::vec4(point, 1);
            return QPointF((1 + p.x / p.w) * width() / 2, (1 - p.y / p.w) * height() / 2);
        };
        offset = project(m_chestPose) - project(*m_chestRest);
    }
    const auto visualOffset = m_spriteFrames.isEmpty() ? dsp::visualModelOffset(m_visual,m_action) : QPointF();
    const auto chest = mapPoint(m_leftAnchor.chest * (1 - blend) + m_rightAnchor.chest * blend) + offset + visualOffset;
    const QSizeF size(m_chestSize.width() * (width()-2*m_visualPadding) / OverlaySize.width(),
                      m_chestSize.height() * (height()-2*m_visualPadding) / OverlaySize.height());
    m_chestArea = QRectF(chest - QPointF(size.width(), size.height()) / 2., size);
    m_headAnchor = mapPoint(m_leftAnchor.head * (1 - blend) + m_rightAnchor.head * blend) + offset + visualOffset;
}

void OverlayWidget::projectHudAnchors(const glm::mat4 &camera) {
    m_hudHeadScreen.reset();m_hudFeetScreen.reset();m_gripScreen.reset();
    QPointF grip; int hands=0;
    for (const auto &hand:m_gripWorld) if(const auto p=dsp::projectedAnchor(camera,hand,size())) {grip+=*p;++hands;}
    if(hands) m_gripScreen=grip/double(hands);
    if(m_hudHeadWorld) m_hudHeadScreen=dsp::projectedAnchor(camera,*m_hudHeadWorld,size());
    double sumX=0.,bottom=std::numeric_limits<double>::lowest();
    int count=0;
    for(const auto &foot:m_hudFeetWorld)
        if(const auto p=dsp::projectedAnchor(camera,foot,size())) {
            sumX+=p->x();bottom=std::max(bottom,p->y());++count;
        }
    if(count) m_hudFeetScreen=QPointF(sumX/count,bottom);
}

QRectF OverlayWidget::projectedSkinBounds(const glm::mat4 &camera, bool *complete) const {
    if (complete) *complete=true;
    double minX=std::numeric_limits<double>::max(),minY=minX,maxX=-minX,maxY=-minX;
    for(int slot=0;slot<MaxBones;++slot) if(m_skinBounds[slot].valid) {
        const auto transform=camera*m_boneMatrices[slot];
        m_skinBounds[slot].corners([&](glm::vec3 point){
            if(const auto p=dsp::projectedAnchor(transform,point,size())) {
                minX=std::min(minX,p->x());minY=std::min(minY,p->y());
                maxX=std::max(maxX,p->x());maxY=std::max(maxY,p->y());
            } else if (complete) *complete=false;
        });
    }
    return maxX>minX && maxY>minY ? QRectF(QPointF(minX,minY),QPointF(maxX,maxY)) : QRectF{};
}

void OverlayWidget::renderModelPass(const glm::mat4 &projection, const glm::mat4 &view,
                                    const glm::mat4 &wanderModel, const QColor &tint,
                                    bool minecraftDeath, bool exorcising, bool intro,
                                    float reveal, float poseSeconds) {
    if (m_clips.usesImportedAnimations() || m_linuxFrameActive) {
        // Query the actual drawing framebuffer, not the context's initial
        // surface (initializeGL runs before Qt creates its widget FBO).
        if (!m_importedDepthReported) {
            GLint depthBits = 0;
            glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                                  GL_FRAMEBUFFER_ATTACHMENT_DEPTH_SIZE, &depthBits);
            qInfo() << "DSP GLB draw framebuffer depth:" << depthBits << "bits" << m_modelPath;
            setProperty("_dspModelDepthBits",depthBits);
            if (depthBits < 16) qWarning() << "DSP GLB drawing framebuffer lacks usable depth";
            m_importedDepthReported = true;
        }
        // QPainter may have changed GL state during the summoning seal.
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
        glClearDepth(1.0);
        glClear(GL_DEPTH_BUFFER_BIT);
        glFrontFace(GL_CCW);
        glCullFace(GL_BACK);
    }
    m_program->bind();
    // GLM matrices are natively column-major, the layout required by OpenGL.
    // Uploading them directly also avoids any widget/toolkit matrix convention.
    glUniformMatrix4fv(m_projectionUniform, 1, GL_FALSE,
                       glm::value_ptr(projection));
    glUniformMatrix4fv(m_viewUniform, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(m_modelUniform, 1, GL_FALSE, glm::value_ptr(wanderModel));
    glBindBuffer(GL_UNIFORM_BUFFER, m_boneBuffer);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(m_boneMatrices), m_boneMatrices.data());
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, m_boneBuffer);
    m_program->setUniformValue("uDiffuse", 0);
    m_program->setUniformValue("uLevelShade", m_levelShade);
    m_program->setUniformValue("uTint", tint.isValid()
         ? QVector4D(tint.redF(), tint.greenF(), tint.blueF(), tint.alphaF()) : QVector4D());
    m_program->setUniformValue(
        "uOpacity", minecraftDeath ? float(std::clamp((1.6 - m_actionTime) / .24, 0., 1.)) :
            exorcising ? float(std::clamp(1. - m_actionTime / 1.6, 0., 1.)) : 1.f);
    m_program->setUniformValue("uSummoningWhite", reveal < 1.0F ? 1.0F : 0.0F);

    const auto drawMeshes = [this](bool translucentOverlay, unsigned int texture = 0) {
        for (const Mesh &mesh : m_meshes) {
            const bool front=mesh.carryPart==m_nearArm || mesh.carryPart==2;
            if((m_carryPass==1 && front)||(m_carryPass==2 && !front)) continue;
            if (mesh.translucentOverlay != translucentOverlay)
                continue;
            if (m_clips.usesImportedAnimations()) {
                if (mesh.cullBackFaces) glEnable(GL_CULL_FACE);
                else glDisable(GL_CULL_FACE);
            }
            const auto selected=texture ? texture : (m_action == "attack" || ghastMouthOpen) && m_ghastShootingTexture ? m_ghastShootingTexture : mesh.texture;
            const auto policy=m_texturePolicies.find(selected);
            // Keep the existing Linux material behavior unless explicitly
            // classified by the loader.
            m_program->setUniformValue("uMaterialAlpha",policy==m_texturePolicies.end()?2:int(policy->second.alpha));
            m_program->setUniformValue("uAlphaCutoff",policy==m_texturePolicies.end()?.02F:policy->second.cutoff);
            m_program->setUniformValue("uMaterialOpacity",policy==m_texturePolicies.end()?1.F:policy->second.opacity);
            glBindTexture(GL_TEXTURE_2D,selected);
            glBindVertexArray(mesh.vao);
            glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, nullptr);
        }
    };
    glActiveTexture(GL_TEXTURE0);
    m_program->setUniformValue("uShell", 0.F);
    drawMeshes(false);
    if (m_staticModel || !m_clipPath.isEmpty() || m_clips.usesImportedAnimations()) {
        // Composite masked decals over the base surface without writing depth.
        // Imported embedded clips have no external clipPath.
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        drawMeshes(true);
        glDepthFunc(GL_LESS);
        glDepthMask(GL_TRUE);
    }

    if (chargedCreeper && m_chargedTexture && !intro) {
        glDepthMask(GL_FALSE);
        m_program->setUniformValue("uShell", .045F);
        m_program->setUniformValue("uEnergyTime", poseSeconds);
        drawMeshes(false, m_chargedTexture);
        glDepthMask(GL_TRUE);
    }

    if (m_clips.usesImportedAnimations()) glDisable(GL_CULL_FACE);
    glBindVertexArray(0);
    m_program->release();
}

std::optional<QPointF> OverlayWidget::renderSpritePass(QColor tint, const QJsonObject &visualAction,
    bool intro, bool minecraftDeath, bool exorcising, float motionSeconds,
    float introDuration, float reveal, float verticalScale, float bob, float roll, float deathAngle) {
    std::optional<QPointF> spriteHead;
    const bool knight = m_modelPath == "models/HollowKnight/idle.png";
    const bool specificAttack = m_action == "attack" && m_inBattle &&
                                !m_moveSprite.isEmpty();
    const auto action = m_spriteFrames.constFind(specificAttack ? m_moveSprite : m_action);
    const bool jump = m_action == "victory" && action == m_spriteFrames.cend();
    const bool loop = !jump && (action == m_spriteFrames.cend() || m_action == "idle" || m_action == "walk" ||
                               m_action == "run" || m_action == "fly" || m_action == "float");
    const auto &frames = (action == m_spriteFrames.cend() || jump) ? m_spriteFrames.constFind("idle").value() : action.value();
    const double duration = m_action == "attack" ? (specificAttack ? m_moveDuration : 1.2) : m_action == "hurt" ? .65 : m_action == "victory" ? 2.4 : 1.6;
    const bool cacoIdle = m_action == "idle" &&
                          m_modelPath == "models/Doom/Cacodemon/idle.png";
    qsizetype index = (jump || cacoIdle) ? 0 : loop
        ? SpriteAction::uniformFrame(frames.size(), std::max(0.f, motionSeconds - introDuration), 7., true)
        : SpriteAction::uniformFrame(frames.size(), proceduralTime(), frames.size() / duration, false);
    const bool facesLeft = m_inBattle ? m_facingYaw < 0 : m_wanderEnabled && !m_wanderRight;
    const bool mirrorSprite = facesLeft != m_visual.value("sourceFacesLeft").toBool(false);
    const bool directionalIdle = m_action == "idle" && frames.size() >= 2 &&
        m_modelPath == "models/Roster2D/CaptainFalcon/idle.png";
    if (directionalIdle)
        index = facesLeft ? 1 : 0;
    if (m_action == "idle" && frames.size() == 4) {
        const float elapsed = std::max(0.F, motionSeconds - introDuration);
        if (m_modelPath == "models/Roster2D/Pikachu/idle.png") {
            const float phase = std::fmod(elapsed, 10.F + 3.F / 7.F);
            index = phase < 10.F ? 0 : std::min<qsizetype>(3, 1 + qsizetype((phase - 10.F) * 7.F));
        } else if (m_modelPath == "models/Roster2D/MrGameAndWatch/idle.png") {
            const int beat = int(elapsed * 7.F) % 14;
            index = beat < 10 ? beat % 2 : beat - 10;
        }
    }
    const auto metadata = m_frameMetadata.value(action == m_spriteFrames.cend() ? QStringLiteral("idle") : action.key());
    SpriteAction::Frame meta;
    if (!metadata.isEmpty()) {
        index = SpriteAction::sample(metadata, loop ? std::max(0.f, motionSeconds - introDuration) : proceduralTime(), loop);
        meta = metadata[index];
    }
    QImage frame = frames[index];
    if (gripping && m_modelPath == "models/Roster2D/MasterHand/idle.png" &&
        !m_spriteFrames.value("exorcise").isEmpty())
        frame = m_spriteFrames.constFind("exorcise").value().first();
    if (intro)
        tint = QColor(255, 255, 255, qRound(255 * (1 - reveal)));
    if (tint.isValid()) {
        frame = frame.convertToFormat(QImage::Format_ARGB32_Premultiplied);
        QPainter color(&frame);
        color.setCompositionMode(QPainter::CompositionMode_SourceAtop);
        color.fillRect(frame.rect(), tint);
    }

    if (m_levelShade > 0) {
        frame = frame.convertToFormat(QImage::Format_ARGB32_Premultiplied);
        QPainter shade(&frame);
        shade.setCompositionMode(QPainter::CompositionMode_SourceAtop);
        shade.fillRect(frame.rect(), QColor::fromRgbF(.18, .18, .18, m_levelShade));
    }
    const double progress = std::clamp((proceduralTime() - .22) / .64, 0., 1.);
    const double second = std::clamp((proceduralTime() - 1.03) / .58, 0., 1.);
    const double lift = jump ? 4 * (27 * progress * (1 - progress) +
                                     18 * second * (1 - second)) : 0;
    const bool caco = m_modelPath == "models/Doom/Cacodemon/idle.png";
    const double hover = caco && shotPoseLocked ? 24. :
                         cacoIdle ? 24. + 7. * std::sin(motionSeconds * 2.8) : 0.;
    const QPointF center(width() / 2. + dsp::visualNumber(m_visual,"offsetX",0,-500,500) + dsp::visualNumber(visualAction,"offsetX",0,-500,500), m_visualPadding + (RestingBounds.bottom() - lift - hover - bob) * m_viewportScale + dsp::visualNumber(m_visual,"groundOffsetY",0,-500,500) + dsp::visualNumber(visualAction,"offsetY",0,-500,500));
    QPainter painter(renderPaintDevice());
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
    const qreal dpr = painter.device()->devicePixelRatioF();
    const int scale = std::max(1, int(std::floor(m_spriteScale * dpr)));
    QSize pixels;
    if (m_targetHeightPx>0) {
        // Fractional uniform scaling permits a requested height smaller than
        // a source frame. Explicit width/height cannot stretch this mode.
        pixels=(QSizeF(frame.size())*(m_spriteScale*dpr*meta.scale)).toSize();
    } else {
        pixels=(dsp::visualSpriteSize(QSizeF(frame.size()) * (scale / dpr), m_visual, m_action,m_characterSize) * (dpr * meta.scale)).toSize();
        if(m_visual.isEmpty() && m_characterSize==1.F) pixels=frame.size()*(scale*meta.scale);
    }
    pixels = pixels.expandedTo(QSize(1,1));
    if (interactionScale != 1.F)
        pixels *= interactionScale;
    if (intro)
        pixels.setHeight(std::max(1, qRound(pixels.height() * verticalScale)));
    const QPoint origin(qRound(center.x() * dpr - pixels.width() * (mirrorSprite ? 1-meta.anchor.x() : meta.anchor.x()) + meta.offset.x() * dpr * (mirrorSprite ? -1 : 1)),
                        qRound(center.y() * dpr - pixels.height() * meta.anchor.y() + meta.offset.y() * dpr));
    const bool frontalVictory = m_action == "victory" &&
                                  m_modelPath == "models/Doom/DoomMarine/idle.png";
    if (mirrorSprite && !directionalIdle && (!frontalVictory || m_inBattle))
        frame = frame.mirrored(true, false);
    if (minecraftDeath) {
        painter.translate(center);
        painter.rotate(deathAngle);
        painter.translate(-center);
    } else if (roll != 0) {
        painter.translate(center);
        painter.rotate(roll);
        painter.translate(-center);
    }
    const QRectF spriteRect(QPointF(origin) / dpr, QSizeF(pixels) / dpr);
    expandCanvasIfNeeded(painter.worldTransform().mapRect(spriteRect));
    m_cacoMouth.reset();
    if (m_modelPath == "models/Doom/Cacodemon/idle.png" && m_action == "attack" &&
        index == frames.size() - 1) {
        // Center of the blue opening in attack-02.png, in native sprite pixels.
        const qreal mouthX = mirrorSprite ? frame.width() - 56.5 : 56.5;
        const QPointF mouth(spriteRect.left() + mouthX * spriteRect.width() / frame.width(),
                            spriteRect.top() + 36.5 * spriteRect.height() / frame.height());
        m_cacoMouth = (painter.worldTransform().map(mouth)).toPoint();
    }
    {
        const auto silhouette = frame.convertToFormat(QImage::Format_Alpha8);
        int left = frame.width(), top = frame.height(), right = -1, bottom = -1;
        for (int y = 0; y < silhouette.height(); ++y)
            for (int x = 0; x < silhouette.width(); ++x)
                if (silhouette.constScanLine(y)[x]) {
                    left = std::min(left, x); right = std::max(right, x);
                    top = std::min(top, y); bottom = std::max(bottom, y);
                }
        if (right >= left) {
            const qreal sx = spriteRect.width() / frame.width();
            const qreal sy = spriteRect.height() / frame.height();
            const QRectF untransformedBody(
                spriteRect.topLeft() + QPointF(left * sx, top * sy),
                QSizeF((right - left + 1) * sx, (bottom - top + 1) * sy));
            QRectF body = painter.transform().mapRect(untransformedBody);
            if (intro && m_targetHeightPx<=0) {
                const double sec=property("previewTimeMs").isValid()?property("previewTimeMs").toDouble()/1000.:m_clock.elapsed()/1000.;
                const auto delta=dsp::summonShift(QPointF(body.center().x(),body.bottom()),sealBounds().center(),(1.6-sec)/.20);
                const auto inverse=painter.worldTransform().inverted();
                painter.translate(inverse.map(delta)-inverse.map(QPointF()));
                body=painter.transform().mapRect(untransformedBody);
            }
            // Grounded locomotion frames can have different transparent
            // margins and anchor metadata. Align the painted contact point
            // to the same baseline before the HUD/physical floor is sampled.
            // Do not alter summon, airborne, jump or reaction poses.
            const bool groundedLoop=!intro && !exorcising && !m_wanderFloat && !caco &&
                (m_action=="idle" || m_action=="idle_low_hp" || m_action=="walk" || m_action=="run");
            if (groundedLoop) {
                const double baseline=m_visualPadding+RestingBounds.bottom()*m_viewportScale+
                    dsp::visualNumber(m_visual,"groundOffsetY",0,-500,500);
                const QPointF delta(0.,baseline-body.bottom());
                const auto inverse=painter.worldTransform().inverted();
                painter.translate(inverse.map(delta)-inverse.map(QPointF()));
                body=painter.worldTransform().mapRect(untransformedBody);
            }
            m_inputBody = body;
            spriteHead = QPointF(body.center().x(), body.top());
            if (m_battleEffectClock.isValid())
                m_battleEffectBody = body;
        }
    }
    if (exorcising && m_modelPath == "models/Roster2D/Zelda/idle.png")
        painter.setOpacity(std::clamp((1.6 - m_actionTime) / .65, 0., 1.));
    if (outsideFrozen)
        painter.translate(std::sin(motionSeconds * 125.66F), 0.);
    currentSprite = frame;
    painter.drawImage(spriteRect, frame);
    painter.end();
    return spriteHead;
}

void OverlayWidget::paintGL() {
#ifdef Q_OS_WIN
    if (m_independentActive && !m_independentPaintDevice) return;
    if (!m_independentPaintDevice && property("_dspSharedProducer").toBool()) {
        renderIsolatedLinuxFrame();
        return;
    }
#endif
    PerformanceProbe::Sample sample(performanceProbe,"paintGL");
#ifdef Q_OS_LINUX
    if(!qEnvironmentVariableIsSet("DSP_LINUX_ISOLATED_FRAME") ||
       qEnvironmentVariableIntValue("DSP_LINUX_ISOLATED_FRAME")==1) {
        renderIsolatedLinuxFrame();
        return;
    }
#endif
    renderFrame();
}

void OverlayWidget::renderIsolatedLinuxFrame() {
    // Qt owns only the presentation destination. All draws and readbacks
    // for the model, sprite, seal and HUD use our own complete RGBA8 FBO.
    const GLuint destination=defaultFramebufferObject();
    const QSize pixels=size()*devicePixelRatioF();
    if(!destination || pixels.isEmpty() || m_linuxFrameActive)return;
    // Guard against the precise old-size/new-size corruption reported on
    // X11. The requested logical size alone is not proof of FBO dimensions.
    glBindFramebuffer(GL_FRAMEBUFFER,destination);
    GLint attachmentType=GL_NONE,attachmentName=0,w=0,h=0;
    glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,
        GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&attachmentType);
    if(attachmentType==GL_TEXTURE || attachmentType==GL_RENDERBUFFER)
        glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,
            GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&attachmentName);
    if(attachmentType==GL_TEXTURE && attachmentName) {
        GLint previous=0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&previous);
        glBindTexture(GL_TEXTURE_2D,GLuint(attachmentName));
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&w);
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&h);
        glBindTexture(GL_TEXTURE_2D,GLuint(previous));
    } else if(attachmentType==GL_RENDERBUFFER && attachmentName) {
        GLint previous=0;
        glGetIntegerv(GL_RENDERBUFFER_BINDING,&previous);
        glBindRenderbuffer(GL_RENDERBUFFER,GLuint(attachmentName));
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,&w);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_HEIGHT,&h);
        glBindRenderbuffer(GL_RENDERBUFFER,GLuint(previous));
    }
    if(QSize(w,h)!=pixels || glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) {
        if(property("_dspIsolatedFrameReady").toBool() || !property("_dspIsolatedFrameReady").isValid())
            qWarning()<<"DSP presentation FBO not yet ready:"<<m_modelPath<<"actual"<<QSize(w,h)<<"expected"<<pixels;
        setProperty("_dspIsolatedFrameReady",false);
        m_shapeDirty=true;
        return;
    }
    if(!m_linuxFrameFbo || !m_linuxFrameFbo->isValid() || m_linuxFrameFbo->size()!=pixels) {
        m_linuxFrameDevice.reset();
        m_linuxFrameFbo.reset();
        QOpenGLFramebufferObjectFormat format;
        format.setSamples(0);
        format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
        format.setInternalTextureFormat(GL_RGBA8);
        m_linuxFrameFbo=std::make_unique<QOpenGLFramebufferObject>(pixels,format);
        if(m_linuxFrameFbo->isValid())
            m_linuxFrameDevice=std::make_unique<LinuxFramePaintDevice>(*m_linuxFrameFbo);
        m_sampledFeet.reset();m_restHudHead.reset();m_restHudCanvas={};
        m_shapeDirty=true;
    }
    if(!m_linuxFrameDevice || !m_linuxFrameFbo->bind()) {
        qWarning()<<"DSP isolated framebuffer unavailable:"<<m_modelPath<<pixels;
        glBindFramebuffer(GL_FRAMEBUFFER,destination);
        setProperty("_dspIsolatedFrameReady",false);
        return;
    }
    m_linuxFrameDevice->setDevicePixelRatio(devicePixelRatioF());
    m_linuxFrameActive=true;
    m_linuxShapeSamplePending=false;
    renderFrame();
    m_linuxFrameActive=false;
#ifdef Q_OS_WIN
    // The shared presenter consumes the CPU snapshot from syncVisibleShape.
    // Its transparent producer never displays the Qt color attachment.
    if (property("_dspSharedProducer").toBool()) {
        glBindFramebuffer(GL_FRAMEBUFFER,destination);
        glViewport(0,0,pixels.width(),pixels.height());
        setProperty("_dspIsolatedFrameReady",!m_sharedCompletedFrame.isNull());
        return;
    }
#endif
    // Copy the completed color image as-is, preserving premultiplied alpha.
    glBindFramebuffer(GL_READ_FRAMEBUFFER,m_linuxFrameFbo->handle());
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,destination);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    // Do not associate a new native input shape with a failed presentation.
    // Isolate the copy's error from any earlier GL state diagnostics.
    for(int n=0;n<16 && glGetError()!=GL_NO_ERROR;++n){}
    glBlitFramebuffer(0,0,pixels.width(),pixels.height(),0,0,pixels.width(),pixels.height(),
                      GL_COLOR_BUFFER_BIT,GL_NEAREST);
    const auto copyError=glGetError();
    QOpenGLFramebufferObject::bindDefault();
    glBindFramebuffer(GL_FRAMEBUFFER,destination);
    glViewport(0,0,pixels.width(),pixels.height());
    if(copyError!=GL_NO_ERROR) {
        qWarning()<<"DSP complete-frame copy failed:"<<m_modelPath<<copyError;
        setProperty("_dspIsolatedFrameReady",false);
        m_shapeDirty=true;
        return;
    }
#ifdef Q_OS_LINUX
    if(m_linuxShapeSamplePending)queueLinuxShapeCommit();
#endif
    setProperty("_dspIsolatedFrameReady",true);
}

bool OverlayWidget::prepareTargetHeight(GLuint drawTarget, QSize framePixels) {
    // The calibration draw is never presented. It contains a complete,
    // unscaled idle model, no seal, HUD, stretch or gameplay effects.
    // Fit even a very small or wide source model into the measurement buffer.
    const QString savedAction=m_action;
    const double savedTime=m_actionTime;
    m_action=QStringLiteral("idle");
    m_actionTime=0.;
    if (!m_staticModel) updatePose(0.F);
    const glm::mat4 view=glm::lookAt(glm::vec3(0.F,1.35F,7.20F),
        glm::vec3(0.F,1.35F,.15F),glm::vec3(0.F,1.F,0.F));
    const float yaw=(m_inBattle || !m_wanderEnabled ? m_facingYaw : m_wanderYaw) *
        (m_inBattle ? 1.F : 1.F-m_clips.frontalBlend(activeClip(),visualClipTime()));
    // Height mode is authoritative: old global/action scale overrides
    // do not multiply the requested character height.
    constexpr float visualScale=1.F;
    const glm::mat4 model=glm::rotate(glm::scale(glm::mat4(1.F),glm::vec3(visualScale)),
        glm::radians(yaw),glm::vec3(0.F,1.F,0.F))*m_modelFit;
    const QRectF estimate=projectedSkinBounds(m_projection*view*model);
    double probeScale=1.;
    glm::mat4 probe(1.F);
    if (estimate.isValid()) {
        probeScale=std::clamp(std::min(.76*width()/estimate.width(),
                                      .76*height()/estimate.height()),.001,100.);
        const double cx=2.*estimate.center().x()/width()-1.;
        const double cy=1.-2.*estimate.center().y()/height();
        probe[0][0]=float(probeScale);
        probe[1][1]=float(probeScale);
        probe[3][0]=float(-cx*probeScale);
        probe[3][1]=float(-cy*probeScale);
    }
    renderModelPass(probe*m_projection,view,model,QColor(),false,false,true,1.F,0.F);
    glBindFramebuffer(GL_FRAMEBUFFER,drawTarget);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    const int w=framePixels.width(),h=framePixels.height();
    auto &pixels=auxiliaryReadPixels();
    pixels.resize(qsizetype(w)*h*4);
    glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    int left=w,right=-1,top=h,bottom=-1;
    for(int y=0;y<h;++y) {
        const auto *row=reinterpret_cast<const unsigned char*>(pixels.constData())+qsizetype(y)*w*4;
        for(int x=0;x<w;++x) if(row[4*x+3]>48) {
            left=std::min(left,x);right=std::max(right,x);
            top=std::min(top,y);bottom=std::max(bottom,y);
        }
    }
    // Erase the reference draw before any visible part of the summon.
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glClearColor(0,0,0,0);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    m_action=savedAction;
    m_actionTime=savedTime;
    if(right<left || bottom<top) {
        qCritical()<<"Cannot measure targetHeightPx for"<<m_modelPath;
        return false;
    }
    const double units=devicePixelRatioF()*probeScale;
    const QSizeF natural((right-left+1)/units,(bottom-top+1)/units);
    m_heightZoom=dsp::desktopHeightScale(natural,m_targetHeightPx,
        m_desktopScale,heightReferenceScreen());
    m_effectiveReferenceHeight=natural.height()*m_heightZoom;
    m_referenceBodyWidth=std::min(natural.width(),natural.height()*1.25)*m_heightZoom;
    m_heightCalibrated=true;
    // Reserve a stable locomotion envelope before any visible frame. Use
    // the measured idle foot plus the change in the projected skin envelope,
    // so conservative bone boxes do not become the character's floor.
    if (const auto anchor=dsp::projectedAnchor(m_projection*view,glm::vec3(0.F),size())) {
        const double probeCenter=estimate.isValid()?estimate.center().y():height()/2.;
        const double rawBottom=probeCenter+((h-top)/devicePixelRatioF()-height()/2.)/probeScale;
        const double probeCenterX=estimate.isValid()?estimate.center().x():width()/2.;
        const double rawCenterX=probeCenterX+((left+right+1)/(2.*devicePixelRatioF())-width()/2.)/probeScale;
        projectHudAnchors(m_projection*view*model);
        const QPointF resting(m_hudFeetScreen ? m_hudFeetScreen->x() : rawCenterX, rawBottom);
        m_summonAnchor=(*anchor+(resting-*anchor)*m_heightZoom+
            dsp::visualModelOffset(m_visual,QStringLiteral("idle")))-QPointF(canvasOriginOffset());
        double extra=0.;
        if (estimate.isValid() && !m_staticModel) {
            for (const QString &action : {QStringLiteral("idle"),QStringLiteral("walk"),QStringLiteral("run"),QStringLiteral("idle_low_hp")}) {
                if (action!="idle" && !m_clips.contains(action)) continue;
                m_action=action;
                const double duration=std::max(.1,m_clips.duration(action,2.));
                for(int i=0;i<=24;++i) {
                    m_actionTime=duration*i/24.;
                    updatePose(float(m_actionTime));
                    for(float facing : {-DefaultYaw,0.F,DefaultYaw}) {
                        const auto sampleModel=glm::rotate(glm::mat4(1.F),glm::radians(facing*
                            (1.F-m_clips.frontalBlend(activeClip(),visualClipTime()))),glm::vec3(0,1,0))*m_modelFit;
                        const auto bounds=projectedSkinBounds(m_projection*view*sampleModel);
                        if(bounds.isValid()) {
                            const double delta=bounds.bottom()-estimate.bottom()+
                                dsp::visualModelOffset(m_visual,action).y();
                            extra=std::max(extra,delta);
                        }
                    }
                }
            }
            m_action=savedAction;
            m_actionTime=savedTime;
            updatePose(0.F);
        }
        const double floor=anchor->y()+(rawBottom-anchor->y()+extra)*m_heightZoom;
        // Keep the anchor nonnegative even for models that hover above the
        // logical origin. Nothing in the simulation treats a negative foot
        // as a real reference.
        m_groundFoot=std::max(0,int(std::ceil(floor))-canvasOriginOffset().y()+24);
        // Calibrate before the first visible seal, not after the body appears.
        if (m_desktopPosition && !isDragging()) {
            if (const auto *display=QGuiApplication::screenAt(*m_desktopPosition+canvasOriginOffset())) {
                QPoint p=*m_desktopPosition;
                p.setY(std::min(p.y(),display->availableGeometry().bottom()-*m_groundFoot-40));
                if(p!=*m_desktopPosition) {
                    setDesktopPosition(p);
                    if(onSummonPositionCalibrated) onSummonPositionCalibrated(p);
                }
            }
        }
    }
    // Arrange any required initial padding before the visible summon starts.
    // A resize preserves the focal length and does not recalibrate the model.
    if (estimate.isValid()) {
        const auto anchor=dsp::projectedAnchor(m_projection*view,glm::vec3(0.F),size());
        if (anchor) {
            QRectF scaled(*anchor+(estimate.topLeft()-*anchor)*m_heightZoom,
                          estimate.size()*m_heightZoom);
            scaled=scaled.united(sealBounds());
            scaled.adjust(0,0,0,40.);
            expandCanvasIfNeeded(scaled);
        }
    }
    return true;
}

void OverlayWidget::renderFrame() {
    const auto framePixels=size()*devicePixelRatioF();
    // Snapshot the actual drawing target. Qt owns the widget FBO (the Windows
    // independent backend owns a different one). Never bind framebuffer 0.
    GLint drawTarget=0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&drawTarget);
    glBindFramebuffer(GL_FRAMEBUFFER,GLuint(drawTarget));
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    glPixelStorei(GL_PACK_ALIGNMENT,4);
    glPixelStorei(GL_PACK_ROW_LENGTH,0);
    glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    glPixelStorei(GL_PACK_SKIP_ROWS,0);
    glViewport(0,0,framePixels.width(),framePixels.height());
    resizeGL(width(),height());
    glClearColor(0.F,0.F,0.F,0.F);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glEnable(GL_BLEND);
    setStraightAlphaBlend();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!m_ready) {
        return;
    }

    if (m_targetHeightPx>0 && !m_heightCalibrated && m_spriteFrames.isEmpty()) {
        if (!prepareTargetHeight(GLuint(drawTarget),framePixels)) {
            m_ready=false;
            return;
        }
        // The one-off measurement does not consume the summoning animation.
        if (!property("previewTimeMs").isValid()) m_clock.restart();
    }
    if (m_targetHeightPx>0) {
        if (!m_spriteFrames.isEmpty()) {
            m_summonAnchor=QPointF(width()/2.+dsp::visualNumber(m_visual,"offsetX",0,-500,500),
                m_visualPadding+RestingBounds.bottom()*m_viewportScale+dsp::visualNumber(m_visual,"groundOffsetY",0,-500,500))-QPointF(canvasOriginOffset());
        }
    }
    const QVariant previewTime = property("previewTimeMs");
    const float seconds =
        static_cast<float>(previewTime.isValid() ? previewTime.toInt() : m_clock.elapsed()) /
        1000.0F;
    // Sixteen frames at 10 fps. Jack remains absent for the first half.
    constexpr float RevealAt = 0.8F;
    constexpr float StretchDuration = 0.22F;
    constexpr float IntroDuration = 1.6F;
    const bool intro = seconds < IntroDuration;
    const QVariant previewPoseTime=property("previewPoseTimeMs");
    const float poseSeconds = previewPoseTime.isValid() ? previewPoseTime.toFloat()/1000.F :
        previewTime.isValid() ? seconds :
        float((m_posePaused ? m_pauseStarted : m_clock.elapsed()) - m_pausedTime) / 1000.f;
    const float playback = float(dsp::visualPlaybackRate(m_visual, m_action));
    const float motionSeconds = IntroDuration + (poseSeconds - IntroDuration) * playback;
    m_inputBody = QRectF();
    QColor tint;
    if (m_takingDamage)
        tint = QColor(255, 35, 40, 170);
    else if (m_combatStatus == "infection")
        tint = QColor(98, 181, 84, 180);
    else if (m_combatStatus == "poison")
        tint = QColor(162, 68, 224, 160);
    else if (m_combatStatus == "charm")
        tint = QColor(255, 85, 185, 150);
    else if (m_combatStatus == "freeze")
        tint = QColor(35, 120, 255, 180);
    else if (m_combatStatus == "stone")
        tint = QColor(133, 133, 133, 225);
    if (outsideFrozen)
        tint = QColor(98,182,255,100);
    if (swallowed)
        tint = QColor(24, 9, 34, 224);
    if (creeperFlash)
        tint = QColor(Qt::white);
    const bool minecraft = m_modelPath.startsWith("models/Minecraft/");
    const bool minecraftDeath = minecraft && m_action == "exorcise";
    const bool exorcising = minecraftDeath || (!m_staticModel && m_action == "exorcise");
    const float deathFall = float(std::clamp(m_actionTime / .42, 0., 1.));
    const float deathAngle = 90.F * deathFall * deathFall * (3.F - 2.F * deathFall);
    if (minecraftDeath)
        tint = QColor(255, 32, 29, 180);
    if (!intro && !m_introFinished) {
        m_introFinished = true;
        updateInputMask();
    }
    if ((intro || (exorcising && !minecraftDeath)) && m_effects) {
        // Paint below the model. Native painting restores GL state for the mesh.
        QPainter painter(renderPaintDevice());
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(
            sealBounds(),
            m_sealFrames[std::clamp(exorcising ? 15 - static_cast<int>(m_actionTime * 10)
                                               : static_cast<int>(seconds * 10.0F),
                                    0, 15)]);
        painter.end();
        glBindFramebuffer(GL_FRAMEBUFFER,GLuint(drawTarget));
        glViewport(0,0,framePixels.width(),framePixels.height());
        glDisable(GL_SCISSOR_TEST); glDisable(GL_STENCIL_TEST);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE);
        glEnable(GL_BLEND);
        setStraightAlphaBlend();
    }
    if (seconds < RevealAt) {
        m_chestArea = {};
        // Before reveal, only the seal (or a transparent framebuffer) is drawn.
        // Repeated frames have exactly the same alpha if geometry is unchanged.
        const int sealFrame = m_effects ? std::clamp(exorcising ? 15 - static_cast<int>(m_actionTime * 10) : static_cast<int>(seconds * 10.F), 0, 15) : -1;
        const auto bounds = sealBounds();
        if (m_introFinished || m_shapeDirty || m_cachedSealFrame != sealFrame || m_cachedSealSize != size() ||
            m_cachedSealDpr != devicePixelRatioF() || m_cachedSealBounds != bounds) {
            syncVisibleShape();
            m_cachedSealFrame = sealFrame;
            m_cachedSealSize = size();
            m_cachedSealDpr = devicePixelRatioF();
            m_cachedSealBounds = bounds;
        }
        return;
    }
    m_cachedSealFrame = -2;
    const float reveal = std::clamp((seconds - RevealAt) / StretchDuration, 0.0F, 1.0F);
    const float verticalScale = std::max(0.001F, 1.0F - std::pow(1.0F - reveal, 3.0F)) *
                                (exorcising && !minecraftDeath ? std::max(.001, 1. - m_actionTime / 1.6) : 1.);
    if (!m_staticModel && m_spriteFrames.isEmpty())
        updatePose(std::max(0.0F, motionSeconds - IntroDuration));

    const auto modelOffset = dsp::visualModelOffset(m_visual,m_action);
    const glm::mat4 view = glm::lookAt(glm::vec3(0.0F, 1.35F, 7.20F), glm::vec3(0.0F, 1.35F, 0.15F),
                                       glm::vec3(0.0F, 1.0F, 0.0F));
    glm::mat4 projection = m_projection;
    if (m_spriteFrames.isEmpty()) {
        if (m_targetHeightPx>0 && m_heightCalibrated) {
            // Uniform clip-space zoom around the model's ground anchor.
            // Unlike world-space rescaling this is linear in logical pixels
            // and preserves perspective, proportions and the original rig.
            const auto anchor=projection*view*glm::vec4(0,0,0,1);
            if (anchor.w>0.F) {
                glm::mat4 zoom(1.F);
                const float z=float(m_heightZoom);
                zoom[0][0]=z; zoom[1][1]=z;
                zoom[3][0]=(1.F-z)*anchor.x/anchor.w;
                zoom[3][1]=(1.F-z)*anchor.y/anchor.w;
                projection=zoom*projection;
            }
        }
        projection[2][0] -= float(2*modelOffset.x()/std::max(width(),1));
        projection[2][1] += float(2*modelOffset.y()/std::max(height(),1));
    }
    const bool straightSlime = m_modelPath.contains("/Slime/");
    const bool moving = !shotPoseLocked && !straightSlime && !m_wanderVelocity.isNull() && !m_inBattle && !intro;
    const bool floating = !shotPoseLocked && !ghastMouthOpen && m_wanderFloat && !m_inBattle && !intro;
    const float pace = float(std::min(1., std::abs(m_wanderVelocity.x()) / 170.));
    const float wave = std::sin(motionSeconds * (floating ? 2.8F : 11.F));
    const float bob = outsideLift + (moving && !floating && std::abs(m_wanderVelocity.y())<1. ? 3.F * pace * std::abs(wave) : 0.F);
    const float roll = outsideTilt + (moving ? pace * (floating ? (m_wanderRight ? -5.F : 5.F) : wave * 4.F) : 0.F);
    const float desiredYaw = m_wanderRight ? DefaultYaw : -DefaultYaw;
    const float frameSeconds = m_renderFrameClock.isValid()
        ? float(m_renderFrameClock.nsecsElapsed()) / 1.e9F : 1.F / 60.F;
    m_renderFrameClock.restart();
    const float yawBlend = previewTime.isValid() ? .16F : wanderYawBlend(frameSeconds);
    if (!m_inBattle && std::abs(m_wanderVelocity.x())>1.) m_wanderYaw=desiredYaw;
    else m_wanderYaw += yawBlend * (desiredYaw - m_wanderYaw);
    // Direction changes are presentation changes; clip-driven yaw is not.
    // Wait for a walking turn to settle instead of caching a transitional pose.
    const bool fixedFacing=m_inBattle;
    m_hudFacing=(fixedFacing ? m_facingYaw : desiredYaw)>=0.F ? 1 : -1;
    m_hudFacingSettled=!m_spriteFrames.isEmpty() || fixedFacing ||
        std::abs(m_wanderYaw-desiredYaw)<3.F;
    const float yaw = actionFacingYaw(m_wanderYaw,m_facingYaw,m_inBattle);
    m_renderedFacingYaw = yaw;
    const auto visualAction = m_visual.value("animationOverrides").toObject().value(m_action).toObject();
    const float visualScale = m_targetHeightPx>0 ? 1.F : m_characterSize*float(m_desktopScale) *
        float(dsp::visualNumber(m_visual,"scale",1,.1,4) * dsp::visualNumber(visualAction,"scale",1,.1,4));
    glm::mat4 model =
        glm::rotate(glm::scale(glm::mat4(1.0F), glm::vec3(creeperScale, verticalScale * creeperScale, creeperScale) * visualScale),
                    glm::radians(yaw), glm::vec3(0.0F, 1.0F, 0.0F)) * m_modelFit;
    if (m_modelPath == "models/Snowman/boneco.glb" && !intro) {
        const float t = float(proceduralTime());
        float height = 0.F, stretch = 1.F, width = 1.F, tilt = 0.F, nod = 0.F, spin = 0.F;
        if (m_action == "sit") {
            stretch = 1.F - .2F * std::min(1.F, t * 5.F);
            width = 1.F + .1F * std::min(1.F, t * 5.F);
        } else if (m_action == "dance" || m_action == "victory") {
            height = .26F * std::abs(std::sin(t * 5.F));
            spin = m_inBattle ? 0.F : t * 4.F;
            tilt = .1F * std::sin(t * 5.F);
        } else if (m_action == "wave" || m_action == "attack") {
            tilt = .25F * std::sin(t * 9.F);
        } else if (m_action == "jump") {
            height = .85F * std::sin(glm::pi<float>() * std::clamp(t / .9F, 0.F, 1.F));
        } else if (m_action == "thumbs" || m_action == "hurt") {
            nod = .2F * std::sin(t * 10.F);
        } else if (moving) {
            height = .17F * std::abs(std::sin(motionSeconds * 6.F));
            tilt = .08F * std::sin(motionSeconds * 6.F);
        } else if (m_action == "idle") {
            stretch += .02F * std::sin(motionSeconds * 2.F);
        }
        auto pose = glm::translate(glm::mat4(1.F), glm::vec3(0.F, height, 0.F));
        pose = glm::rotate(pose, tilt, glm::vec3(0.F, 0.F, 1.F));
        pose = glm::rotate(pose, nod, glm::vec3(1.F, 0.F, 0.F));
        pose = glm::rotate(pose, spin, glm::vec3(0.F, 1.F, 0.F));
        model = glm::scale(pose, glm::vec3(width, stretch, width)) * model;
    }
    const bool rigidMob = m_modelPath.startsWith("models/Minecraft/");
    const float actionPulse = std::sin(float(std::clamp(proceduralTime() /
        (m_action == "victory" ? 2.4 : m_action == "hurt" ? .65 : 1.2), 0., 1.)) * glm::pi<float>());
    const float mobLift = rigidMob && m_action == "victory" ? actionPulse * .38F : 0.F;
    const float mobLean = rigidMob && (m_action == "hurt" ||
        (m_action == "attack" && !usesHumanoidMobMotion(m_modelPath) &&
         m_modelPath != "models/Minecraft/IronGolem/irongolem.obj"))
        ? actionPulse * (m_action == "attack" ? 14.F : -12.F) : 0.F;
    auto wanderModel = glm::translate(glm::mat4(1.F), glm::vec3(0.F, bob * .009F + mobLift, 0.F)) *
        glm::rotate(glm::mat4(1.F), glm::radians(mobLean), glm::vec3(1.F, 0.F, 0.F)) *
        glm::rotate(glm::mat4(1.F), glm::radians(roll), glm::vec3(0.F, 0.F, 1.F)) * model;

    if (minecraftDeath) {
        const float direction = yaw < 0.F ? -1.F : 1.F;
        const auto turn = glm::rotate(glm::mat4(1.F), glm::radians(direction * deathAngle),
                                      glm::vec3(0, 0, 1));
        const float lift = std::abs(std::sin(glm::radians(deathAngle))) * .3F;
        wanderModel = glm::translate(glm::mat4(1.F), glm::vec3(0, lift, 0)) * turn * model;
    }
    if (m_modelPath == "models/Minecraft/Ghast/ghast.obj") {
        // Red mouth center in the shooting texture: u=24/64, v=5/32.
        const glm::vec4 clip = projection * view * wanderModel * glm::vec4(0.F, .15625F, -.5F, 1.F);
        if (clip.w > 0.)
            m_ghastMouth = QPoint(qRound((1.F + clip.x / clip.w) * width() / 2.F),
                                  qRound((1.F - clip.y / clip.w) * height() / 2.F));
    }
    if(m_spriteFrames.isEmpty() && intro && m_targetHeightPx<=0) {
        const auto bounds=projectedSkinBounds(projection*view*wanderModel);
        const auto ground=dsp::projectedAnchor(projection*view,glm::vec3(0.F),size());
        const QPointF base=bounds.isValid()?QPointF(bounds.center().x(),bounds.bottom()):ground.value_or(sealBounds().center());
        const auto delta=dsp::summonShift(base,sealBounds().center(),(IntroDuration-seconds)/.20);
        glm::mat4 shift(1.F);
        shift[3][0]=float(2*delta.x()/std::max(width(),1));
        shift[3][1]=float(-2*delta.y()/std::max(height(),1));
        projection=shift*projection;
    }
    projectInteraction(projection * view, model, yaw);
    projectHudAnchors(projection*view*wanderModel);
    if(m_spriteFrames.isEmpty() && !intro) {
        bool complete=false;
        const auto bodyBounds = projectedSkinBounds(projection*view*wanderModel,&complete);
#ifdef Q_OS_WIN
        // Positive homogeneous depth and normalized skin weights bound every
        // triangle by the projected bone boxes. Leave the actual FBO untouched.
        if (m_independentPaintDevice && devicePixelRatioF()==1 && complete &&
            m_clips.usesImportedAnimations() && m_targetHeightPx>0 && !chargedCreeper &&
            !exorcising && bodyBounds.isValid()) {
            const auto visible=bodyBounds.intersected(QRectF(rect()));
            if (visible.isValid())
                m_independentReadRect=visible.toAlignedRect().adjusted(-4,-4,4,4).intersected(rect());
        }
#endif
        if(bodyBounds.isValid()) m_inputBody = bodyBounds;
        if(m_visualPadding<768) expandCanvasIfNeeded(bodyBounds);
    }

    std::optional<QPointF> spriteHead;
    if (!m_spriteFrames.isEmpty()) {
        PerformanceProbe::Sample pass(spritePassProbe, "spritePass", true);
        spriteHead = renderSpritePass(tint, visualAction, intro, minecraftDeath, exorcising,
            motionSeconds, IntroDuration, reveal, verticalScale, bob, roll, deathAngle);
    } else {
        PerformanceProbe::Sample pass(modelPassProbe, "modelPass", true);
        renderModelPass(projection, view, wanderModel, tint, minecraftDeath,
                        exorcising, intro, reveal, poseSeconds);
    }

    m_carryRearFrame={}; m_carryFrontFrame={};
    if(endermanHolding && !intro && property("_dspSharedProducer").toBool() && m_spriteFrames.isEmpty()) {
        // Select the nearer arm from camera-space depth, not a fixed side.
        const auto camera=view*wanderModel;
        const auto left=camera*glm::vec4(-.3125F,1.4F,0.F,1.F);
        const auto right=camera*glm::vec4(.3125F,1.4F,0.F,1.F);
        m_nearArm=right.z>=left.z?1:-1;
        if(!m_carryFbo || m_carryFbo->size()!=framePixels) {
            QOpenGLFramebufferObjectFormat fmt; fmt.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
            m_carryFbo=std::make_unique<QOpenGLFramebufferObject>(framePixels,fmt);
        }
        if(m_carryFbo->isValid()) {
            for(int pass=1;pass<=2;++pass) {
                m_carryFbo->bind(); glViewport(0,0,framePixels.width(),framePixels.height());
                glClearColor(0,0,0,0); glDepthMask(GL_TRUE); glEnable(GL_DEPTH_TEST);
                glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                m_carryPass=pass;
                renderModelPass(projection,view,wanderModel,tint,minecraftDeath,exorcising,intro,reveal,poseSeconds);
                QImage img=m_carryFbo->toImage(); img.setDevicePixelRatio(devicePixelRatioF());
                if(pass==1) m_carryRearFrame=img; else m_carryFrontFrame=img;
            }
            m_carryPass=0;
            glBindFramebuffer(GL_FRAMEBUFFER,GLuint(drawTarget));
        }
    }
    // Sprite QPainter has finished. Sample only the same complete draw target.
    glBindFramebuffer(GL_FRAMEBUFFER,GLuint(drawTarget));
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    glPixelStorei(GL_PACK_ALIGNMENT,4);
    glPixelStorei(GL_PACK_ROW_LENGTH,0);
    glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    glPixelStorei(GL_PACK_SKIP_ROWS,0);
    PerformanceProbe::Sample pass(overlayPassProbe, "overlayPass", true);
    renderOverlayPass(intro, exorcising, spriteHead, projection, view, model, GLuint(drawTarget));
}

void OverlayWidget::renderOverlayPass(bool intro, bool exorcising, std::optional<QPointF> spriteHead,
    const glm::mat4 &projection, const glm::mat4 &view, const glm::mat4 &model, GLuint drawTarget) {
    if (m_impactClock.isValid() && m_impactClock.elapsed() >= 1000) {
        m_impactClock.invalidate();
        updateInputMask();
    }
    if (m_moveClock.isValid() && m_moveClock.elapsed() >= 1550) {
        m_moveClock.invalidate();
        updateInputMask();
    }
    // Geometry of the actual rectangles painted in this completed overlay pass.
    m_vitalsPanelBounds = {};
    m_appliedVitalsLift=0;
    m_renderedLogicalY.reset();
    m_testBodyBeforeHud=QImage();
    // Measure the actual body of this frame before drawing any HUD. Rest-pose
    // anchors are useful for horizontal stability, not as a vertical ceiling
    // for every attack, recoil, turn or low-HP animation.
    QRectF frameBody;
    const qreal ratio=devicePixelRatioF();
    const int w=qRound(width()*ratio), h=qRound(height()*ratio);
    bool bodyPixelsCurrent=false;
    QRect bodyPixelBounds;
    QRect readArea(0,0,w,h);
#ifdef Q_OS_WIN
    if (m_independentPaintDevice) readArea=m_independentReadRect;
#endif
    if (!intro && w>0 && h>0) {
        if (!m_spriteFrames.isEmpty() && m_inputBody.isValid() && !exorcising) {
            frameBody=m_inputBody.intersected(QRectF(rect()));
        } else {
            auto &pixels=auxiliaryReadPixels();
            pixels.resize(qsizetype(w)*h*4);
            { PerformanceProbe::Sample read(headReadProbe,"frameBodyRead",true);
              if (readArea.size()==QSize(w,h)) {
                  glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
              } else {
                  // Leave the rows in canvas coordinates for the collision pass.
                  const int firstRow=h-1-readArea.bottom();
                  glPixelStorei(GL_PACK_ROW_LENGTH,w);
                  glReadPixels(readArea.left(),firstRow,readArea.width(),readArea.height(),
                               GL_RGBA,GL_UNSIGNED_BYTE,
                               pixels.data()+(qsizetype(firstRow)*w+readArea.left())*4);
                  glPixelStorei(GL_PACK_ROW_LENGTH,0);
              }
            }
            bodyPixelsCurrent=true;
            int left=w,right=-1,top=h,bottom=-1;
            const int end=readArea.right()+1;
            for (int y=h-1-readArea.bottom();y<h-readArea.top();++y) {
                const auto *row=reinterpret_cast<const unsigned char*>(pixels.constData())+qsizetype(y)*w*4;
                int first=readArea.left();
#if defined(Q_OS_WIN) && defined(__SSE2__)
                // Four RGBA pixels per load. Only the high byte of each lane
                // participates, exactly matching the scalar alpha threshold.
                const auto emptyBlock=[row](int x) {
                    const auto rgba=_mm_loadu_si128(reinterpret_cast<const __m128i*>(row+4*x));
                    const auto alpha=_mm_srli_epi32(rgba,24);
                    return !_mm_movemask_epi8(_mm_cmpgt_epi32(alpha,_mm_set1_epi32(48)));
                };
                while(first+4<=end && emptyBlock(first)) first+=4;
#endif
                while(first<end && row[4*first+3]<=48) ++first;
                if(first==end) continue;
                int last=end-1;
#if defined(Q_OS_WIN) && defined(__SSE2__)
                while(last-first>=4 && emptyBlock(last-3)) last-=4;
#endif
                while(last>first && row[4*last+3]<=48) --last;
                left=std::min(left,first);right=std::max(right,last);
                top=std::min(top,h-1-y);bottom=std::max(bottom,h-1-y);
            }
            if(right>=left && bottom>=top) {
                bodyPixelBounds=QRect(QPoint(left,top),QPoint(right,bottom));
                frameBody=QRectF(left/ratio,top/ratio,(right-left+1)/ratio,(bottom-top+1)/ratio);
            }
        }
    }
    int frameLift=0;
    if (frameBody.isValid()) {
        // Keep physics in unpadded, unshifted coordinates. Otherwise the
        // visual lift would feed back into gravity and oscillate at the floor.
        m_rawVitalsFoot=int(std::ceil(frameBody.bottom()))-canvasOriginOffset().y();
        const bool refresh=dsp::hudReferenceChanged(m_sampledFeet.has_value(),
            m_restHudFacing,m_hudFacing,m_restHudCanvas,size());
        if (dsp::idleHudName(m_action) && !m_canvasResizeQueued && m_hudFacingSettled && refresh) {
            const double anatomicalX=m_hudFeetScreen ? m_hudFeetScreen->x() :
                m_hudHeadScreen ? m_hudHeadScreen->x() : frameBody.center().x();
            m_sampledFeet=dsp::vitalsAnchor(QPointF(anatomicalX,frameBody.bottom()),width(),m_visualPadding);
            if (!m_groundFoot)
                m_groundFoot=std::max(0,m_rawVitalsFoot+16);
            m_restHudCanvas=size();
            m_restHudFacing=m_hudFacing;
            if(m_clips.usesImportedAnimations()) {
                QPointF head(frameBody.center().x(),frameBody.top());
                if(m_hudHeadScreen && frameBody.adjusted(-8,-8,8,8).contains(*m_hudHeadScreen) &&
                    m_hudHeadScreen->y()<=frameBody.top()+frameBody.height()*.42) {
                    head=*m_hudHeadScreen;
                    head.ry()-=std::clamp(frameBody.height()*.07,4.,18.);
                }
                m_restHudHead=head-QPointF(m_visualPadding,m_visualPadding);
            }
        }
        // Same-frame layout, even if the window manager constrains a large
        // transparent canvas. Lift the drawn body, never the panel over it.
        // Apply even with vitals temporarily hidden (body-only test capture).
        const auto *display=screen();
        const QRect visible=display ? rect().intersected(
            display->availableGeometry().translated(-mapToGlobal(QPoint()))) : rect();
        const int actualY=mapToGlobal(canvasOriginOffset()).y();
        const int logicalY=m_desktopPosition && !isDragging() ? m_desktopPosition->y() : actualY;
        const QRect workArea=display ? display->availableGeometry() : QRect(mapToGlobal(QPoint()),size());
        // Keep one presentation origin for a stationary character. A pose
        // which contracts must never lower the root again (the old sawtooth
        // oscillation). Real movement and monitor changes start a new layout.
        if (!m_lastLayoutY || *m_lastLayoutY!=logicalY || m_lastLayoutArea!=workArea) {
            m_lastLayoutY=logicalY;
            m_lastLayoutArea=workArea;
            m_presentedY=logicalY;
        }
        if (!m_presentedY) m_presentedY=logicalY;
        const bool shared=property("_dspSharedProducer").toBool();
        if (shared || carryMotionOwned || heldHurt || endermanHolding) *m_presentedY=logicalY;
        if (!shared && !carryMotionOwned && !heldHurt && !visible.isEmpty() && !m_wanderFloat && std::abs(m_wanderVelocity.y())<1. && !endermanHolding) {
            *m_presentedY=dsp::stableVitalsRoot(*m_presentedY,actualY,
                frameBody.bottom(),visible.bottom());
        }
        // Signed compensation keeps the global root stable even when Qt
        // repositions an oversized transparent window.
        frameLift=shared ? 0 : actualY-*m_presentedY;
        if (frameLift!=0) {
            const QSize pixels(w,h);
            if(!m_vitalsLiftFbo || m_vitalsLiftFbo->size()!=pixels) {
                QOpenGLFramebufferObjectFormat format;
                format.setSamples(0);
                format.setInternalTextureFormat(GL_RGBA8);
                m_vitalsLiftFbo=std::make_unique<QOpenGLFramebufferObject>(pixels,format);
            }
            const int dy=std::clamp(qRound(frameLift*ratio),1-h,h-1);
            if(m_vitalsLiftFbo->isValid() && dy!=0) {
                glDisable(GL_SCISSOR_TEST);
                glDisable(GL_STENCIL_TEST);
                glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
                glBindFramebuffer(GL_READ_FRAMEBUFFER,drawTarget);
                glBindFramebuffer(GL_DRAW_FRAMEBUFFER,m_vitalsLiftFbo->handle());
                glBlitFramebuffer(0,0,w,h,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
                glBindFramebuffer(GL_DRAW_FRAMEBUFFER,drawTarget);
                glClearColor(0,0,0,0);
                glClear(GL_COLOR_BUFFER_BIT);
                glBindFramebuffer(GL_READ_FRAMEBUFFER,m_vitalsLiftFbo->handle());
                if (dy>0)
                    glBlitFramebuffer(0,0,w,h-dy,0,dy,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
                else
                    glBlitFramebuffer(0,-dy,w,h,0,0,w,h+dy,GL_COLOR_BUFFER_BIT,GL_NEAREST);
                glBindFramebuffer(GL_FRAMEBUFFER,drawTarget);
                frameBody.translate(0,-dy/ratio);
                frameLift=qRound(dy/ratio);
            } else {
                glBindFramebuffer(GL_FRAMEBUFFER,drawTarget);
                frameLift=0;
            }
        }
        m_appliedVitalsLift=frameLift;
        m_renderedLogicalY=actualY-frameLift;
        m_inputBody=frameBody;
    }
    // Collision uses actual body alpha before HUD, not the anatomy rectangle.
    m_itemBodyRegion=QRegion();
    // A one-to-one framebuffer lift only translates rows. Reuse the exact
    // source pixels, clipping the translated bounds to the final canvas.
    const int sourceLift=bodyPixelsCurrent && bodyPixelBounds.isValid() && ratio==1 ? frameLift : 0;
    if(!intro && frameBody.isValid() && w>0 && h>0) {
        glBindFramebuffer(GL_FRAMEBUFFER,drawTarget);
        auto &bodyPixels=auxiliaryReadPixels(); bodyPixels.resize(qsizetype(w)*h*4);
        const bool reuse=bodyPixelsCurrent && frameLift==sourceLift && bodyPixelBounds.isValid();
        if(!reuse) glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,bodyPixels.data());
        QVector<QRect> runs;
        const QRect scan=reuse ? bodyPixelBounds.translated(0,-sourceLift).intersected(QRect(0,0,w,h))
                               : QRect(0,0,w,h);
        const auto origin=canvasOriginOffset();
        for(int y=scan.top();y<=scan.bottom();++y) {
            const auto *row=reinterpret_cast<const unsigned char*>(bodyPixels.constData())+qsizetype(h-1-y-sourceLift)*w*4;
            int start=-1;
            for(int x=scan.left();x<=scan.right()+1;++x) {
                const bool opaque=x<=scan.right() && row[x*4+3]>48;
                if(opaque && start<0) start=x;
                if(!opaque && start>=0) {
                    const QRectF run(start/ratio,y/ratio,(x-start)/ratio,1./ratio);
                    runs.append(run.toAlignedRect().translated(-origin));start=-1;
                }
            }
        }
        // Merge scanline runs once rather than repeatedly unioning a growing region.
        if(ratio==1. && !runs.isEmpty()) m_itemBodyRegion.setRects(runs.constData(),int(runs.size()));
        else for(const auto &run:runs) m_itemBodyRegion|=QRegion(run);
    }
    // Prefer actual skeletal landmarks. For assets without a skeleton,
    // use the visible body as a fallback only when no authored anatomy exists.
    // A nominal viewport height is not the height of a rendered character.
    const auto authored=m_visual.value("anatomy").toObject();
    if (frameBody.isValid()) {
        const double height=frameBody.height();
        QPointF head=m_hudHeadScreen.value_or(QPointF(frameBody.center().x(),frameBody.top()+frameLift));
        QPointF feet=m_hudFeetScreen.value_or(QPointF(head.x(),frameBody.bottom()+frameLift));
        if (!m_hudHeadScreen && m_hudFeetScreen)
            head.setX(feet.x());
        head.ry()-=frameLift; feet.ry()-=frameLift;
        const double span=std::max(12.,std::abs(feet.y()-head.y()));
        const QPointF center((head.x()+feet.x())*.5,(head.y()+feet.y())*.5);
        const double width=std::min(frameBody.width(),span*.56);
        m_anatomicalBody=QRectF(center-QPointF(width*.5,span*.5),QSizeF(width,span));
        // Explicit normalized body rectangle relative to rendered asset bounds.
        // Enables asymmetric 2D and non-skeletal models to exclude equipment.
        if(authored.contains("x") && authored.contains("y") &&
           authored.contains("width") && authored.contains("height")) {
            const QRectF body(frameBody.x()+frameBody.width()*authored["x"].toDouble(),
                              frameBody.y()+height*authored["y"].toDouble(),
                              frameBody.width()*authored["width"].toDouble(),
                              height*authored["height"].toDouble());
            if(body.isValid())m_anatomicalBody=body;
        }
    } else {
        m_anatomicalBody={};
    }
    // A separately captured body-only image can belong to a different
    // native window position during X11 movement. For regression tests,
    // capture the actual post-compensation pixels of this very draw target.
    if (property("captureBodyBeforeHud").toBool() && !intro && w>0 && h>0) {
        glBindFramebuffer(GL_FRAMEBUFFER,drawTarget);
        glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
        glPixelStorei(GL_PACK_ALIGNMENT,4);
        glPixelStorei(GL_PACK_ROW_LENGTH,0);
        QImage raw(w,h,QImage::Format_RGBA8888);
        if (!raw.isNull()) {
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,raw.bits());
            m_testBodyBeforeHud=raw.mirrored(false,true);
            m_testHudOrigin=mapToGlobal(QPoint());
        }
    }
    m_effectDrawBounds={};
    const auto statusKey = outsideFrozen ? QStringLiteral("freeze") :
                           !m_combatStatus.isEmpty() ? dsp::status::canonical(m_combatStatus) :
                           m_action == "sleep" ? QStringLiteral("sleep") : QString();
    const bool bareHit = m_takingDamage && !m_chargedTexture && !m_battleEffectClock.isValid() &&
                         m_actionTime < .45 && !m_impactClock.isValid();
    if (m_effects && !intro && !exorcising && frameBody.isValid() && (swallowed || bareHit)) {
        const QString key = swallowed ? "life drain" : "physical";
        const double phase = bareHit && !swallowed ? m_actionTime / .45 :
                             .36 + .18 * std::sin(m_clock.elapsed() * .012);
        QPainter effect(renderPaintDevice());
        dsp::nocturne::sample(effect,key,frameBody.center(),frameBody.size(),phase);
        m_effectDrawBounds=frameBody;
    }
    if (m_effects && !intro && !exorcising && !statusKey.isEmpty() && frameBody.isValid()) {
        QPainter effect(renderPaintDevice());
        const auto preview = property("previewTimeMs");
        dsp::status::paint(effect, frameBody, statusKey,
                           (preview.isValid() ? preview.toInt() : m_clock.elapsed()) / 1000.);
        m_effectDrawBounds = rect();
    }
    if (m_battleEffectClock.isValid() && !m_statusBurst.isEmpty()) {
        const auto elapsed = m_battleEffectClock.elapsed();
        if (elapsed >= dsp::status::duration(m_statusBurst)) {
            m_statusBurst.clear();
            m_battleEffectClock.invalidate();
        } else if (m_effects && !intro && frameBody.isValid()) {
            QPainter effect(renderPaintDevice());
            dsp::status::paint(effect, frameBody.translated(dsp::visualEffectOffset(m_visual)),
                               m_statusBurst, elapsed / 1000., true);
            m_effectDrawBounds = rect();
        }
    } else if (m_battleEffectClock.isValid() && m_attackEffect.frames) {
        const auto elapsed = m_battleEffectClock.elapsed();
        if (elapsed >= m_attackEffect.duration()) {
            m_attackEffect = {};
            m_battleEffectClock.invalidate();
        } else if (m_effects && !intro) {
            const auto body = m_anatomicalBody.intersected(QRectF(rect()));
            if (!body.isEmpty()) {
                const auto attackBounds = body.translated(dsp::visualEffectOffset(m_visual));
                m_effectDrawBounds = m_effectDrawBounds.united(attackBounds);
                QPainter effect(renderPaintDevice());
                dsp::nocturne::draw(effect, m_attackEffect, attackBounds.center(),
                                    attackBounds.size(), int(elapsed));
            }
        }
    } else if (m_battleEffectClock.isValid()) {
        constexpr int frameSize = 128, frameCount = 8, fps = 12;
        const auto frame = m_battleEffectClock.elapsed() * fps / 1000;
        if (frame < frameCount) {
            static const QImage atlas(":/vfx/smt_inspired_vfx_spritesheet.png");
            const QRect frameRect(int(frame) * frameSize, m_battleEffectRow * frameSize,
                                  frameSize, frameSize);
            auto body = m_anatomicalBody.intersected(QRectF(rect()));
            static const auto rowBounds = [](const QImage &sheet) {
                QList<QRect> bounds;
                for (int row = 0; row < sheet.height() / frameSize; ++row) {
                    int left = frameSize, right = -1, top = frameSize, bottom = -1;
                    for (int y = 0; y < frameSize; ++y)
                        for (int x = 0; x < sheet.width(); ++x)
                            if (qAlpha(sheet.pixel(x, row * frameSize + y)) > 8) {
                                const int localX = x % frameSize;
                                left = std::min(left, localX);
                                right = std::max(right, localX);
                                top = std::min(top, y);
                                bottom = std::max(bottom, y);
                            }
                    bounds.append(right < left ? QRect() :
                        QRect(left, top, right - left + 1, bottom - top + 1));
                }
                return bounds;
            }(atlas);
            const auto crop = rowBounds.value(m_battleEffectRow, QRect(0, 0, frameSize, frameSize));
            if (!crop.isEmpty() && !body.isEmpty()) {
                QPainter effect(renderPaintDevice());
                effect.setRenderHint(QPainter::SmoothPixmapTransform);
                // Fill the anatomical rectangle, not a square limited by
                // the narrowest dimension of a tall character.
                const QSizeF size=body.size();
                m_effectDrawBounds=QRectF(body.center()+dsp::visualEffectOffset(m_visual)-QPointF(size.width(),size.height())/2.,size);
                effect.drawImage(m_effectDrawBounds,atlas,crop.translated(frameRect.topLeft()));
            }
        } else {
            m_battleEffectClock.invalidate();
        }
    }
    const QPoint cursor = mapFromGlobal(QCursor::pos());
    bool pointerOver = true;
#ifdef Q_OS_WIN
    if (m_independentActive) pointerOver = independentPointerOver();
#endif
    const bool showName = dsp::idleHudName(m_action) && pointerOver && !intro && !exorcising && !m_menuBattle && !isDragging() &&
        battleReport.isEmpty() && !demonName.isEmpty() && acceptsVisualInput(cursor) && !m_hoverLabel.contains(cursor);
    const QRect previousLabel = m_hoverLabel;
    const QRect previousReport = m_reportRect;
    m_reportRect = {};
    m_hoverLabel = {};
    const bool firing = !intro && m_effects && m_clips.firing(activeClip(), visualClipTime());
    const bool stableDragonLabel = m_modelPath == "models/Minecraft/EnderDragon/ender_dragon.obj";
    // Imported GLBs use the anatomical head helper, not wings/weapons.
    // Legacy 3D models retain their configured interaction head anchor.
    // Sprites retain a fixed idle reference for non-idle labels.
    if(m_clips.usesImportedAnimations() && m_restHudHead)
        spriteHead=*m_restHudHead+QPointF(m_visualPadding,m_visualPadding);
    else if(m_hudHeadScreen) spriteHead=m_hudHeadScreen;
    else if(!m_spriteFrames.isEmpty()) {
        if(spriteHead && (!m_sampledHead || dsp::idleHudName(m_action))) m_sampledHead=spriteHead;
        if(m_sampledHead) spriteHead=m_sampledHead;
    }
    if (frameLift) {
        if(m_gripScreen) m_gripScreen->ry()-=frameLift;
        if (spriteHead) spriteHead->ry()-=frameLift;
        m_headAnchor.ry()-=frameLift;
        m_chestArea.translate(0,-frameLift);
        if (m_cacoMouth) m_cacoMouth->ry()-=frameLift;
        if (m_ghastMouth) m_ghastMouth->ry()-=frameLift;
    }
    const QString unlockNotice = activeUnlockNotice();
#ifdef Q_OS_WIN
    // Opaque text panels have exact bounds and can be copied directly onto
    // the same bottom-up body pixels already sampled for the collision pass.
    const bool hasEffect=m_effectDrawBounds.isValid() || m_impactClock.isValid();
    const bool compact=m_independentPaintDevice && readArea!=rect() && frameBody.isValid()
        && (!hasEffect || m_inBattle) && unlockNotice.isEmpty()
        && !firing && !showName && !m_levelText
        && battleReport.isEmpty() && m_combatStatus!="sleep" && m_action!="sleep";
    bool reference=false;
#ifdef DSP_TEST_NATIVE_TRANSFER
    reference=property("captureFullTransfer").toBool();
#endif
    QVarLengthArray<QRect,6> panels;
    if (compact && m_effectDrawBounds.isValid())
        panels.append(m_effectDrawBounds.toAlignedRect().adjusted(-2,-2,2,2));
    const auto transferBounds=[&]() {
        QRect content=readArea.translated(0,-frameLift);
        for (const QRect &panel:panels) content=content.united(panel);
        content=content.intersected(rect());
        if (!content.isValid()) return rect();
        constexpr int tile=64;
        return QRect(QPoint(content.left()/tile*tile,content.top()/tile*tile),
                     QPoint((content.right()/tile+1)*tile-1,(content.bottom()/tile+1)*tile-1))
            .intersected(rect());
    };
#endif
    if (!intro && (!unlockNotice.isEmpty() || !m_hpText.isEmpty() || m_impactClock.isValid() ||
                   m_moveClock.isValid() || m_team || firing || showName || m_levelText || !battleReport.isEmpty())) {
        PerformanceProbe::Sample hud(hudPainterProbe, "hudPainter", true);
        // Experimental raster HUD: retain the legacy path for A/B and fallback.
        const qreal hudDpr = devicePixelRatioF();
        const QSize hudSize(qRound(width() * hudDpr), qRound(height() * hudDpr));
        const bool rasterHud = (qEnvironmentVariableIntValue("DSP_RASTER_HUD") == 1
#ifdef Q_OS_LINUX
            || (m_linuxFrameActive && !qEnvironmentVariableIsSet("DSP_RASTER_HUD"))
#endif
            ) &&
            !hudSize.isEmpty() && (m_hudBlitter.isCreated() || m_hudBlitter.create());
        if (rasterHud) {
            if (m_hudImage.size() != hudSize)
                m_hudImage = QImage(hudSize, QImage::Format_RGBA8888_Premultiplied);
            m_hudImage.setDevicePixelRatio(hudDpr);
#ifdef Q_OS_WIN
            // The compact path only reads rectangles fully repainted below.
            if (!compact || hasEffect || reference)
#endif
                m_hudImage.fill(Qt::transparent);
        }
        QPainter painter;
        { PerformanceProbe::Sample begin(hudBeginProbe, "hudBegin", true);
          QPaintDevice *target = rasterHud ? static_cast<QPaintDevice *>(&m_hudImage)
                                            : renderPaintDevice();
          painter.begin(target);
          if (target != this) { painter.setFont(font()); painter.setWindow(rect()); } }
        {
        PerformanceProbe::Sample draw(hudDrawProbe, "hudDraw", true);
        if (firing) {
            const auto muzzles = m_clips.muzzles();
            for (auto it = muzzles.begin(); it != muzzles.end(); ++it) {
                const auto joint = m_boneIndices.find(it.key().toStdString());
                const auto xyz = it.value().toArray();
                if (joint == m_boneIndices.end() || xyz.size() != 3)
                    continue;
                const auto p = projection * view * model * m_boneMatrices[joint->second] *
                               glm::vec4(xyz[0].toDouble(), xyz[1].toDouble(), xyz[2].toDouble(), 1);
                if (p.w <= 0)
                    continue;
                const QPointF center((1 + p.x / p.w) * width() / 2, (1 - p.y / p.w) * height() / 2);
                const qreal radius = 10 * m_viewportScale;
                dsp::nocturne::sample(painter,"divine shot",center,QSizeF(radius*3,radius*3),.31);
            }
        }
        if (m_levelText && m_anatomicalBody.isValid()) {
            const QRect bounds = screen() ? rect().intersected(
                screen()->availableGeometry().translated(-mapToGlobal(QPoint()))) : rect();
            // Use the actual body bounds from this completed render pass.
            const QString text = QStringLiteral("LEVEL UP");
            const int scale = std::min({5, (bounds.width() - 10) / (4 * int(text.size()) - 1),
                                        (bounds.height() - 4) / 5});
            if (scale >= 1) {
                const int halfWidth = ((4 * int(text.size()) - 1) * scale + 1) / 2;
                const QPointF bodyCenter = m_anatomicalBody.center();
                const int x = std::clamp(qRound(bodyCenter.x()), bounds.left() + halfWidth,
                                         bounds.right() - halfWidth + 1);
                const int y = std::clamp(qRound(bodyCenter.y() - 2.5 * scale),
                                         bounds.top() + 2, bounds.bottom() - 5 * scale - 1);
                drawPixelText(painter, text, x, y, scale, QColor("#FFD700"), false);
            }
        }
        const int center = width() / 2;
        const auto *display = screen();
        const QRect visible = display ? display->availableGeometry().translated(-mapToGlobal(QPoint()))
                                      : rect();
        if (!m_hpText.isEmpty()) {
            const QPointF feet=m_sampledFeet.value_or(QPointF((width()-2*m_visualPadding)/2.,RestingBounds.bottom()*m_viewportScale))
                +QPointF(m_visualPadding,m_visualPadding);
            const double bottom=frameBody.isValid()?frameBody.bottom():feet.y()-frameLift;
            const int y=dsp::vitalsTextBelow(bottom);
            const int anchorX=qRound(m_hudFeetScreen ? m_hudFeetScreen->x() : m_anatomicalBody.isValid() ? m_anatomicalBody.center().x() : feet.x());
            // Both panels share one center. Keep their complete width inside
            // the drawable monitor area even when a long attack extends past an edge.
            const int cells=4*int(std::max(m_hpText.size(),m_spText.size()))-1;
            const QRect safe=visible.intersected(rect());
            const int textScale=std::max(1,std::min({2,(width()-8)/std::max(1,cells),(safe.width()-8)/std::max(1,cells)}));
            const int half=(cells*textScale+1)/2+4;
            const int lo=std::max(half,safe.left()+half);
            const int hi=std::min(width()-half,safe.right()-half+1);
            const int feetX=lo<=hi?std::clamp(anchorX,lo,hi):safe.center().x();
            const auto hpPanel=drawPixelText(painter,m_hpText,feetX,y,textScale,QColor("#51f777"),true);
            const auto spPanel=drawPixelText(painter,m_spText,feetX,y+16,textScale,QColor("#ca83ff"),true);
#ifdef Q_OS_WIN
            if (compact) { panels.append(hpPanel); panels.append(spPanel); }
#endif
            if (!hpPanel.isEmpty() && !spPanel.isEmpty())
                m_vitalsPanelBounds=hpPanel.united(spPanel);
        }
        const QPointF labelAnchor = stableDragonLabel
            ? QPointF(width() / 2., m_visualPadding + RestingBounds.top() * m_viewportScale)
            : m_hudHeadScreen ? *m_hudHeadScreen-QPointF(0,frameLift) : m_anatomicalBody.isValid() ? QPointF(m_anatomicalBody.center().x(),m_anatomicalBody.top()) : spriteHead.value_or(m_headAnchor);
        const int head = qRound(labelAnchor.y());
        const int headCenter = qRound(labelAnchor.x());
        const int top = std::max(5, visible.top() + 4);
        if (showName) {
            const QString name = demonName.toUpper();
            const int glyphWidth = 4 * int(name.size()) - 1;
            const int scale = std::clamp((width() - 8) / glyphWidth, 1, 2);
            const int labelWidth = glyphWidth * scale;
            const int nameCenter = headCenter;
            const int y=std::max(top,dsp::hudLaneY(head,dsp::HudLane::Name,top)+qRound(dsp::visualNumber(m_visual,"nameOffsetY",0,-500,500)));
            const int left = std::clamp(nameCenter - labelWidth / 2, 4, std::max(4, width() - labelWidth - 4));
            m_hoverLabel = QRect(left - 4, y - 2 - 2 * scale, labelWidth + 8, 9 * scale + 4);
            drawPixelText(painter, name, nameCenter, y, scale, Qt::white, true);
        }
        const int labelY=dsp::hudLaneY(head,dsp::HudLane::Team,top);
        if (!m_effects && (m_combatStatus == "sleep" || m_action == "sleep"))
            drawPixelText(painter,"Z Z Z Z",headCenter,std::max(top,labelY-16),2,QColor("#e3c6ff"),false);
        if (m_team && !isDragging() && acceptsVisualInput(cursor) && !previousLabel.contains(cursor)) {
            const int count = int(std::count_if(combatModifiers.begin(), combatModifiers.end(),
                                               [](int stage) { return stage != 0; }));
            if (count) {
                const int x = std::clamp(headCenter - count * 9, 4, width() - count * 18 - 4);
                const int y=dsp::hudLaneY(head,dsp::HudLane::Modifiers,top);
                m_hoverLabel = QRect(x, y, count * 18, 16);
#ifdef Q_OS_WIN
                if (compact) panels.append(m_hoverLabel);
#endif
                painter.fillRect(m_hoverLabel, Qt::black);
                const std::array<QColor, 3> colors{QColor("#ff5252"), QColor("#54ff77"), QColor("#559dff")};
                int column = 0;
                for (int stat = 0; stat < 3; ++stat) {
                    const int stage = combatModifiers[stat];
                    if (!stage)
                        continue;
                    const int cx = x + column++ * 18 + 9;
                    const int tip = stage > 0 ? y + 3 : y + 13;
                    const int base = stage > 0 ? y + 9 : y + 7;
                    painter.setPen(Qt::NoPen);
                    painter.setBrush(colors[stat]);
                    painter.drawPolygon(QPolygon{QPoint(cx, tip), QPoint(cx - 5, base), QPoint(cx + 5, base)});
                    painter.fillRect(cx - 1, stage > 0 ? y + 8 : y + 3, 3, 5, colors[stat]);
                }
            }
        }
        if (m_team) {
            [[maybe_unused]] const auto teamPanel=drawPixelText(painter, currentTurn ? (m_manualTurn ? QStringLiteral("ESCOLHA O GOLPE") : QStringLiteral("VEZ ATUAL")) :
                          (m_team == 1 ? QStringLiteral("TEAM 1") : QStringLiteral("TEAM 2")),
                          headCenter, labelY, 2, m_team == 1 ? QColor("#ff4747") : QColor("#5da9ff"), true);
#ifdef Q_OS_WIN
            if (compact) panels.append(teamPanel);
#endif
        }
        if (m_moveClock.isValid()) {
            [[maybe_unused]] const auto movePanel=drawPixelText(painter,m_moveName,headCenter,dsp::hudLaneY(head,dsp::HudLane::Move,top),2,Qt::white,true);
#ifdef Q_OS_WIN
            if (compact) panels.append(movePanel);
#endif
        }
        if (m_impactClock.isValid()) {
            const qint64 elapsed = m_impactClock.elapsed();
            painter.setOpacity(std::clamp((1000 - elapsed) / 240., 0., 1.));
            const int impactHead=frameBody.isValid()?std::min(head,int(std::floor(frameBody.top()))):head;
            const int extra=m_impactIndicator.isEmpty()?0:16;
            const int y=std::max(top,std::min(dsp::hudLaneY(impactHead,dsp::HudLane::Impact,top),impactHead-15-extra-4));
            if (!m_impactIndicator.isEmpty()) {
                const bool bonus = m_impactIndicator.startsWith("WEAK") || m_impactIndicator == "CRÍTICO";
                QFont font=painter.font();
                font.setStyleStrategy(QFont::PreferAntialias);
                font.setBold(true);font.setPixelSize(14);
                const int labelWidth=std::min(width(),QFontMetrics(font).horizontalAdvance(m_impactIndicator)+12);
                const int labelHeight=QFontMetrics(font).height()+6;
                const int left=std::clamp(headCenter-labelWidth/2,0,std::max(0,width()-labelWidth));
                const QRect label(left,std::clamp(y-2,0,std::max(0,height()-labelHeight)),labelWidth,labelHeight);
                const qreal dpr=devicePixelRatioF();
                QImage panel(QSize(int(std::ceil(labelWidth*dpr)),int(std::ceil(labelHeight*dpr))),QImage::Format_RGB32);
                panel.setDevicePixelRatio(dpr);panel.fill(Qt::black);
                {QPainter text(&panel);text.setFont(font);text.setRenderHint(QPainter::TextAntialiasing,true);
                 text.setPen(bonus?QColor("#ffd36b"):QColor("#b6e7ff"));
                 text.drawText(QRect(0,0,labelWidth,labelHeight),Qt::AlignCenter,m_impactIndicator);}
                painter.drawImage(label,panel);
#ifdef Q_OS_WIN
                if (compact) panels.append(label);
#endif
            }
            if (!m_impactText.isEmpty()) {
                [[maybe_unused]] const auto damage=drawPixelText(painter, m_impactText, headCenter,
                              y + (m_impactIndicator.isEmpty() ? 0 : 16), 3, m_impactColor, false);
#ifdef Q_OS_WIN
                if (compact) panels.append(damage);
#endif
            }
        }
        if (!battleReport.isEmpty()) {
            const QRect area = rect().intersected(visible).adjusted(4, 4, -4, -4);
            if (!area.isEmpty()) {
                const auto lines = battleReport.split('\n');
                QFont font = painter.font();
            font.setStyleStrategy(QFont::NoAntialias);
                int textWidth = 0;
                int lineHeight = 0;
                for (int size = 15; size > 0; --size) {
                    font.setPixelSize(size);
                    const QFontMetrics metrics(font);
                    textWidth = 0;
                    for (const auto &line : lines)
                        textWidth = std::max(textWidth, metrics.horizontalAdvance(line));
                    lineHeight = metrics.height() + 2;
                    if (textWidth + 16 <= area.width() && lineHeight * lines.size() + 12 <= area.height())
                        break;
                }
                const int panelWidth = std::min(area.width(), textWidth + 16);
                const int panelHeight = std::min(area.height(), int(lineHeight * lines.size()) + 12);
                const int x = std::clamp(headCenter - panelWidth / 2, area.left(), area.right() - panelWidth + 1);
                const int y = std::clamp(head - panelHeight - 8, area.top(), area.bottom() - panelHeight + 1);
                m_reportRect = QRect(x, y, panelWidth, panelHeight);
                // Rasterize every glyph before compositing the panel into OpenGL.
                const qreal dpr = devicePixelRatioF();
                QImage panel(QSize(int(std::ceil(panelWidth * dpr)), int(std::ceil(panelHeight * dpr))),
                             QImage::Format_RGB32);
                panel.setDevicePixelRatio(dpr);
                panel.fill(Qt::black);
                {
                    QPainter report(&panel);
                    report.setRenderHint(QPainter::TextAntialiasing, false);
                    report.setFont(font);
                    report.setPen(Qt::white);
                    for (int row = 0; row < lines.size(); ++row)
                        report.drawText(QRect(8, 6 + row * lineHeight, panelWidth - 16, lineHeight),
                                        Qt::AlignLeft | Qt::AlignVCenter, lines[row]);
                }
                painter.setOpacity(1);
                painter.drawImage(m_reportRect, panel);
            }
        }
        // Draw the notification last, above move names, damage and other HUD.
        if (!unlockNotice.isEmpty()) {
            const QRect area = rect().intersected(visible).adjusted(4,4,-4,-4);
            if (area.width() >= 32 && area.height() >= 24) {
                QFont font = QApplication::font();
                font.setBold(true);
                font.setStyleStrategy(QFont::PreferAntialias);
                // Measure and paint with EXACTLY the same width. Shrinking to
                // the measured glyph width can introduce an additional line.
                const int panelWidth=std::min(420,area.width());
                QRect measured;
                constexpr int flags = Qt::AlignCenter | Qt::TextWordWrap;
                bool fits=false;
                for (int px=16;px>=1;--px) {
                    font.setPixelSize(px);
                    const QFontMetrics metrics(font);
                    bool wordsFit=true;
                    for (const auto &word : unlockNotice.split(' ', Qt::SkipEmptyParts))
                        if (metrics.horizontalAdvance(word)>panelWidth-16) wordsFit=false;
                    measured=metrics.boundingRect(QRect(0,0,panelWidth-16,area.height()),flags,unlockNotice);
                    if (wordsFit && measured.height()+16<=area.height()) { fits=true; break; }
                }
                const int panelHeight=measured.height()+16;
                if (fits) {
                    const int x=std::clamp(headCenter-panelWidth/2,area.left(),area.right()-panelWidth+1);
                    const int y=std::clamp(head-panelHeight-12,area.top(),area.bottom()-panelHeight+1);
                    const QRect box(x,y,panelWidth,panelHeight);
                    const qreal dpr=devicePixelRatioF();
                    QImage panel(QSize(int(std::ceil(panelWidth*dpr)),int(std::ceil(panelHeight*dpr))),QImage::Format_RGB32);
                    panel.setDevicePixelRatio(dpr);
                    panel.fill(QColor(18,15,26));
                    { QPainter notice(&panel);
                      notice.setRenderHint(QPainter::TextAntialiasing,true);
                      notice.setFont(font);
                      notice.setPen(QColor("#ffdf71"));
                      notice.drawText(QRect(8,8,panelWidth-16,panelHeight-16),flags,unlockNotice); }
                    painter.save();
                    painter.setOpacity(1.);
                    painter.drawImage(box,panel);
                    painter.restore();
                } else {
                    // Never draw a silently truncated notification. Reserve
                    // room for a full panel on the next frame.
                    expandCanvasIfNeeded(QRectF(0.,0.,width(),height()+panelHeight-area.height()+16.));
                }
            }
        }
        }
        { PerformanceProbe::Sample end(hudEndProbe, "hudEnd", true);
          painter.end(); }
#ifdef Q_OS_WIN
        if (compact && !hasEffect && rasterHud) {
            const QRect target=transferBounds();
            const auto stride=std::size_t(target.width())*4;
            m_shapePixels.resize(stride*target.height());
            std::fill(m_shapePixels.begin(),m_shapePixels.end(),0);
            const auto copy=[&](QRect area,auto row) {
                area=area.intersected(target);
                for(int y=area.top();y<=area.bottom();++y) {
                    auto *dst=m_shapePixels.data()+(target.bottom()-y)*stride+4*(area.left()-target.left());
                    std::memcpy(dst,row(y)+4*area.left(),std::size_t(area.width())*4);
                }
            };
            const auto *body=auxiliaryReadPixels().constData();
            copy(readArea.translated(0,-frameLift),[&](int y) {
                return body+qsizetype(h-1-y-sourceLift)*w*4;
            });
            for(const auto &panel:panels)
                copy(panel,[&](int y){return m_hudImage.constScanLine(y);});
            m_independentPixelsReady=true;
        }
        // In the parity test also render the original full GPU reference.
        const bool uploadHud=rasterHud && (!compact || hasEffect || reference);
#else
        const bool uploadHud=rasterHud;
#endif
        if (uploadHud) {
            PerformanceProbe::Sample composite(hudCompositeProbe, "hudComposite", true);
            glBindFramebuffer(GL_FRAMEBUFFER,GLuint(drawTarget));
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
            glPixelStorei(GL_UNPACK_ALIGNMENT,4);
            glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
            glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
            glPixelStorei(GL_UNPACK_SKIP_ROWS,0);
            if (!m_hudTexture) glGenTextures(1, &m_hudTexture);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, m_hudTexture);
            if (m_hudUploaded != m_hudImage) {
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                if (m_hudUploaded.size() != hudSize)
                    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, hudSize.width(), hudSize.height(),
                                 0, GL_RGBA, GL_UNSIGNED_BYTE, m_hudImage.constBits());
                else
                    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, hudSize.width(), hudSize.height(),
                                    GL_RGBA, GL_UNSIGNED_BYTE, m_hudImage.constBits());
                // Swap the two raster buffers: the next fill reuses unique storage
                // rather than detaching a shared QImage on every changed frame.
                m_hudUploaded.swap(m_hudImage);
            }
            // Composite the full current framebuffer, independent of any
            // scissor or stencil state left by a previous painter pass.
            glViewport(0,0,hudSize.width(),hudSize.height());
            glDisable(GL_SCISSOR_TEST);
            glDisable(GL_STENCIL_TEST);
            glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
            glDisable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            m_hudBlitter.bind();
            const QRect viewport(QPoint(0, 0), hudSize);
            m_hudBlitter.blit(m_hudTexture,
                QOpenGLTextureBlitter::targetTransform(QRectF(viewport), viewport),
                QOpenGLTextureBlitter::OriginTopLeft);
            m_hudBlitter.release();
            glBindTexture(GL_TEXTURE_2D, 0);
        }
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        setStraightAlphaBlend();
    }
#ifdef Q_OS_WIN
    if (m_independentPaintDevice) {
        m_independentReadRect=QRect(0,0,w,h);
        if (compact) m_independentReadRect=transferBounds();
    }
#endif
    glBindFramebuffer(GL_FRAMEBUFFER,GLuint(drawTarget));
    if (property("_dspSharedProducer").toBool()) syncVisibleShape();
    else if (m_shapeDirty || !m_staticModel || intro || m_impactClock.isValid() || previousLabel != m_hoverLabel ||
        previousReport != m_reportRect || interactionScale != 1.F)
        if (dsp::synchronousAlpha(!m_spriteFrames.isEmpty(),m_clips.usesImportedAnimations(),intro||exorcising,!m_staticModel) || m_shapeDirty || !m_shapeRefresh.isValid() || m_shapeRefresh.elapsed() >= 32)
            syncVisibleShape();
}

void OverlayWidget::paintEffectText(QPainter &painter, const QString &text, const QRect &area,
                                    const QColor &color) {
    const int scale = std::min({5, (area.width() - 10) / (4 * int(text.size()) - 1),
                               (area.height() - 4) / 5});
    if (scale >= 1)
        drawPixelText(painter, text, area.center().x(), area.center().y() - 5 * scale / 2,
                      scale, color, false);
}

bool OverlayWidget::loadShaders() {
    m_program = std::make_unique<QOpenGLShaderProgram>();
    QByteArray skinningShader(VertexShader);
    skinningShader.replace("MAX_BONES", QByteArray::number(MaxBones));
    if (!m_program->addShaderFromSourceCode(QOpenGLShader::Vertex, skinningShader) ||
        !m_program->addShaderFromSourceCode(QOpenGLShader::Fragment, FragmentShader) ||
        !m_program->link()) {
        qCritical().noquote() << "Shader error:" << m_program->log();
        return false;
    }
    static_assert(sizeof(glm::mat4) == 16 * sizeof(float));
    const auto block = glGetUniformBlockIndex(m_program->programId(), "Skinning");
    if (block == GL_INVALID_INDEX)
        return false;
    m_projectionUniform = m_program->uniformLocation("uProjection");
    m_viewUniform = m_program->uniformLocation("uView");
    m_modelUniform = m_program->uniformLocation("uModel");
    glUniformBlockBinding(m_program->programId(), block, 0);
    glGenBuffers(1, &m_boneBuffer);
    glBindBuffer(GL_UNIFORM_BUFFER, m_boneBuffer);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(m_boneMatrices), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
    return true;
}

void OverlayWidget::destroyGlResources() {
    m_vitalsLiftFbo.reset();
    m_hudBlitter.destroy();
    glDeleteTextures(1, &m_hudTexture);
    m_hudTexture = 0;
    m_hudUploaded = QImage();
    m_hudImage = QImage();
    for (const Mesh &mesh : m_meshes) {
        glDeleteVertexArrays(1, &mesh.vao);
        glDeleteBuffers(1, &mesh.vbo);
        glDeleteBuffers(1, &mesh.ebo);
    }
    // Several meshes may reference the same material texture. Free each
    // distinct cached allocation exactly once, including partial model loads.
    for (const auto &[material, texture] : m_materialTextures)
        glDeleteTextures(1, &texture.first);
    m_materialTextures.clear();
    m_texturePolicies.clear();
    glDeleteTextures(1, &m_chargedTexture);
    m_chargedTexture = 0;
    glDeleteTextures(1, &m_ghastShootingTexture);
    m_ghastShootingTexture = 0;
    m_meshes.clear();
    glDeleteBuffers(1, &m_boneBuffer);
    m_boneBuffer = 0;
    m_program.reset();
}
