#include "world/sounds.h"

#include <QPainter>
#include <QRandomGenerator>
#include <QtMath>

qreal Sounds::range(Kind kind)
{
    switch (kind)
    {
    case Footstep:  return 250;
    case Shot:      return 900;
    case Explosion: return 2200;            // the whole map
    }
    return 0;
}

qreal Sounds::loudness(Kind kind, qreal distance, int wallsBetween)
{
    const qreal reach = range(kind) / qPow(2, wallsBetween);
    return distance >= reach ? 0 : 1 - distance / reach;
}

QPointF Sounds::blurred(QPointF at, qreal distance)
{
    const qreal off = qBound<qreal>(8, 0.15 * distance, 40) * QRandomGenerator::global()->generateDouble();
    const qreal angle = QRandomGenerator::global()->bounded(2 * M_PI);
    return at + off * QPointF(qCos(angle), qSin(angle));
}

QColor Sounds::colour(Kind kind)
{
    switch (kind)
    {
    case Footstep:  return QColor(215, 215, 215);
    case Shot:      return QColor(255, 165, 40);
    case Explosion: return QColor(255, 90, 40);
    }
    return Qt::white;
}

qreal Sounds::rippleRadius(Kind kind)
{
    switch (kind)
    {
    case Footstep:  return 16;
    case Shot:      return 24;
    case Explosion: return 40;
    }
    return 16;
}


void HeardSounds::add(QPointF at, Sounds::Kind kind, qreal loudness, qint64 now)
{
    ripples.append({at, kind, loudness, now});
}

bool HeardSounds::isEmpty(qint64 now)
{
    for (int i = ripples.size() - 1; i >= 0; i--)
        if (now - ripples[i].heardAt >= RIPPLE_MS)
            ripples.remove(i);
    return ripples.isEmpty();
}

void HeardSounds::paint(QPainter *painter, const QRectF &screen, qint64 now) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setBrush(Qt::NoBrush);
    for (const Ripple & ripple : ripples)
    {
        const qreal age = qreal(now - ripple.heardAt) / RIPPLE_MS;
        if (age < 0 || age >= 1)
            continue;
        // off the screen: at its edge, towards the sound
        const QRectF inside = screen.adjusted(14, 14, -14, -14);
        const QPointF at(qBound(inside.left(), ripple.at.x(), inside.right()), qBound(inside.top(), ripple.at.y(), inside.bottom()));
        QColor colour = Sounds::colour(ripple.kind);
        colour.setAlphaF((1 - age) * (0.35 + 0.65 * ripple.loudness));
        painter->setPen(QPen(colour, 2));
        const qreal radius = 4 + age * Sounds::rippleRadius(ripple.kind);
        painter->drawEllipse(at, radius, radius);
        if (age < 0.5)                       // a second, inner ring at first
            painter->drawEllipse(at, radius * 0.5, radius * 0.5);
    }
    painter->restore();
}
