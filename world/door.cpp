#include "world/door.h"
#include "characters/hero.h"

#include <QBrush>
#include <QGraphicsScene>
#include <QPen>

Door::Door(qreal width, qreal height_)
    : ItemsOnScene(Qt::darkRed, 0, 0, width, height_)
{
    setOpen(false);
}

void Door::setOpen(bool open_)
{
    open = open_;
    height = open ? 0 : 50;                 // grenades fly through an open doorway
    QPen pen(QColor(120, 60, 20), 1, open ? Qt::DashLine : Qt::SolidLine);
    setPen(pen);
    setBrush(open ? QBrush(Qt::NoBrush) : QBrush(QColor(170, 110, 50)));
}

bool Door::canClose() const
{
    if (!scene())
        return true;
    for (QGraphicsItem * item : scene()->items(sceneBoundingRect().adjusted(0.5, 0.5, -0.5, -0.5)))
        if (dynamic_cast<Hero *>(item))
            return false;
    return true;
}
