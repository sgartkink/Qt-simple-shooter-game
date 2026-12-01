#ifndef SOUNDS_H
#define SOUNDS_H

#include <QColor>
#include <QPointF>
#include <QRectF>
#include <QVector>

// What heroes hear: footsteps, gunshots and explosions. Each kind carries so far (RANGE); every wall or closed door
// between the sound and the listener halves that, while windows and open doors don't muffle. A sound is heard as
// loud as 1 - distance / range, and only placed roughly (`blurred`), so it tells the area, not the spot.
namespace Sounds
{
    enum Kind { Footstep, Shot, Explosion };

    qreal range(Kind kind);
    // 0 (not heard) .. 1 (right here)
    qreal loudness(Kind kind, qreal distance, int wallsBetween);
    // where the listener thinks it came from: off by up to 15% of the distance (at least 8 px, at most 40)
    QPointF blurred(QPointF at, qreal distance);

    QColor colour(Kind kind);
    qreal rippleRadius(Kind kind);          // how wide its ripple grows
}

// the ripples of the sounds the player heard, drawn on the map (over the darkness) where they seemed to come from;
// each grows and fades over RIPPLE_MS of game time. One off the screen is drawn at its edge, towards the sound.
class HeardSounds
{
public:
    static constexpr int RIPPLE_MS = 900;

    struct Ripple
    {
        QPointF at;
        Sounds::Kind kind;
        qreal loudness;
        qint64 heardAt;
    };

    void add(QPointF at, Sounds::Kind kind, qreal loudness, qint64 now);
    bool isEmpty(qint64 now);               // drops the finished ones
    const QVector<Ripple> & getRipples() const { return ripples; }
    void paint(class QPainter * painter, const QRectF & screen, qint64 now) const;

private:
    QVector<Ripple> ripples;
};

#endif // SOUNDS_H
