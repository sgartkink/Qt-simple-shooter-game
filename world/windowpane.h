#ifndef WINDOWPANE_H
#define WINDOWPANE_H

#include "world/itemsonscene.h"

// a window in a house's wall: you can see and shoot through it but not walk through it. Grenades fly through only
// above its sill (it is 10 high, the wall 50).
class WindowPane : public ItemsOnScene
{
public:
    WindowPane(qreal width, qreal height);

    void attackItem([[maybe_unused]] int damage = 0, [[maybe_unused]] Hero * owner = nullptr) override {}
    bool stopsBullets() const override { return false; }
};

#endif // WINDOWPANE_H
