#include "world/hitfeedback.h"

#include <QLinearGradient>
#include <QPainter>

qreal HitFeedback::hurtStrengthFor(int damage)
{
    return qBound<qreal>(0.35, damage / 10.0, 1);
}

void HitFeedback::hurt(int damage, qint64 now)
{
    // a second hit while one still shows: the stronger of the two, starting again
    hurtStrength = qMax(hurtStrengthFor(damage), hurtAlphaAt(now));
    hurtAt = now;
}

void HitFeedback::addMark(QPointF at, bool kill, qint64 now)
{
    marks.append({at, kill, now});
}

qreal HitFeedback::hurtAlphaAt(qint64 now) const
{
    const qint64 age = now - hurtAt;
    if (hurtStrength <= 0 || age < 0 || age >= HURT_MS)
        return 0;
    return hurtStrength * (1 - qreal(age) / HURT_MS);
}

bool HitFeedback::isActive(qint64 now)
{
    for (int i = marks.size() - 1; i >= 0; i--)
        if (now - marks[i].madeAt >= (marks[i].kill ? KILL_MARK_MS : MARK_MS))
            marks.remove(i);
    return !marks.isEmpty() || hurtAlphaAt(now) > 0;
}

void HitFeedback::paint(QPainter *painter, const QRectF &screen, qint64 now) const
{
    painter->save();

    const qreal alpha = hurtAlphaAt(now);
    if (alpha > 0)
    {
        // red from each edge fading towards the middle
        const QColor red(220, 0, 0, qRound(200 * alpha)), clear(220, 0, 0, 0);
        struct Edge { QRectF area; QPointF from, to; };
        const Edge edges[] = {
            {QRectF(screen.left(), screen.top(), screen.width(), EDGE), screen.topLeft(), screen.topLeft() + QPointF(0, EDGE)},
            {QRectF(screen.left(), screen.bottom() - EDGE, screen.width(), EDGE), screen.bottomLeft(), screen.bottomLeft() - QPointF(0, EDGE)},
            {QRectF(screen.left(), screen.top(), EDGE, screen.height()), screen.topLeft(), screen.topLeft() + QPointF(EDGE, 0)},
            {QRectF(screen.right() - EDGE, screen.top(), EDGE, screen.height()), screen.topRight(), screen.topRight() - QPointF(EDGE, 0)},
        };
        for (const Edge & edge : edges)
        {
            QLinearGradient gradient(edge.from, edge.to);
            gradient.setColorAt(0, red);
            gradient.setColorAt(1, clear);
            painter->fillRect(edge.area, gradient);
        }
    }

    painter->setRenderHint(QPainter::Antialiasing);
    for (const Mark & mark : marks)
    {
        const int life = mark.kill ? KILL_MARK_MS : MARK_MS;
        const qreal age = qreal(now - mark.madeAt) / life;
        if (age < 0 || age >= 1)
            continue;
        const qreal half = mark.kill ? 9 : 5;
        const qreal width = mark.kill ? 3 : 2;
        QColor colour = mark.kill ? QColor(230, 20, 20) : QColor(Qt::white);
        QColor edge(30, 30, 30);
        colour.setAlphaF(1 - age);
        edge.setAlphaF(1 - age);
        // a dark edge under the colour, so a white × shows on the light ground too
        for (int pass = 0; pass < 2; pass++)
        {
            painter->setPen(QPen(pass == 0 ? edge : colour, pass == 0 ? width + 2 : width, Qt::SolidLine, Qt::RoundCap));
            painter->drawLine(mark.at + QPointF(-half, -half), mark.at + QPointF(half, half));
            painter->drawLine(mark.at + QPointF(-half, half), mark.at + QPointF(half, -half));
        }
    }

    painter->restore();
}
