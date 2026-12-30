#include "world/mapview.h"
#include "characters/echo.h"
#include "world/shakescreen.h"

#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>

#include "core/global_consts.h"

#include <QtMath>

MapView::MapView(QGraphicsScene *scene, QWidget *parent)
    : QGraphicsView(scene, parent)
{
    setSceneRect(0, 0, GAME_VIEW_WIDTH, GAME_VIEW_HEIGHT);
    setBackgroundBrush(Qt::white);
    // at an uneven zoom things sit between screen pixels: smoothed, they move evenly instead of jumping a pixel
    setRenderHint(QPainter::Antialiasing);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setMouseTracking(true);

    shakeScreen = new ShakeScreen(this);

    shotMarkerTimer.setInterval(SHOT_MARKER_FRAME);
    echoTimer.setInterval(SHOT_MARKER_FRAME);
    connect(&echoTimer, &QTimer::timeout, this, [this]()
    {
        if (!ownEcho)
            echoTimer.stop();       // this last repaint clears it
        viewport()->update();
    });
    connect(&shotMarkerTimer, &QTimer::timeout, this, &MapView::updateShotMarker);
    feedbackTimer.setInterval(30);
    connect(&feedbackTimer, &QTimer::timeout, this, [this]()
    {
        viewport()->update();
        if (!hitFeedback.isActive(GameClock::now()))
            feedbackTimer.stop();
    });
    soundTimer.setInterval(30);
    connect(&soundTimer, &QTimer::timeout, this, [this]()
    {
        viewport()->update();
        if (heardSounds.isEmpty(GameClock::now()))
            soundTimer.stop();
    });
}

MapView::~MapView()
{
    delete shakeScreen;
}

void MapView::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    // the same part of the map at any size: zoomed to fit, keeping its shape (the rest is black, see drawForeground)
    const qreal fit = qMin(viewport()->width() / qreal(GAME_VIEW_WIDTH), viewport()->height() / qreal(GAME_VIEW_HEIGHT));
    if (fit > 0)
        setTransform(QTransform::fromScale(fit, fit));
    fogDirty = true;
}

void MapView::startShakeScreen()
{
    shakeScreen->start();
}

void MapView::setVisibleArea(const QVector<VisiblePiece> &visible)
{
    visibleArea = visible;
    fogDirty = true;
    viewport()->update();
}

void MapView::drawForeground(QPainter *painter, const QRectF &rect)
{
    // most repaints (a bullet, the bot, the hero turning) only cover a small area and the view hasn't changed,
    // so the darkness is built once for the whole screen and only the exposed part is copied
    // (with a small margin, so rounding never leaves an exposed strip outside the cache)
    const QRect screen = mapToScene(viewport()->rect()).boundingRect().toAlignedRect().adjusted(-2, -2, 2, 2);
    if (fogDirty || fogCacheArea != screen || !qFuzzyCompare(fogCacheZoom, zoom()))
        rebuildFog(screen);

    const qreal ratio = fogCache.devicePixelRatio();
    const QRectF source = rect.translated(-fogCacheArea.topLeft());
    painter->drawImage(rect, fogCache, QRectF(source.topLeft() * ratio, source.size() * ratio));

    if (ownEcho)
        paintOwnEcho(painter);
    if (markedHero)
        shotMarker.paint(painter, markedHeroCentre(), msSinceShot());
    if (!heardSounds.getRipples().isEmpty())
        heardSounds.paint(painter, sceneRect(), GameClock::now());
    if (feedbackTimer.isActive())
        hitFeedback.paint(painter, sceneRect(), GameClock::now());

    // the bars beside the game area (a window of another shape than it) stay black: the view cone reaches far past
    // the area and would show the map there
    if (!sceneRect().contains(rect))
    {
        QPainterPath outside, area;
        outside.addRect(rect);
        area.addRect(sceneRect());
        painter->fillPath(outside.subtracted(area), Qt::black);
    }
}

void MapView::setOwnEcho(Echo *echo)
{
    if (ownEcho == echo)
        return;
    ownEcho = echo;
    if (ownEcho)
        echoTimer.start();
    viewport()->update();
}

void MapView::paintOwnEcho(QPainter *painter)
{
    const QRectF inside = sceneRect().adjusted(12, 12, -12, -12);
    const QPointF centre = ownEcho->centre();
    const QPointF at(qBound(inside.left(), centre.x(), inside.right()), qBound(inside.top(), centre.y(), inside.bottom()));
    painter->save();
    painter->setBrush(Qt::NoBrush);
    if (at == centre)
    {
        painter->setPen(QPen(QColor(90, 170, 255), 1.5));
        painter->translate(at);
        painter->rotate(ownEcho->rotation());
        painter->drawRect(QRectF(-5, -5, 10, 10));
        painter->rotate(-ownEcho->rotation());
        painter->translate(-at);
    }
    // the ring around it runs out with it
    painter->setPen(QPen(QColor(170, 90, 255), 2));
    painter->drawArc(QRectF(at.x() - 10, at.y() - 10, 20, 20), 90 * 16, int(360 * 16 * ownEcho->timeLeft()));
    painter->restore();
}

void MapView::showHurt(int damage)
{
    hitFeedback.hurt(damage, GameClock::now());
    feedbackTimer.start();
    viewport()->update();
}

void MapView::showHitMark(QPointF at, bool kill)
{
    hitFeedback.addMark(at, kill, GameClock::now());
    feedbackTimer.start();
    viewport()->update();
}

void MapView::showSound(QPointF at, Sounds::Kind kind, qreal loudness)
{
    heardSounds.add(at, kind, loudness, GameClock::now());
    if (!soundTimer.isActive())
        soundTimer.start();
}

void MapView::showShot(const QGraphicsItem *hero, QPointF origin)
{
    if (!shotMarker.mark(hero->sceneBoundingRect().center(), origin, sceneRect()))
        return;     // too far away to mark; a marker still fading from an earlier shot carries on
    markedHero = hero;
    shotAt = GameClock::now();
    shotMarkerTimer.start();
    updateShotMarker();
}

void MapView::clearShot()
{
    shotMarker.clear();
    updateShotMarker();
}

void MapView::updateShotMarker()
{
    // the area it was drawn in last time and where it goes now, so it never leaves a trail behind a moving hero
    QRect now;
    if (isShotMarkerShown())
        now = mapFromScene(ShotMarker::area(markedHeroCentre())).boundingRect().adjusted(-1, -1, 1, 1);
    else
    {
        shotMarkerTimer.stop();
        markedHero = nullptr;
    }
    viewport()->update(shotMarkerPainted.united(now));
    shotMarkerPainted = now;
}

void MapView::rebuildFog(const QRect &area)
{
    // darkness over the area, with every visible piece erased from it as strongly as its brush says
    // at the zoomed resolution, so it stays sharp in a big window
    const qreal ratio = devicePixelRatioF() * zoom();
    fogCacheZoom = zoom();
    fogCache = QImage(area.size() * ratio, QImage::Format_ARGB32_Premultiplied);
    fogCache.setDevicePixelRatio(ratio);
    fogCache.fill(Qt::black);
    fogCacheArea = area;
    fogDirty = false;

    QPainter fogPainter(&fogCache);
    fogPainter.translate(-area.topLeft());
    fogPainter.setCompositionMode(QPainter::CompositionMode_DestinationOut);
    fogPainter.setPen(Qt::NoPen);
    for (const VisiblePiece & piece : visibleArea)
    {
        fogPainter.setRenderHint(QPainter::Antialiasing, piece.antialiased);
        fogPainter.setBrush(piece.reveal);
        fogPainter.drawPolygon(piece.area);
    }
    fogPainter.end();
}

void MapView::mouseMoveEvent(QMouseEvent *event)
{
    if (GameClock::isPaused())
        return;
    emit (sendCord(event->pos()));
}

void MapView::mousePressEvent(QMouseEvent *event)
{
    if (GameClock::isPaused())
        return;
    if (event->button() == Qt::LeftButton)
        emit (mousePressed());
    else if (event->button() == Qt::RightButton)
        emit (rightClicked());
}

void MapView::mouseReleaseEvent(QMouseEvent *event)
{
    if (GameClock::isPaused())
        return;
    if (event->button() == 1)
        emit (mouseReleased());
}
