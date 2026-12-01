#ifndef MAP_H
#define MAP_H

#include <QGraphicsScene>
#include <QGraphicsLineItem>
#include <QVector>

#include "world/gridelement.h"
#include "world/building.h"
#include "world/chest.h"
#include "world/door.h"
#include "world/windowpane.h"

class Map
{
public:
    explicit Map(QGraphicsScene * scene = nullptr);
    ~Map();

    GridElement * getGridElement(int x, int y) { return vector[x][y]; }
    bool checkIfPointIsTaken(QPoint center) { return vector[center.x()][center.y()]->isTaken() == true ? true : false; }
    void togglePoint(QPoint p) { vector[p.x()][p.y()]->toggleTaken(); }

    void addChest(QPointF p);
    void removeChest(Chest * chest);

    // houses you can walk into: walls one cell thick, doors and windows in them, an open top
    bool isIndoors(QPoint cell) const;      // inside a house's outer walls (walls included)
    bool isDoorCell(QPoint cell) const;
    const QVector<QRect> & getHouses() const { return houses; }     // outer rectangles, in cells
    const QVector<Door *> & getDoors() const { return doors; }

private:
    QGraphicsScene * scene;
    QGraphicsLineItem * line1;
    QGraphicsLineItem * line2;
    QGraphicsLineItem * line3;
    QGraphicsLineItem * line4;

    QVector<QVector<GridElement *>> vector;

    QVector<QRect> houses;
    QVector<QRect> doorCells;
    QVector<Door *> doors;

    void addBuilding(QPointF p);
    // outer: the whole house in cells; doors and windows: 2-cell gaps in its walls, in cells
    void addHouse(QRect outer, const QVector<QRect> & doorGaps, const QVector<QRect> & windowGaps);
};

#endif // MAP_H
