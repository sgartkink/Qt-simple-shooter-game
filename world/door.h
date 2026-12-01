#ifndef DOOR_H
#define DOOR_H

#include "world/itemsonscene.h"

// a door in a house's wall (E opens and closes it). Closed it is part of the wall: it blocks walking, the view,
// bullets and grenades. Open it is only drawn, and nothing stops at it.
class Door : public ItemsOnScene
{
public:
    Door(qreal width, qreal height);

    void attackItem([[maybe_unused]] int damage = 0, [[maybe_unused]] Hero * owner = nullptr) override {}
    bool blocksWalking() const override { return !open; }
    bool stopsBullets() const override { return !open; }

    bool isOpen() const { return open; }
    void setOpen(bool open_);
    // a door can't close on someone standing in the doorway
    bool canClose() const;

private:
    bool open = false;
};

#endif // DOOR_H
