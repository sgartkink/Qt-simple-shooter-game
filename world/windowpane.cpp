#include "world/windowpane.h"

#include <QBrush>

WindowPane::WindowPane(qreal width, qreal height_)
    : ItemsOnScene(Qt::darkCyan, 0, 0, width, height_)
{
    height = 10;
    setBrush(QColor(170, 220, 240));
}
