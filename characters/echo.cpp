#include "characters/echo.h"

#include <QGraphicsEllipseItem>
#include <QGraphicsScene>
#include <QVariantAnimation>

#include "characters/hero.h"
#include "core/gameclock.h"
#include "weapons/bullet.h"
#include "world/mapwidget.h"

namespace
{
    // a violet circle growing and fading; a scene item, so only seen where the player can see
    class Ring : public QObject, public QGraphicsEllipseItem
    {
    public:
        Ring()
        {
            QVariantAnimation * animation = new QVariantAnimation(this);
            animation->setDuration(400);
            animation->setStartValue(0.0);
            animation->setEndValue(1.0);
            connect(animation, &QVariantAnimation::valueChanged, this, [this](const QVariant & value)
            {
                const qreal t = value.toReal(), radius = 5 + 20 * t;
                setRect(-radius, -radius, 2 * radius, 2 * radius);
                setPen(QPen(QColor(140, 60, 220, int(255 * (1 - t))), 2));
            });
            connect(animation, &QVariantAnimation::finished, this, &QObject::deleteLater);
            animation->start();
            GameClock::track(animation);
        }
    };
}

Echo::Echo(Hero *owner, MapWidget *mapWidget, Qt::GlobalColor color, const std::deque<EchoMoment> &moments)
    : ItemsOnScene(color, 0, 0, 10, 10), owner(owner), mapWidget(mapWidget), moments(moments),
      moveTicker(GameLoop::Heroes, 2)       // as often as heroes move
{
    height = -1;                            // grenades never bounce off it, not even on the ground
    setTransformOriginPoint(5, 5);
    setPos(this->moments.front().pos);
    setRotation(this->moments.front().rotation);
    connect(&moveTicker, &Ticker::tick, this, &Echo::step);
    moveTicker.start();
}

void Echo::step()
{
    if (next >= moments.size())
    {
        vanish();
        return;
    }
    show(moments[next++]);
}

void Echo::show(const EchoMoment &moment)
{
    setPos(moment.pos);
    setRotation(moment.rotation);
    if (moment.footstep)
        mapWidget->heroMadeSound(owner, centre(), Sounds::Footstep);
    if (moment.bullets.isEmpty())
        return;
    for (const EchoMoment::Shot & shot : moment.bullets)
    {
        Bullet * bullet = new Bullet(owner, 0, shot.step.x(), shot.step.y());
        bullet->makePhantom();
        bullet->setPos(shot.from);
        scene()->addItem(bullet);
    }
    mapWidget->heroAttacked(owner, centre());
    mapWidget->heroMadeSound(owner, centre(), Sounds::Shot);
}

void Echo::attackItem(int, Hero *)
{
    vanish();
}

void Echo::vanish()
{
    showRing(scene(), centre());
    delete this;
}

void Echo::showRing(QGraphicsScene *scene, QPointF at)
{
    Ring * ring = new Ring();
    ring->setPos(at);
    scene->addItem(ring);
}
