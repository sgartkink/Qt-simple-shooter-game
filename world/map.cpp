#include "world/map.h"
#include "core/global_consts.h"
#include <QtDebug>

Map::Map(QGraphicsScene * scene)
    : scene(scene)
{
    QPen pen;
    pen.setWidth(3);
    line1 = new QGraphicsLineItem(0, 0, MAP_SIZE_X_FULL, 0);
    line1->setPen(pen);
    line2 = new QGraphicsLineItem(MAP_SIZE_X_FULL, 0, MAP_SIZE_X_FULL, MAP_SIZE_Y_FULL);
    line2->setPen(pen);
    line3 = new QGraphicsLineItem(MAP_SIZE_X_FULL, MAP_SIZE_Y_FULL, 0, MAP_SIZE_Y_FULL);
    line3->setPen(pen);
    line4 = new QGraphicsLineItem(0, MAP_SIZE_Y_FULL, 0, 0);
    line4->setPen(pen);
    scene->addItem(line1);
    scene->addItem(line2);
    scene->addItem(line3);
    scene->addItem(line4);

    vector.resize(MAP_SIZE_X_10+1);
    int i = 0;
    for (auto it = vector.begin(); it != vector.end(); ++it)
    {
        (*it).resize(MAP_SIZE_Y_10+1);

        int j = 0;
        for (auto it2 = (*it).begin(); it2 != (*it).end(); ++it2)
        {
            (*it2) = new GridElement(i, j);
            j++;
        }
        i++;
    }

    addBuilding(QPoint(40,28));
    addBuilding(QPoint(40,32));
    addBuilding(QPoint(6,56));
    addBuilding(QPoint(47,28));
    addBuilding(QPoint(23,0));
    addBuilding(QPoint(56,54));
    addBuilding(QPoint(67,9));
    addBuilding(QPoint(82,79));
    addBuilding(QPoint(98,85));
    addBuilding(QPoint(125,12));
    addBuilding(QPoint(100,100));
    addBuilding(QPoint(63,98));
    addBuilding(QPoint(2,60));
    addBuilding(QPoint(35,85));
    addBuilding(QPoint(52,115));
    addBuilding(QPoint(74,96));
    addBuilding(QPoint(89,95));

    // houses: (left, top, width, height) in cells, then their doors and windows as gaps in the walls
    addHouse(QRect(108, 30, 12, 8), { QRect(113, 37, 2, 1) },
             { QRect(110, 30, 2, 1), QRect(116, 30, 2, 1), QRect(119, 33, 1, 2) });
    addHouse(QRect(15, 100, 10, 8), { QRect(24, 103, 1, 2) },
             { QRect(15, 103, 1, 2), QRect(18, 100, 2, 1) });
    addHouse(QRect(125, 60, 8, 6), { QRect(125, 62, 1, 2) },
             { QRect(132, 62, 1, 2) });
    addHouse(QRect(85, 130, 12, 8), { QRect(90, 130, 2, 1), QRect(96, 133, 1, 2) },
             { QRect(88, 137, 2, 1), QRect(92, 137, 2, 1) });
    addHouse(QRect(25, 70, 10, 6), { QRect(29, 75, 2, 1) },
             { QRect(27, 70, 2, 1), QRect(34, 72, 1, 2) });
    addHouse(QRect(130, 95, 8, 8), { QRect(133, 95, 2, 1) },
             { QRect(130, 98, 1, 2), QRect(133, 102, 2, 1) });
}

void Map::addHouse(QRect outer, const QVector<QRect> &doorGaps, const QVector<QRect> &windowGaps)
{
    houses.append(outer);

    // the floor, drawn under everything; it is not an ItemsOnScene, so nothing collides with it
    QGraphicsRectItem * floor = scene->addRect(QRectF(outer.left() * 10, outer.top() * 10, outer.width() * 10, outer.height() * 10),
                                               Qt::NoPen, QColor(235, 228, 215));
    floor->setZValue(-1);

    auto inGap = [&](QPoint cell) {
        for (const QRect & gap : doorGaps + windowGaps)
            if (gap.contains(cell))
                return true;
        return false;
    };

    // the walls: runs of wall cells along each side, as Building pieces, skipping the gaps
    auto addRun = [&](QPoint from, QPoint step, int length) {
        int runStart = -1;
        for (int i = 0; i <= length; i++)
        {
            const QPoint cell = from + step * i;
            const bool wall = i < length && !inGap(cell);
            if (wall && runStart < 0)
                runStart = i;
            if (!wall && runStart >= 0)
            {
                const QPoint first = from + step * runStart;
                const int cells = i - runStart;
                Building * piece = new Building(step.x() ? cells * 10 : 10, step.y() ? cells * 10 : 10);
                piece->setPos(first.x() * 10, first.y() * 10);
                scene->addItem(piece);
                for (int k = 0; k < cells; k++)
                    vector[first.x() + step.x() * k][first.y() + step.y() * k]->setTaken(true);
                runStart = -1;
            }
        }
    };
    addRun(outer.topLeft(), QPoint(1, 0), outer.width());
    addRun(QPoint(outer.left(), outer.bottom()), QPoint(1, 0), outer.width());
    addRun(QPoint(outer.left(), outer.top() + 1), QPoint(0, 1), outer.height() - 2);
    addRun(QPoint(outer.right(), outer.top() + 1), QPoint(0, 1), outer.height() - 2);

    for (const QRect & gap : doorGaps)
    {
        Door * door = new Door(gap.width() * 10, gap.height() * 10);
        door->setPos(gap.left() * 10, gap.top() * 10);
        scene->addItem(door);
        doors.append(door);
        doorCells.append(gap);      // left free on the grid: paths go through doors, which can be opened
    }
    for (const QRect & gap : windowGaps)
    {
        WindowPane * window = new WindowPane(gap.width() * 10, gap.height() * 10);
        window->setPos(gap.left() * 10, gap.top() * 10);
        scene->addItem(window);
        for (int x = gap.left(); x <= gap.right(); x++)
            for (int y = gap.top(); y <= gap.bottom(); y++)
                vector[x][y]->setTaken(true);
    }
}

bool Map::isIndoors(QPoint cell) const
{
    for (const QRect & house : houses)
        if (house.contains(cell))
            return true;
    return false;
}

bool Map::isDoorCell(QPoint cell) const
{
    for (const QRect & gap : doorCells)
        if (gap.contains(cell))
            return true;
    return false;
}

void Map::addBuilding(QPointF p)
{
    Building * building = new Building();
    building->setPos(p.x() * 10, p.y() * 10);
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            vector[p.x() + i][p.y() + j]->toggleTaken();

    scene->addItem(building);
}

void Map::addChest(QPointF p)
{
    Chest * chest = new Chest();
    chest->setPos(p.x() * 10, p.y() * 10);
    vector[p.x()][p.y()]->toggleTaken();
    vector[p.x()+1][p.y()]->toggleTaken();
    scene->addItem(chest);
}

void Map::removeChest(Chest * chest)
{
    int x = qRound(chest->x()/10);
    int y = qRound(chest->y()/10);
    vector[x][y]->toggleTaken();
    vector[x+1][y]->toggleTaken();
    delete chest;
}

Map::~Map()
{
    for (QVector<GridElement *> & column : vector)
        qDeleteAll(column);
    delete line1;
    delete line2;
    delete line3;
    delete line4;
}
