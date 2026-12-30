#ifndef BULLET_H
#define BULLET_H

class Hero;
#include <QObject>
#include <QGraphicsRectItem>
#include "core/gameclock.h"
#include "core/gameloop.h"

class Bullet : public QObject, public QGraphicsRectItem
{
    Q_OBJECT
    friend class TestWeapons;

public:
    Bullet(Hero * owner, int damage, double dx, double dy);

    QPointF step() const { return QPointF(dx, dy); }
    int getDamage() { return damage; }
    Hero * getOwner() { return owner; }
    // fired by an Echo: looks real, stops at what it hits, but does nothing to it
    void makePhantom();
    bool isPhantom() const { return phantom; }

private:
    const QGraphicsScene * mainScene;
    double dx;
    double dy;
    const int damage;

    Hero * owner;
    bool phantom = false;
    Ticker moveTicker {GameLoop::Bullets};

private slots:
    void move();
};

#endif // BULLET_H
