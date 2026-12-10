#ifndef HITFEEDBACK_H
#define HITFEEDBACK_H

#include <QPointF>
#include <QRectF>
#include <QVector>

class QPainter;

// What the player sees of its own hits and of being hit, drawn over the darkness on game time:
// - hurt: a red flash at the screen's edges for HURT_MS, stronger the more damage
// - a hit that lands: a small white × where it hit, for MARK_MS; a kill: a bigger red × for KILL_MARK_MS
class HitFeedback
{
public:
    static constexpr int HURT_MS = 400;
    static constexpr int MARK_MS = 300;
    static constexpr int KILL_MARK_MS = 600;
    static constexpr qreal EDGE = 70;           // how far into the screen the flash reaches

    struct Mark
    {
        QPointF at;
        bool kill;
        qint64 madeAt;
    };

    static qreal hurtStrengthFor(int damage);   // 0.35 (a scratch) .. 1 (10 damage or more)
    void hurt(int damage, qint64 now);
    void addMark(QPointF at, bool kill, qint64 now);

    qreal hurtAlphaAt(qint64 now) const;        // 0..1, fading out
    const QVector<Mark> & getMarks() const { return marks; }
    bool isActive(qint64 now);                  // drops finished marks
    void paint(QPainter * painter, const QRectF & screen, qint64 now) const;

private:
    qreal hurtStrength = 0;
    qint64 hurtAt = 0;
    QVector<Mark> marks;
};

#endif // HITFEEDBACK_H
