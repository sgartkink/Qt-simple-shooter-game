#include "world/building.h"

Building::Building(qreal width, qreal height_)
    : ItemsOnScene(Qt::red, 0, 0, width, height_)
{
    height = 50;
}

Building::~Building()
{

}
