#ifndef BUILDING_H
#define BUILDING_H

#include "world/itemsonscene.h"

class Building : public ItemsOnScene
{
public:
    // a solid block (40×40 by default) or a piece of a house's wall
    Building(qreal width = 40, qreal height = 40);
    virtual ~Building();

    virtual void attackItem([[maybe_unused]]int damage = 0, [[maybe_unused]]Hero * owner = nullptr) {}
};

#endif // BUILDING_H
