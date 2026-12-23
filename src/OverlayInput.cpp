#include "OverlayWidget.h"
#include "OverlayGeometry.h"
#include "DesktopGround.h"
#include <QApplication>
#include <QMouseEvent>
#include <QScreen>
#include <QLineF>
#include <QVariant>
#include <algorithm>
#ifdef Q_OS_WIN
#include "WindowsLayeredSurface.h"
#endif

void OverlayWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && m_introFinished && m_action != "exorcise" &&
        acceptsVisualInput(event->position().toPoint())) {
        m_leftPressed = true;
        // Post-battle clicks are presentation controls, not drag gestures.
        // Do not acquire/release native mouse capture while a notice is active.
        m_dragging = !m_levelBlocked && activeUnlockNotice().isEmpty() &&
                     battleReport.isEmpty() && !m_reportRect.contains(event->position().toPoint());
        m_dragMoved = false;
        m_pressGlobal = event->globalPosition().toPoint();
        m_dragOffset = event->globalPosition().toPoint() - (property("_dspSharedProducer").toBool() ? m_desktopPosition.value_or(sharedRawFrameOrigin()+m_sharedFrameCanvasOffset) : frameGeometry().topLeft());
        if (m_dragging) {
#ifdef Q_OS_WIN
            if (m_independentActive && m_independentSurface) SetCapture(m_independentSurface->handle());
            else
#endif
                if (!property("_dspSharedProducer").toBool()) grabMouse();
        }
        event->accept();
        return;
    }
    QOpenGLWidget::mousePressEvent(event);
}

QSizeF OverlayWidget::heightReferenceScreen() const {
    const auto *display=screen();
    if (!display) display=QGuiApplication::primaryScreen();
    return display ? QSizeF(display->availableGeometry().size()) : QSizeF(1920,1080);
}
void OverlayWidget::setViewportScale(float scale) {
    const QPoint previousOrigin=canvasOriginOffset();
    const bool scaleChanged = m_viewportScale != scale;
    m_viewportScale = scale;
    const QSize base = OverlaySize * scale;
    m_visualPadding = dsp::visualPadding(m_visual, QSizeF(base));
    if (m_targetHeightPx>0) {
        // Reserve room for the new target before the first painted frame.
        m_visualPadding=std::max(m_visualPadding, std::max(0,m_targetHeightPx+40-base.height()/2));
    }
    if (m_visual.value("autoExpand").toBool(false) || m_characterSize!=1.F || m_targetHeightPx>0) {
        double extra = m_visualPadding;
        for (auto it = m_spriteFrames.cbegin(); it != m_spriteFrames.cend(); ++it) {
            const auto metadata = m_frameMetadata.value(it.key());
            for (qsizetype i = 0; i < it.value().size(); ++i) {
                const auto frame = metadata.value(i);
                const auto dimensions = (m_targetHeightPx>0
                    ? QSizeF(it.value()[i].size())*m_spriteScale
                    : dsp::visualSpriteSize(QSizeF(it.value()[i].size()) * std::max(1., double(m_spriteScale)), m_visual, it.key(),m_characterSize)) * frame.scale;
                const auto offset = dsp::visualModelOffset(m_visual, it.key()) + frame.offset;
                if (m_targetHeightPx>0) {
                    // Bound the actual sprite around its floor anchor rather
                    // than allocating several times its height on every side.
                    const double left=base.width()/2.-dimensions.width()*frame.anchor.x()+offset.x();
                    const double top=RestingBounds.bottom()*m_viewportScale-dimensions.height()*frame.anchor.y()+offset.y();
                    extra=std::max({extra,-left,-top,left+dimensions.width()-base.width(),
                        top+dimensions.height()+40.-base.height(),0.});
                } else extra = std::max(extra, dsp::visualFrameExtent(dimensions, offset));
            }
        }
        const auto hit = dsp::visualHitbox(m_visual, QRectF(QPointF(), QSizeF(base)));
        if (hit.isValid()) extra = std::max(extra, std::max(hit.width(), hit.height()) + 2 * QLineF(hit.center(), QRectF(QPointF(), QSizeF(base)).center()).length());
        m_visualPadding = int(std::clamp(std::ceil(extra), 0., 768.));
    }
    m_visualPadding = std::max({m_visualPadding,dsp::animationCanvasPadding(m_visual),m_animationPadding});
    setFixedSize(base + QSize(2*m_visualPadding,2*m_visualPadding));
    const QPoint displacement=previousOrigin-canvasOriginOffset();
    if(!displacement.isNull()) {
        if(m_sampledHead) *m_sampledHead-=QPointF(displacement);
        if(isVisible()) move(pos()+displacement);
    }
    if (scaleChanged || !displacement.isNull()) { m_sampledFeet.reset(); m_restHudHead.reset(); m_restHudCanvas={}; }
    if (scaleChanged) { m_groundFoot.reset(); m_presentedY.reset(); m_sharedHudFloor={}; }
    if (m_desktopPosition && !isDragging()) setDesktopPosition(*m_desktopPosition);
    updateInputMask();
    m_feetSampleClock.invalidate();
}

const QScreen *OverlayWidget::sharedHudDisplay(QPoint origin, QRect panel) const {
    // Select the monitor from the intended body/HUD position, not the
    // transparent producer's native canvas (which may be repositioned by WM).
    const QPoint reference = origin + QPoint(panel.center().x(),
        std::max(0, panel.top()-dsp::VitalsPanelDepth));
    const auto *display = QGuiApplication::screenAt(reference);
    return display ? display : screen();
}
bool OverlayWidget::stableSharedHudFloor() const {
    const bool locomotion=dsp::idleHudName(m_action) || m_action=="walk" || m_action=="run";
    return locomotion && !isDragging() && !carryMotionOwned && !heldHurt && !endermanHolding;
}
QPoint OverlayWidget::capSharedOrigin(QPoint origin, QRect panel) const {
    if (!panel.isValid()) return origin;
    const auto *display=sharedHudDisplay(origin,panel);
    if (!display) return origin;
    return m_sharedHudFloor.cap(origin,panel,origin.y()+m_sharedFrameCanvasOffset.y(),
                               display->geometry(),!stableSharedHudFloor());
}
void OverlayWidget::setDesktopPosition(QPoint logical) {
    if (isDragging()) { m_lastRequestedWindowPos.reset(); return; }
    m_desktopPosition=logical;
    const QPoint target=logical-canvasOriginOffset();
    // Do not continuously fight the window manager over a large transparent
    // canvas. A new physical position or canvas origin is a new request.
    if (!m_lastRequestedWindowPos || *m_lastRequestedWindowPos!=target) {
        m_lastRequestedWindowPos=target;
        move(target);
    }
}
void OverlayWidget::resetDesktopPosition(QPoint logical) {
    m_desktopPosition = logical;
    m_lastRequestedWindowPos.reset();
    if (!isDragging())
        setDesktopPosition(logical);
}
void OverlayWidget::expandCanvasIfNeeded(const QRectF &projected) {
    if(!projected.isValid()) return;
    const double over=std::max({0.,-projected.left(),-projected.top(),
                              projected.right()-width(),projected.bottom()-height()});
    if(over<=0. || m_visualPadding>=768 || m_canvasResizeQueued) return;
    m_canvasResizeQueued=true;
    const int wanted=dsp::boundedCanvasPadding(m_visualPadding+over+48.);
    QTimer::singleShot(0,this,[this,wanted]{
        m_canvasResizeQueued=false;
        m_animationPadding=std::max(m_animationPadding,wanted);
        setViewportScale(m_viewportScale);
        update();
    });
}

QRect OverlayWidget::spawnBounds(float scale) {
    return QRect(RestingBounds.topLeft() * scale, RestingBounds.size() * scale).adjusted(-5, -36, 5, 30);
}

QPoint OverlayWidget::constrainPosition(QPoint position, const QScreen *screen, float scale) {
    const QRect resting(RestingBounds.topLeft() * scale, RestingBounds.size() * scale);
    if (!screen) {
        for (const QScreen *candidate : QGuiApplication::screens()) {
            if (candidate->geometry().translated(-resting.center()).contains(position)) {
                screen = candidate;
                break;
            }
        }
        if (!screen)
            screen = QGuiApplication::primaryScreen();
    }
    if (!screen)
        return position;
    const QRect bounds = screen->geometry();
    const int left = bounds.left() - resting.left();
    const int top = bounds.top() - resting.top();
    return {std::clamp(position.x(), left, std::max(left, bounds.right() - resting.right())),
            std::clamp(position.y(), top, std::max(top, bounds.bottom() - resting.bottom()))};
}

void OverlayWidget::mouseMoveEvent(QMouseEvent *event) {
    if (m_dragging) {
        if (!m_dragMoved && (event->globalPosition().toPoint() - m_pressGlobal).manhattanLength() <
                                QApplication::startDragDistance()) {
            event->accept();
            return;
        }
        if (!m_dragMoved && onDragStart)
            onDragStart();
        m_dragMoved = true;
        setCursor(Qt::ClosedHandCursor);
        const QPoint cursor = event->globalPosition().toPoint();
        const bool shared = property("_dspSharedProducer").toBool();
        QPoint position = cursor - m_dragOffset;
        // Shared drag offsets are logical, not tied to a completed frame padding.
        if (shared) position -= canvasOriginOffset();
#ifdef Q_OS_WIN
        // Keep the resting silhouette on the monitor, while allowing transparent
        // padding outside its edges. Apply equally to native and Qt input.
        const QScreen *target = QGuiApplication::screenAt(cursor);
        position = constrainPosition(position + canvasOriginOffset(), target, m_viewportScale) - canvasOriginOffset();
#endif
        if(shared) {
            // The compositor can translate the completed image immediately;
            // do not move a hidden native OpenGL producer on every mouse event.
            m_desktopPosition=position+canvasOriginOffset();
            m_lastRequestedWindowPos.reset();
        } else {
            move(position);
#ifdef Q_OS_WIN
            // The visible layered HWND owns the last complete bitmap. Match
            // Qt's physical coordinates even between two animation ticks.
            if (m_independentActive && m_independentSurface) {
                RECT r{};
                if (GetWindowRect(reinterpret_cast<HWND>(winId()),&r))
                    SetWindowPos(m_independentSurface->handle(),nullptr,
                                 r.left+m_independentPresentedRect.x(),r.top+m_independentPresentedRect.y(),0,0,
                                 SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
            }
#endif
        }
        if (onMoved)
            onMoved(position);
        event->accept();
        return;
    }
    if (m_leftPressed && (event->globalPosition().toPoint() - m_pressGlobal).manhattanLength() >=
                             QApplication::startDragDistance())
        m_dragMoved = true;
    setCursor(m_introFinished && m_action != "exorcise" && acceptsVisualInput(event->position().toPoint())
                  ? Qt::OpenHandCursor : Qt::ArrowCursor);
    QOpenGLWidget::mouseMoveEvent(event);
}

void OverlayWidget::mouseDoubleClickEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && m_introFinished &&
        acceptsVisualInput(event->position().toPoint()) && onDoubleClick)
        onDoubleClick();
    mousePressEvent(event);
}

void OverlayWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (m_leftPressed && event->button() == Qt::LeftButton) {
        m_leftPressed = false;
        if (m_dragging) {
#ifdef Q_OS_WIN
            if (m_independentActive && m_independentSurface) {
                if (GetCapture() == m_independentSurface->handle()) ReleaseCapture();
            } else
#endif
                if (!property("_dspSharedProducer").toBool()) releaseMouse();
            if (m_dragMoved && onDragEnd)
                onDragEnd();
        }
        m_dragging = false;
        if(property("_dspSharedProducer").toBool() && m_desktopPosition) setDesktopPosition(*m_desktopPosition);
        setCursor(acceptsVisualInput(event->position().toPoint()) ? Qt::OpenHandCursor : Qt::ArrowCursor);
        event->accept();
        if (!m_dragMoved && !activeUnlockNotice().isEmpty()) {
            if (onAction) onAction("skip-unlock");
            return;
        }
        if (!m_dragMoved && !battleReport.isEmpty()) {
            if (onAction)
                onAction("dismiss-report");
            return;
        }
        if (!m_dragMoved && !m_levelBlocked) {
            if (onClick)
                onClick();
            if (m_mode == "hit" || m_mode == "exorcise" || m_mode == "celebrate") {
                if (onAction)
                    onAction(m_mode == "hit"         ? "hurt"
                             : m_mode == "celebrate" ? "victory"
                                                     : "exorcise");
            } else if (m_mode == "battle") {
                if (onAction)
                    onAction("battle-select");

            }
        }
        return;
    }
    QOpenGLWidget::mouseReleaseEvent(event);
}


void OverlayWidget::setVisualSettings(const QJsonObject &visual) {
    if (m_visual != visual) { m_sampledFeet.reset(); m_restHudHead.reset(); m_restHudCanvas={}; m_groundFoot.reset(); m_presentedY.reset(); m_sharedHudFloor={}; }
    m_visual = visual;
    refreshRenderInterval();
    setViewportScale(m_viewportScale);
    updateInputMask();
}
bool OverlayWidget::acceptsVisualInput(QPoint point) const {
    if (property("_dspSharedProducer").toBool()) return rect().contains(point) && m_hasMaskSample && m_visibleShape.contains(point);
#ifdef Q_OS_WIN
    if (m_independentActive) {
        if (!rect().contains(point) || !m_hasMaskSample || !m_visibleShape.contains(point)) return false;
        if (m_reportRect.contains(point)) return true;
        const auto hit = dsp::visualHitbox(m_visual, m_inputBody.isValid() ? m_inputBody : QRectF(m_visibleShape.boundingRect()));
        return !hit.isValid() || hit.contains(QPointF(point));
    }
    // Experimental: reject transparent pixels independently of the window mask.
    // This filters DSP actions, not native delivery to underlying applications.
    if (qEnvironmentVariableIntValue("DSP_WINDOWS_STRICT_INPUT") == 1) {
        if (!m_hasMaskSample) return false;
        if (m_reportRect.contains(point)) return true;
        // Allow a small tolerance for animated edges, without a full rectangular hitbox.
        return m_visibleShape.intersects(QRect(point - QPoint(3, 3), QSize(7, 7)));
    }
#endif
    // The independent X11 input shape deliberately clears QWidget's visual mask.
    const QVariant nativeRegion = property("_dspInputRegion");
#ifdef Q_OS_LINUX
    // Native input changes follow the completed frame on the GUI event loop.
    if(!rect().contains(point) || !m_hasMaskSample)return false;
    const QRegion input=nativeRegion.isValid() ? m_visibleShape : qtPresentationMask(m_visibleShape);
#else
    const QRegion input = nativeRegion.isValid() ? nativeRegion.value<QRegion>() : mask();
#endif
    if (!input.contains(point)) return false;
    if (m_reportRect.contains(point)) return true;
    // Imported models already have an exact alpha-derived region. A fallback
    // rectangular hitbox based on an old body sample must not reject pixels
    // of wide or asymmetrical models that are actually visible.
    if (m_clips.usesImportedAnimations() && m_visibleShape.contains(point)) return true;
    const auto hit = dsp::visualHitbox(m_visual, m_inputBody.isValid() ? m_inputBody : QRectF(visualShape().boundingRect()));
    return !hit.isValid() || hit.contains(QPointF(point));
}
