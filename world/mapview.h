#ifndef MAPVIEW_H
#define MAPVIEW_H

class ShakeScreen;
class Echo;
#include <QGraphicsView>
#include "core/gameclock.h"
#include <QImage>
#include <QMouseEvent>
#include <QTimer>
#include <QPointer>
#include <QVector>
#include "world/map.h"
#include "world/fieldofview.h"
#include "world/shotmarker.h"
#include "world/sounds.h"
#include "world/hitfeedback.h"

class MapView : public QGraphicsView
{
    Q_OBJECT
public:
    MapView(QGraphicsScene *scene, QWidget *parent = nullptr);
    ~MapView();

    void startShakeScreen();
    void setVisibleArea(const QVector<VisiblePiece> & visible);

    // marks around `hero` where an enemy fired from, on top of the darkness
    void showShot(const QGraphicsItem * hero, QPointF origin);
    void clearShot();
    // a sound the player heard, as a ripple where it seemed to come from (over the darkness)
    void showSound(QPointF at, Sounds::Kind kind, qreal loudness);
    const HeardSounds & getHeardSounds() const { return heardSounds; }
    // the player was hurt (a red flash at the edges) / its hit landed at `at` (a ×, a bigger red one for a kill)
    void showHurt(int damage);
    void showHitMark(QPointF at, bool kill);
    // the player's own echo: outlined over the darkness (at the screen's edge if it is off it), so it always knows
    // where it would get to
    void setOwnEcho(Echo * echo);
    const HitFeedback & getHitFeedback() const { return hitFeedback; }
    const ShotMarker & getShotMarker() const { return shotMarker; }
    bool isShotMarkerShown() const { return markedHero && shotMarker.isActiveAt(msSinceShot()); }

    // how much the view is zoomed: the window's game area over the fixed GAME_VIEW size
    qreal zoom() const { return transform().m11(); }

protected:
    void resizeEvent(QResizeEvent * event) override;
    void drawForeground(QPainter * painter, const QRectF & rect) override;

private:
    ShakeScreen * shakeScreen;
    QVector<VisiblePiece> visibleArea;
    QImage fogCache;              // darkness for the whole screen, rebuilt only when the view or the camera changes
    QRect fogCacheArea;
    bool fogDirty = true;
    qreal fogCacheZoom = 1;

    ShotMarker shotMarker;
    const QGraphicsItem * markedHero = nullptr;
    qint64 shotAt = 0;             // game time of the shot marked, so its fade stops while the game is paused
    qint64 msSinceShot() const { return GameClock::now() - shotAt; }
    HeardSounds heardSounds;
    HitFeedback hitFeedback;
    QTimer feedbackTimer;           // repaints while the flash or a mark shows
    QTimer soundTimer;              // repaints while ripples show
    QTimer shotMarkerTimer;        // repaints the marker while it shows: it fades, and follows the hero
    QRect shotMarkerPainted;       // the viewport area it was last drawn in
    const int SHOT_MARKER_FRAME = 16;

    QPointF markedHeroCentre() const { return markedHero->sceneBoundingRect().center(); }
    void updateShotMarker();

    QPointer<Echo> ownEcho;
    QTimer echoTimer;               // repaints while the outline shows
    void paintOwnEcho(QPainter * painter);

    void rebuildFog(const QRect & area);

    void mouseMoveEvent(QMouseEvent *event);
    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);

signals:
    void sendCord(QPoint mousePoint);
    void mousePressed();
    void rightClicked();
    void mouseReleased();
};

#endif // MAPVIEW_H
