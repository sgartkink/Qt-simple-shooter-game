#include "characters/hero.h"
#include "world/mapwidget.h"
#include <QtDebug>
Hero::Hero(MapWidget *mapWidget, Qt::GlobalColor color, qreal x, qreal y, qreal width, qreal height, QGraphicsItem *parent)
    : ItemsOnScene(color, x, y, width, height, parent), mapWidget(mapWidget), scene(mapWidget->getScene()), heroColor(color)
{
    setTransformOriginPoint(size/2, size/2);

    currentGun = &rifle;
    currentGunENUM = RIFLE;
    ItemsOnScene::height = 10;      // not the constructor's `height` parameter (the rectangle's), which hides it

    changeColor(Qt::white);

    connect(&moveTicker, &Ticker::tick, this, &Hero::nextMove);     // virtual: Player's or Bot's
    connect(&moveTicker, &Ticker::tick, this, &Hero::rememberMoment);
}

void Hero::attackItem(int damage, Hero *owner)
{
    if (alive)
    {
        armor -= damage;
        mapWidget->heroHurt(this, damage);
        heroAttacked(owner);
    }
}

void Hero::landedHit(Hero *target, QPointF at)
{
    mapWidget->heroLandedHit(this, target, at);
}

void Hero::makeSound(Sounds::Kind kind, QPointF at)
{
    mapWidget->heroMadeSound(this, at, kind);
}

void Hero::walked(qreal px)
{
    if (sneaking)
        return;
    walkedSinceFootstep += px;
    if (walkedSinceFootstep >= FOOTSTEP_EVERY)
    {
        walkedSinceFootstep = 0;
        moment.footstep = true;
        makeSound(Sounds::Footstep, centre());
    }
}

void Hero::setScope(bool on, QPointF offset)
{
    scoped = on;
    viewOffset = on ? offset : QPointF();
}

void Hero::announceAttack(QPointF origin)
{
    mapWidget->heroAttacked(this, origin);
}

void Hero::showAsDead(bool dead)
{
    changeColor(dead ? Qt::white : heroColor);
}

void Hero::start()
{
    showAsDead(false);
    moveTicker.start();
    alive = true;
}

void Hero::heroAttacked(Hero *owner)
{
    emit (armorChanged());

    if (armor < 0)
    {
        hp += armor;
        armor = 0;
        emit (hpChanged());
        emit (armorChanged());
        checkIfStillExist(owner);
    }
}

void Hero::checkIfStillExist(Hero *owner)
{
    if (hp <= 0)
    {
        death();

        if (owner && owner != this)
            owner->addKill();
        mapWidget->heroKilled(this, owner);
    }
}

void Hero::resetHero()
{
    hp = 10;
    armor = 10;
    grenades = 3;
    alive = false;
    moveTicker.stop();
    stopShooting();
    forgetMoments();
    resetGuns();
    heroStats.increaseDeath();
    randNewPos();
    showAsDead(true);
    setScope(false);
    emit (died());

    GameClock::singleShot(TIME_RETURN_TO_LIFE, this, [this]()
    {
        this->start();
    });
}

void Hero::randNewPos()
{
    QPoint p = mapWidget->randNewFreePos();
    setPos(p.x() * 10, p.y() * 10);

    emit posChanged();
    emit hpChanged();
    emit grenadesChanged();
    emit armorChanged();
    emit ammoChangedNoReloading();
}

void Hero::addKill()
{
    heroStats.increaseKills();
}

void Hero::setCurrentGun(int gun_)
{
    switch (gun_)
    {
    case PISTOL:
        changeCurrentGun(pistol, PISTOL);
        break;
    case RIFLE:
        changeCurrentGun(rifle, RIFLE);
        break;
    case SHOTGUN:
        changeCurrentGun(shotgun, SHOTGUN);
        break;
    case SNIPER:
        changeCurrentGun(sniper, SNIPER);
        break;
    }
}

void Hero::changeCurrentGun(Gun &newGun, guns newGunENUM)
{
    currentGun = &newGun;
    currentGunENUM = newGunENUM;
    shooting->setGun(currentGun);
}

void Hero::addGrenades(int grenades_)
{
    addValue(grenades, grenades_, MAX_GRENADES);
    emit (grenadesChanged());
}

void Hero::addHP(int hp_)
{
    addValue(hp, hp_, MAX_HP);
    emit (hpChanged());
}

void Hero::addArmor(int armor_)
{
    addValue(armor, armor_, MAX_ARMOR);
    emit (armorChanged());
}

void Hero::addAmmo(int ammo)
{
    currentGun->addAmmo(ammo);
    emit (ammoChangedNoReloading());
}

void Hero::addValue(int &valueChanged, int &valueAdded, const int valueMax)
{
    if (valueChanged + valueAdded > valueMax)
        valueChanged = valueMax;
    else
        valueChanged += valueAdded;
}

bool Hero::isBlockedAt(qreal x_, qreal y_)
{
    // check every item at the point, not just the topmost one: an explosion or bullet on top must not hide a wall
    for (QGraphicsItem * item : scene->items(QPointF(x_, y_)))
        if (ItemsOnScene * thing = dynamic_cast<ItemsOnScene *>(item))
            if (item != this && thing->blocksWalking())      // not an open door
                return true;
    return false;
}

void Hero::resetGuns()
{
    for (Gun * g : heroGuns)
        g->reset();
}

void Hero::refillCurrentLoadedAmmo()
{
    currentGun->refillCurrentLoadedAmmo();
    emit (ammoChangedNoReloading());
}

void Hero::refillCurrentOwnedAmmo()
{
    currentGun->refillCurrentOwnedAmmo();
    emit (ammoChangedNoReloading());
}

Grenade * Hero::throwGrenade(double addedVelocity, MapView *mapView)
{
    Grenade * grenade = new Grenade(this, addedVelocity, mapView);
    grenade->setPos(x() + 5, y() + 5);
    scene->addItem(grenade);
    grenades--;
    emit (grenadesChanged());
    return grenade;
}

void Hero::startShooting()
{
    if (!currentGun->isReloading() && !throwingGrenade && alive)
    {
        currentlyShooting = true;
        shooting->start();
    }
}

void Hero::stopShooting()
{
    currentlyShooting = false;
    shooting->stop();
}

void Hero::rememberBullet(QPointF from, QPointF step)
{
    moment.bullets.append({from, step});
}

void Hero::rememberMoment()
{
    moment.pos = pos();
    moment.rotation = rotation();
    moments.push_back(moment);
    if (moments.size() > size_t(ECHO_MOVES))
        moments.pop_front();
    moment = EchoMoment();
}

void Hero::forgetMoments()
{
    moments.clear();
    moment = EchoMoment();
    if (echo)
    {
        echo->vanish();
        emit echoChanged();
    }
}

int Hero::echoMsLeft() const
{
    return int(qMax<qint64>(0, echoReadyAt - GameClock::now()));
}

bool Hero::canCallEcho() const
{
    return alive && !echo && echoMsLeft() == 0 && moments.size() >= size_t(ECHO_MIN_MOVES);
}

bool Hero::fitsAt(QPointF pos)
{
    // it has stood there before, but a door may have been closed or a chest put there since, or someone stands there
    for (QPointF corner : {QPointF(1, 1), QPointF(size - 1, 1), QPointF(1, size - 1), QPointF(size - 1, size - 1)})
        if (isBlockedAt(pos.x() + corner.x(), pos.y() + corner.y()))
            return false;
    return true;
}

bool Hero::useEcho()
{
    if (alive && echo)
    {
        const QPointF there = echo->pos();
        if (!fitsAt(there))
            return false;
        Echo::showRing(scene, centre());
        echo->vanish();
        setPos(there);
        jumped();
        emit posChanged();
        emit echoChanged();
        return true;
    }
    if (!canCallEcho())
        return false;
    echo = new Echo(this, mapWidget, heroColor, moments);
    scene->addItem(echo);
    echoReadyAt = GameClock::now() + ECHO_COOLDOWN_MS;
    emit echoChanged();
    return true;
}

Hero::~Hero()
{
    delete echo.data();
    delete shooting;
}
