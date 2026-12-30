#include "weapons/shooting.h"
#include "characters/hero.h"
#include <QtDebug>

Shooting::Shooting(Hero *owner, Gun *gun, QGraphicsScene *mainScene, bool mainPlayer)
    : mainPlayer(mainPlayer), owner(owner), gun(gun), mainScene(mainScene)
{
    connect(&timer, &GameTimer::timeout, this, &Shooting::shot);
}

void Shooting::start()
{
    if (gun->ammoLoaded() > 0)
    {
        if (!gun->readyToFire())
        {
            owner->setCurrentlyShooting(false);
            return;
        }
        shot();
        if (gun->isAutomatic())
            timer.start(gun->getFireFrequency());
        else
            GameClock::singleShot(200, this, [this](){ owner->setCurrentlyShooting(false); });
    }
    else
    {
        gun->reload();
        GameClock::singleShot(RELOADING_TIME, this, [this](){ owner->setCurrentlyShooting(false); });

        if (mainPlayer)
            emit (owner->ammoChangedReloading());
    }
}

void Shooting::stop()
{
    timer.stop();
}

void Shooting::shot()
{
    lineAngle = owner->lineAngle();
    gun->markFired();
    if (owner->gunENUM() == SHOTGUN)
        for (int i = -4; i <= 4; i+=2)
            createBullet(i);
    else
        createBullet();
    owner->announceAttack(owner->sceneBoundingRect().center());
    owner->makeSound(Sounds::Shot, owner->centre());

    gun->decreaseAmmo();
    if (gun->ammoLoaded() == 0)
    {
        timer.stop();

        if (!mainPlayer)
            gun->reload();
    }

    if (mainPlayer)
        emit (owner->ammoChangedNoReloading());
}

void Shooting::createBullet()
{
    Bullet * bullet = new Bullet(owner, gun->getDamage(), gun->getBulletSpeed()*qCos(qDegreesToRadians(lineAngle)),
                                 -gun->getBulletSpeed()*qSin(qDegreesToRadians(lineAngle)));
    bullet->setPos(owner->x() + 5, owner->y() + 5);
    owner->rememberBullet(bullet->pos(), bullet->step());
    mainScene->addItem(bullet);
}

void Shooting::createBullet(int xy_)
{
    qreal angle = qDegreesToRadians(lineAngle + QRandomGenerator::global()->bounded(-7,7));
    Bullet * bullet = new Bullet(owner, gun->getDamage() + QRandomGenerator::global()->bounded(3),
                                 gun->getBulletSpeed()*qCos(angle), -gun->getBulletSpeed()*qSin(angle));
    bullet->setPos(owner->x() + 5 + xy_, owner->y() + 5 + xy_);
    owner->rememberBullet(bullet->pos(), bullet->step());
    mainScene->addItem(bullet);
}
