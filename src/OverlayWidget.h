#include <QPointer>
#pragma once
#include "MaterialRenderPolicy.h"
#include "AttackEffect.h"
#include "PerformanceProbe.h"
#include <QTimer>

#include <QMap>
#include <QJsonObject>

#include "AnimationLibrary.h"
#include "SpriteAction.h"
#include "VisualSettings.h"
#include "AnimationCanvas.h"
#include "UnlockNotice.h"
#include "BattleStrike.h"
#include <QStringList>
#include <QColor>
#include <QElapsedTimer>
#include <QImage>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLWidget>
#include <QOpenGLTextureBlitter>
#include <QPoint>
#include <QRegion>
#include <functional>

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <glm/mat4x4.hpp>

struct aiNode;
struct aiScene;
namespace Assimp {
class Importer;
}

class QOpenGLShaderProgram;
class QMouseEvent;
class QContextMenuEvent;
class QResizeEvent;
class QShowEvent;
class QScreen;
class QPaintDevice;
class QOpenGLFramebufferObject;
class QOpenGLPaintDevice;
#ifdef Q_OS_WIN
class QOffscreenSurface;
namespace dsp { class WindowsLayeredSurface; }
#endif

class OverlayWidget final : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
  public:
    explicit OverlayWidget(QWidget *parent = nullptr);
    ~OverlayWidget() override;
#ifdef Q_OS_WIN
    bool independentPresentationActive() const { return m_independentActive; }
    quint64 independentFramesPresented() const { return m_independentFrames; }
    quint64 independentPboFramesConsumed() const { return m_independentPboConsumed; }
    QImage grabFramebuffer();
    void raise();
    quintptr independentWindowId() const;
#endif
    static void paintEffectText(QPainter &painter, const QString &text, const QRect &area, const QColor &color);
    QString gearTexture;
    void setUnlockNotice(const QString &text) {
        // Repeated simulation updates cannot extend the same notification.
        if (text == m_unlockNotice) return;
        m_unlockNotice = text;
        m_unlockNoticeClock.invalidate();
        if (!text.isEmpty()) {
            m_unlockNoticeClock.start();
            QTimer::singleShot(int(dsp::UnlockNoticeDurationMs), this, [this] {
                updateInputMask(); update();
            });
        }
        updateInputMask(); update();
    }
    QString activeUnlockNotice() const {
        return m_unlockNoticeClock.isValid() && dsp::unlockNoticeVisible(m_unlockNoticeClock.elapsed())
            ? m_unlockNotice : QString{};
    }
    void setLevelEffect(float shade, bool text, bool blocked) {
        m_levelShade = shade;
        m_levelText = text;
        m_levelBlocked = blocked;
        update();
    }
    static QRect spawnBounds(float scale);
    static QPoint constrainPosition(QPoint position, const QScreen *screen = nullptr,
                                    float viewportScale = 1);
    void setCombatStatus(const QString &status);
    void setAnimation(const QString &name, double time) {
        m_takingDamage = (name == "hurt" || name == "critical_hurt") && !heldHurt;
        if (m_posePaused && name != "exorcise" && !heldHurt && !m_heldPose)
            return;
        m_heldPose = heldHurt;
        const bool changed = m_action != name;
        m_action = name;
        m_actionTime = time;
        if (changed) {
            refreshRenderInterval();
            updateInputMask();
        }
    }
    int scheduledRenderIntervalMs() const { return m_renderTimer->interval(); }
    void setWanderPose(QPointF velocity, bool floating, bool enabled, bool individual) {
        m_wanderVelocity = velocity;
        m_wanderFloat = floating;
        m_wanderEnabled = enabled;
        m_wanderIndividual = individual;
        if (std::abs(velocity.x()) > 1.)
            m_wanderRight = velocity.x() > 0.;
    }
    void setBattleFacing(bool faceRight, bool engaged) {
        const float yaw = faceRight ? DefaultYaw : -DefaultYaw;
        const bool changed = m_inBattle != engaged || m_facingYaw != yaw;
        m_facingYaw = yaw;
        m_inBattle = engaged;
        if (changed) { updateInputMask(); update(); }
    }
    float renderedFacingYawForTest() const { return m_renderedFacingYaw; }
    void setInteractionMode(const QString &mode) {
        m_mode = mode;
    }
    void setModelPath(const QString &path, bool staticModel = false, float pitch = 0,
                      float yaw = 0, const QString &clipPath = {}, float renderSize = 0,
                      float viewportScale = 1, const QJsonObject &animationClips = {}, float size = 1, int targetHeightPx = 0,
                      double desktopScale = 1.) {
        if (m_modelPath != path) { m_sampledFeet.reset(); m_restHudHead.reset(); m_restHudCanvas={}; m_rawVitalsFoot=-1; m_groundFoot.reset(); m_presentedY.reset(); m_sharedHudFloor={}; }
        m_modelPath = path;
        m_clipPath = clipPath;
        m_animationClips = animationClips;
        if (m_characterSize != size) { m_groundFoot.reset(); m_presentedY.reset(); m_sharedHudFloor={}; }
        m_characterSize = std::clamp(size,.25F,3.F);
        m_targetHeightPx=targetHeightPx;
        m_desktopScale=std::clamp(desktopScale,.8,1.2);
        m_heightZoom=1.;
        m_effectiveReferenceHeight=0.;
        m_heightCalibrated=false;
        m_renderSize = renderSize;
        m_staticModel = staticModel && animationClips.isEmpty();
        m_modelPitch = pitch;
        m_modelYaw = yaw;
        setViewportScale(viewportScale);
        refreshRenderInterval();
    }
    QRectF anatomicalBoundsForTest() const { return m_anatomicalBody; }
    QRegion itemCollisionRegion() const { return m_itemBodyRegion; }
    QRect logicalAnatomicalBounds() const { return m_anatomicalBody.toAlignedRect().translated(-canvasOriginOffset()); }
    std::optional<QPointF> logicalGrip() const { return m_gripScreen ? std::optional<QPointF>(*m_gripScreen-QPointF(canvasOriginOffset())) : std::nullopt; }
    bool carryMotionOwned=false;
    QPointer<OverlayWidget> carriedBy;
    const QImage &carryRearFrame() const { return m_carryRearFrame; }
    const QImage &carryFrontFrame() const { return m_carryFrontFrame; }
    static QPoint completedFrameOrigin(QPoint logical,QPoint frameCanvasOffset) { return logical-frameCanvasOffset; }
    QPoint sharedRawFrameOrigin() const { return m_desktopPosition ? completedFrameOrigin(*m_desktopPosition,m_sharedFrameCanvasOffset) : m_sharedFrameOrigin; }
    const QScreen *sharedHudDisplay(QPoint origin, QRect panel) const;
    bool stableSharedHudFloor() const;
    QPoint capSharedOrigin(QPoint origin, QRect panel) const;
    QPoint sharedFrameOrigin() const { return capSharedOrigin(sharedRawFrameOrigin(),m_sharedFrameVitalsPanel); }
    QPoint sharedFrameLogicalOrigin() const { return sharedRawFrameOrigin()+m_sharedFrameCanvasOffset; }
    QRect sharedFrameVitalsPanel() const { return m_sharedFrameVitalsPanel; }
    const QImage &sharedCompletedFrame() const { return m_sharedCompletedFrame; }
    static float actionFacingYaw(float wanderingYaw, float battleYaw, bool battle) { return battle ? battleYaw : wanderingYaw; }
    QRegion visualShape() const { return m_visibleShape.isEmpty() ? mask() : m_visibleShape; }
    void setVisualSettings(const QJsonObject &visual);
    QPoint canvasOriginOffset() const { const int pad = m_targetHeightPx==0 && m_characterSize==1.F && m_animationClips.isEmpty() && !m_animationPadding ? dsp::animationCanvasPadding(m_visual) : m_visualPadding; return QPoint(pad,pad); }
    QRect logicalVisualBounds() const {
        // Presentation alpha includes HP/SP, labels and effects. Using it for
        // landing feeds the HUD position back into the next simulation tick.
        if (m_introFinished && m_action != "exorcise" && m_inputBody.isValid())
            return m_inputBody.toAlignedRect().translated(-canvasOriginOffset());
        return visualShape().boundingRect().translated(-canvasOriginOffset());
    }
    // Stable model-local floor reference, excluding HUD and transient effects.
    QRectF summonGroundBounds() const { return summonGroundRect(); }
    int sharedSummonEffectTime() const {
        if (!m_effects || m_introFinished || m_action == "exorcise" || !m_clock.isValid()) return -1;
        const auto preview = property("previewTimeMs");
        const auto ms = preview.isValid() ? preview.toInt() : int(m_clock.elapsed());
        return ms >= 0 && ms < 1600 ? ms : -1;
    }
    int sharedBoltEffectTime() const {
        return m_effects && m_sharedBoltStrikes && m_battlePresentationClock.isValid() &&
            m_battlePresentationClock.elapsed() < 360 + 150 * (m_sharedBoltStrikes - 1)
            ? int(m_battlePresentationClock.elapsed()) : -1;
    }
    int sharedBoltStrikes() const { return m_sharedBoltStrikes; }
    int sharedBoltFlashOpacity() const {
        return dsp::battleBoltFlashOpacity(sharedBoltEffectTime(), m_sharedBoltStrikes);
    }
    QRectF battleEffectBoundsForTest() const { return m_effectDrawBounds; }
    std::optional<QPointF> anatomicalFeetForTest() const { return m_hudFeetScreen; }
    int logicalVitalsFoot(bool manualPlacement=false) const {
        // Physical ground does not depend on facing, individual animation
        // frames, framebuffer recreation or transparent canvas padding.
        return m_groundFoot ? std::max(0,*m_groundFoot-(manualPlacement?m_groundMotionReserve:0)) : -1;
    }
    // Read-only diagnostics used by the roster regression.
    bool targetHeightReady() const { return m_targetHeightPx==0 || m_heightCalibrated; }
    double referenceHeightScale() const {
        return m_spriteFrames.isEmpty() ? m_heightZoom : m_spriteScale;
    }
    double effectiveReferenceHeight() const { return m_effectiveReferenceHeight; }
    // Test-only pixel capture, taken from the same completed body pass
    // that will receive the HUD, after any compositor compensation.
    const QImage &bodyBeforeHudForTest() const { return m_testBodyBeforeHud; }
    QPoint hudFrameOriginForTest() const { return m_testHudOrigin; }
    void setDesktopPosition(QPoint logical);
    void resetDesktopPosition(QPoint logical);
    int presentedLogicalY() const {
        return m_renderedLogicalY.value_or(mapToGlobal(canvasOriginOffset()).y()-m_appliedVitalsLift);
    }
    void setSpriteDefinitions(const QJsonObject &actions, const QJsonObject &moves) {
        m_customSpriteActions = actions; m_customMoveAnimations = moves;
    }
    void setVitals(int hp, int maxHp, int sp, int maxSp);
    void clearVitals();
    QRect vitalsPanelBounds() const { return m_vitalsPanelBounds; }
    void showBattleEffect(const QString &effect, const QString &skill = {});
    bool battleEffectInProgress() const {
        return m_battlePresentationClock.isValid() &&
            m_battlePresentationClock.elapsed() < m_battlePresentationDuration;
    }
    void showImpact(int damage, bool missed, const QString &indicator = {});
    void showMoveName(const QString &name);
    void setTeam(int team);
    void setBattleMenu(QString tactic, bool inBattle, bool manual) {
        m_tactic = std::move(tactic);
        m_menuBattle = inBattle;
        m_manualTurn = manual;
    }
    bool currentTurn = false;
    float interactionScale = 1.F;
    void setInteractionScale(float value) {
        interactionScale = value;
        updateInputMask();
        update();
    }
    std::array<int, 3> combatModifiers{};
    QString demonName;
    QString battleReport;
    bool creeperFlash = false;
    bool chargedCreeper = false;
    bool swallowed = false;
    bool endermanHolding = false, heldHurt = false, m_heldPose = false;
    bool gripping = false, ghastMouthOpen = false;
    bool shotPoseLocked = false;
    std::optional<QPoint> ghastMouth() const { return m_ghastMouth; }
    std::optional<QPoint> cacoMouth() const { return m_cacoMouth; }
    bool facesRight() const { return m_wanderRight; }
    QImage currentSprite;
    qreal outsideTilt = 0.;
    qreal outsideLift = 0.;
    bool outsideFrozen = false;
    float creeperScale = 1.F;
    void setAssignedTeam(int team) { m_assignedTeam = team; }
    void setInteractionAnchors(const QJsonObject &anchors);
    void setEffects(bool effects) {
        m_effects = effects;
    }
    bool isDragging() const {
        return m_dragging;
    }
    bool summonFinished() const { return m_introFinished; }
    bool rendererReady() const {
        return m_ready;
    }
    std::function<void(const QString &)> onAction;
    std::function<void()> onClick, onDoubleClick, onDragStart, onDragEnd;
    std::function<void(QPoint)> onMoved, onSummonPositionCalibrated;
    std::function<QString(const QString &)> onCommand;

  protected:
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;
    bool event(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

  private:
    // OpenGL 3.3 guarantees a 16 KiB uniform block (256 mat4 entries).
    static constexpr int MaxBones = 256;

    struct Vertex {
        glm::vec3 position{};
        glm::vec3 normal{};
        glm::vec2 texCoord{};
        std::array<int, 4> boneIds{0, 0, 0, 0};
        glm::vec4 weights{0.0F, 0.0F, 0.0F, 0.0F};
    };

    struct Mesh {
        unsigned int vao = 0;
        unsigned int vbo = 0;
        unsigned int ebo = 0;
        unsigned int texture = 0;
        bool translucentOverlay = false;
        bool cullBackFaces = false;
        int indexCount = 0;
        int carryPart=0; // -1 left arm, 1 right arm, 2 head
    };

    struct RigSegment {
        QString name;
        glm::vec3 start, end;
        int index;
    };
    struct Bone {
        glm::mat4 offset{1.0F};
    };

    bool loadModel();
    bool loadShaders();
    bool createMesh(unsigned int meshIndex, const aiNode *owner);
    void weightRigVertex(Vertex &vertex, int rigidJoint) const;
    unsigned int loadTextureForMaterial(unsigned int materialIndex, bool &translucentOverlay, const QString &overrideImage = {});
    QString assetPath() const;
    QString resolveTexturePath(const QString &importedPath) const;

    void updatePose(float seconds);
    void updateInputMask() { m_shapeDirty = true; }
    void syncVisibleShape();
    QRegion qtPresentationMask(QRegion visible) const;
#ifdef Q_OS_LINUX
    void queueLinuxShapeCommit();
    void commitLinuxShape();
    bool m_nativeShapeCommitQueued = false;
    QSize m_nativeShapeSamplePixels;
    qreal m_nativeShapeSampleDpr = 1.;
#endif
    void renderIsolatedLinuxFrame();
    bool m_linuxFrameActive = false;
    bool m_linuxShapeSamplePending = false;
    std::unique_ptr<QOpenGLFramebufferObject> m_linuxFrameFbo;
    std::unique_ptr<QOpenGLPaintDevice> m_linuxFrameDevice;
    void renderFrame();
    bool prepareTargetHeight(GLuint drawTarget, QSize framePixels);
    void resetAsyncMaskReadback();
    void setViewportScale(float scale);
    bool acceptsVisualInput(QPoint point) const;
    QRegion m_visibleShape;
    QImage m_sharedCompletedFrame;
    QImage m_carryRearFrame,m_carryFrontFrame;
    int m_carryPass=0,m_nearArm=1;
    std::unique_ptr<QOpenGLFramebufferObject> m_carryFbo;
    QPoint m_sharedFrameOrigin, m_sharedFrameCanvasOffset;
    QRect m_sharedFrameVitalsPanel;
    mutable dsp::StableHudFloor m_sharedHudFloor;
    QRectF m_anatomicalBody;
    QRegion m_itemBodyRegion;
    QRectF m_effectDrawBounds;
    std::vector<glm::vec3> m_gripWorld;
    std::optional<QPointF> m_gripScreen;
    QRectF m_inputBody;
    // Raw (unshifted) silhouette for movement; presentation may lift the frame.
    int m_rawVitalsFoot = -1;
    std::optional<int> m_groundFoot, m_presentedY, m_lastLayoutY;
    int m_groundMotionReserve=0;
    std::optional<QPoint> m_desktopPosition, m_lastRequestedWindowPos;
    QRect m_lastLayoutArea;
    int m_appliedVitalsLift = 0;
    std::optional<int> m_renderedLogicalY;
    QImage m_testBodyBeforeHud;
    QPoint m_testHudOrigin;
    std::unique_ptr<QOpenGLFramebufferObject> m_vitalsLiftFbo;
    int m_visualPadding = 0, m_animationPadding = 0;
    void prepareImportedCanvas();
    void expandCanvasIfNeeded(const QRectF &projected);
    bool m_canvasResizeQueued = false;
    void projectHudAnchors(const glm::mat4 &camera);
    QRectF projectedSkinBounds(const glm::mat4 &camera, bool *complete=nullptr) const;
    std::array<dsp::SkinBounds, MaxBones> m_skinBounds;
    QString m_hudHeadJoint;
    QStringList m_hudFootJoints;
    std::optional<glm::vec3> m_hudHeadWorld;
    std::vector<glm::vec3> m_hudFeetWorld;
    std::optional<QPointF> m_hudHeadScreen, m_hudFeetScreen, m_sampledFeet, m_restHudHead;
    QSize m_restHudCanvas;
    int m_restHudFacing = 0;
    int m_hudFacing = 1;
    bool m_hudFacingSettled = true;
    QElapsedTimer m_feetSampleClock;
    double proceduralTime() const { return dsp::visualMotionTime(m_visual, m_action, m_actionTime); }
    double visualClipTime() const { return m_actionTime * dsp::visualPlaybackRate(m_visual, activeClip()); }
    std::optional<QPointF> renderSpritePass(QColor tint, const QJsonObject &visualAction,
        bool intro, bool minecraftDeath, bool exorcising, float motionSeconds,
        float introDuration, float reveal, float verticalScale, float bob, float roll, float deathAngle);
    void renderOverlayPass(bool intro, bool exorcising, std::optional<QPointF> spriteHead,
        const glm::mat4 &projection, const glm::mat4 &view, const glm::mat4 &model, GLuint drawTarget);
    void renderModelPass(const glm::mat4 &projection, const glm::mat4 &view,
                         const glm::mat4 &wanderModel, const QColor &tint,
                         bool minecraftDeath, bool exorcising, bool intro,
                         float reveal, float poseSeconds);
    void projectInteraction(const glm::mat4 &camera, const glm::mat4 &model, float yaw);
    struct InteractionAnchor { QPointF chest, head; };
    QRectF summonGroundRect() const;
    std::optional<QPointF> m_summonAnchor;
    double m_referenceBodyWidth = 0.;
    void evaluateNode(const aiNode *node, const glm::mat4 &parentTransform);
    glm::mat4 proceduralOffset(const std::string &nodeName) const;
    int boneIndex(const std::string &name);
    int importedBoneIndex(const std::string &name, const glm::mat4 &offset);
    void destroyGlResources();
    void renderTick();
    void refreshRenderInterval();
    QPaintDevice *renderPaintDevice();
    void setStraightAlphaBlend();
#ifdef Q_OS_WIN
    bool renderIndependentFrame();
    bool independentPointerOver() const;
    void disableIndependentPresentation(const char *reason);
    void releaseIndependentGl();
    void resetIndependentReadback();
    bool readIndependentPixels(QSize pixels);
    bool m_independentPboEnabled = false, m_independentPboReset = false;
    GLuint m_independentPbo = 0;
    GLsync m_independentFence = nullptr;
    // Physical pixels, top-left origin in the unchanged Qt canvas.
    QRect m_independentReadRect, m_independentPboRect, m_independentPresentedRect;
    bool m_independentPixelsReady = false;
    QRectF m_independentPendingBody;
    quint64 m_independentPboConsumed = 0;
    PerformanceProbe independentPboConsumeProbe, independentPboSyncProbe;
    bool m_independentRequested = false, m_independentActive = false;
    quint64 m_independentFrames = 0;
    QPaintDevice *m_independentPaintDevice = nullptr;
    std::unique_ptr<QOffscreenSurface> m_independentOffscreen;
    std::unique_ptr<QOpenGLFramebufferObject> m_independentFbo;
    std::unique_ptr<QOpenGLPaintDevice> m_independentDevice;
    std::unique_ptr<dsp::WindowsLayeredSurface> m_independentSurface;
    PerformanceProbe independentReadProbe, independentPresentProbe;
    PerformanceProbe independentFrameProbe, independentContextProbe, independentSetupProbe;
    PerformanceProbe independentReleaseProbe, independentShapeProbe;
#endif

    std::unique_ptr<Assimp::Importer> m_importer;
    const aiScene *m_scene = nullptr;
    std::unique_ptr<QOpenGLShaderProgram> m_program;
    std::vector<Mesh> m_meshes;
    // One GPU texture per imported material (not per mesh using that material).
    std::unordered_map<unsigned int, std::pair<unsigned int, bool>> m_materialTextures;
    std::unordered_map<unsigned int, dsp::MaterialRenderPolicy> m_texturePolicies;
    std::vector<Bone> m_bones;
    std::unordered_map<std::string, int> m_boneIndices;
    std::unordered_map<std::string, std::vector<int>> m_importedBoneIndices;
    std::array<glm::mat4, MaxBones> m_boneMatrices{};
    unsigned int m_boneBuffer = 0;
    bool m_importedDepthReported = false;
    QOpenGLTextureBlitter m_hudBlitter;
    unsigned int m_hudTexture = 0;
    QImage m_hudImage, m_hudUploaded;
    PerformanceProbe hudCompositeProbe;
    unsigned int m_chargedTexture = 0;
    unsigned int m_ghastShootingTexture = 0;
    glm::mat4 m_globalInverse{1.0F};
    QString m_clipPath;
    QJsonObject m_animationClips;
    float m_renderSize = 0, m_viewportScale = 1, m_characterSize = 1;
    bool m_staticModel = false;
    QString m_combatStatus;
    float m_levelShade = 0;
    bool m_levelText = false, m_levelBlocked = false;
    bool m_posePaused = false, m_takingDamage = false;
    qint64 m_pauseStarted = 0, m_pausedTime = 0;
    float m_modelPitch = 0, m_modelYaw = 0;
    glm::mat4 m_modelFit{1.0F};
    glm::mat4 m_rigFit{1.0F};
    std::vector<RigSegment> m_rig;
    glm::mat4 m_projection{1.0F};
    PerformanceProbe performanceProbe, poseProbe, maskProbe, maskReadProbe, headReadProbe, effectReadProbe;
    PerformanceProbe modelPassProbe, spritePassProbe, overlayPassProbe, shapeRegionProbe, applyMaskProbe;
    PerformanceProbe hudPainterProbe, maskSubmitProbe;
    PerformanceProbe hudBeginProbe, hudDrawProbe, hudEndProbe;
    PerformanceProbe qtUpdateProbe, qtPaintProbe, qtComposeProbe, qtSwapProbe, renderTickProbe;
    std::optional<PerformanceProbe::Sample> qtComposeSample;
    QMetaObject::Connection qtComposeConnection, qtSwapConnection;
    QElapsedTimer m_clock, m_unlockNoticeClock;
    QString m_unlockNotice;
    QMap<QString, QList<QImage>> m_spriteFrames;
    QMap<QString, QList<SpriteAction::Frame>> m_frameMetadata;
    QString activeClip() const { return m_action == "attack" && m_inBattle && m_clips.contains(m_moveSprite) ? m_moveSprite : m_action; }
    QJsonObject m_customSpriteActions, m_customMoveAnimations, m_visual;
    QMap<QString, QString> m_moveSprites;
    QString m_moveSprite;
    qreal m_spriteScale = 1;
    int m_targetHeightPx=0;
    double m_desktopScale=1., m_heightZoom=1., m_effectiveReferenceHeight=0.;
    bool m_heightCalibrated=false;
    QSizeF heightReferenceScreen() const;
    bool m_introFinished = false;
    QPoint m_dragOffset, m_pressGlobal;
    bool m_dragMoved = false, m_leftPressed = false;
    InteractionAnchor m_rightAnchor{{145, 242}, {152, 154}}, m_leftAnchor{{135, 242}, {128, 154}};
    QSizeF m_chestSize{22, 14};
    QRectF m_chestArea;
    QPointF m_headAnchor;
    std::optional<QPoint> m_cacoMouth, m_ghastMouth;
    QString m_chestJoint;
    glm::vec3 m_chestPose{};
    std::optional<glm::vec3> m_chestRest;
    bool m_hasChestPose = false;
    QString m_tactic;
    QRect m_hoverLabel, m_reportRect, m_vitalsPanelBounds;
    bool m_menuBattle = false, m_manualTurn = false;
    int m_team = 0, m_assignedTeam = 0;
    QString m_moveName;
    double m_moveDuration = 1.2;
    QElapsedTimer m_moveClock;
    static constexpr float DefaultYaw = 45.0F;
    float m_facingYaw = DefaultYaw;
    float m_renderedFacingYaw = DefaultYaw;
    bool m_inBattle = false;
    QPointF m_wanderVelocity;
    bool m_wanderFloat = false, m_wanderRight = true, m_wanderEnabled = true, m_wanderIndividual = true;
    QElapsedTimer m_battleEffectClock, m_battlePresentationClock;
    int m_battlePresentationDuration = 0;
    dsp::AttackEffect m_attackEffect;
    QString m_statusBurst;
    int m_sharedBoltStrikes = 0;
    QElapsedTimer m_headSampleClock;
    std::optional<QPointF> m_sampledHead;
    QRectF m_battleEffectBody;
    int m_battleEffectRow = 11;
    float m_mobPoseSeconds = 0;
    QElapsedTimer m_renderFrameClock;
    float m_wanderYaw = DefaultYaw;
    float m_phase = 0.0F;
    bool m_dragging = false;
    bool m_ready = false;
    QString m_action = "idle", m_mode = "normal", m_modelPath;
    double m_actionTime = 0;
    bool m_effects = true;
    QString m_hpText, m_spText, m_impactText, m_impactIndicator;
    QColor m_impactColor;
    QElapsedTimer m_impactClock;
    AnimationLibrary m_clips;
    QTimer *m_renderTimer = nullptr;
    QMetaObject::Connection m_centralRenderConnection;
    GLint m_projectionUniform = -1, m_viewUniform = -1, m_modelUniform = -1;
    std::vector<QRect> m_shapeBands, m_cachedShapeBands;
    bool m_shapeDirty = true;
    QElapsedTimer m_shapeRefresh;
    std::vector<unsigned char> m_shapePixels;
    // Optional two-slot PBO readback. Default is the proven synchronous path.
    bool m_asyncMaskPbo = false, m_hasMaskSample = false;
    QSize m_maskPboSize;
    std::array<GLuint, 2> m_maskPbos{};
    std::array<GLsync, 2> m_maskPboFences{};
};
