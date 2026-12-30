#include "weapons/bullet.h"
#include "world/itemsonscene.h"
#include "characters/player.h"
#include "characters/bot.h"
#include "characters/echo.h"
#include "core/global_consts.h"

Bullet::Bullet(Hero *owner, int damage, double dx, double dy)
    : QGraphicsRectItem(0, 0, 4, 2), mainScene(owner->getScene()), dx(dx), dy(dy), damage(damage), owner(owner)
{
    setTransformOriginPoint(2, 1);
    setRotation(-1 * owner->lineAngle());
    connect(&moveTicker, &Ticker::tick, this, &Bullet::move);
    moveTicker.start();
}

void Bullet::makePhantom()
{
    phantom = true;
    setRotation(-QLineF(0, 0, dx, dy).angle());     // its own way, not where the owner aims now
}

void Bullet::move()
{
    setPos(x() + dx, y() + dy);

    // the whole rotated bullet against every item it touches, so an explosion or another bullet on top can't hide a target
    for (QGraphicsItem * item : collidingItems())
    {
        ItemsOnScene * target = dynamic_cast<ItemsOnScene *>(item);
        if (!target || target == owner || !target->stopsBullets())     // windows and open doors let it through
            continue;

        if (Echo * echo = dynamic_cast<Echo *>(target))
        {
            if (echo->getOwner() == owner)      // a hero's shots (and its echo's own) pass through its echo
                continue;
            if (!phantom)
                echo->attackItem(damage, owner);
        }
        else if (Hero * hero = dynamic_cast<Hero *>(target))
        {
            if (!phantom)
            {
                const QPointF at = sceneBoundingRect().center();
                hero->attackItem(damage, owner);
                owner->landedHit(hero, at);
            }
        }
        delete this;
        return;
    }

    if (x() < 0 || x() > MAP_SIZE_X_FULL || y() < 0 || y() > MAP_SIZE_Y_FULL)
        delete this;
}
