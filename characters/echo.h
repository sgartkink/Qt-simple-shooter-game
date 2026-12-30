#ifndef ECHO_H
#define ECHO_H

#include <QObject>
#include <QVector>
#include <QPointF>

#include <deque>

#include "core/gameloop.h"
#include "world/itemsonscene.h"

class Hero;
class MapWidget;

// What a hero did in one of its moves, remembered so an Echo can repeat it.
struct EchoMoment
{
    struct Shot
    {
        QPointF from;           // where the bullet started
        QPointF step;           // how far it flies each GameLoop step
    };

    QPointF pos;
    qreal rotation = 0;
    bool footstep = false;
    QVector<Shot> bullets;      // all fired by one shot (the shotgun: 5)
};

// A hero's echo: it appears where the hero was a few seconds ago and repeats everything it did since: walks, aims,
// makes its footsteps and fires shots that look and sound real but hurt nobody. To everyone else it looks exactly
// like the hero. One hit shatters it; otherwise it ends where the hero was when it called it. It blocks nothing.
class Echo : public QObject, public ItemsOnScene
{
    Q_OBJECT
    friend class TestEcho;
public:
    Echo(Hero * owner, MapWidget * mapWidget, Qt::GlobalColor color, const std::deque<EchoMoment> & moments);

    Hero * getOwner() const { return owner; }
    QPointF centre() const { return sceneBoundingRect().center(); }
    qreal timeLeft() const { return 1 - qreal(next) / moments.size(); }     // 1 at the start, 0 at the end

    void attackItem(int damage = 0, Hero * attacker = nullptr) override;    // shatters it
    bool blocksWalking() const override { return false; }

    void vanish();              // with a ring where it was; deletes it
    static void showRing(QGraphicsScene * scene, QPointF at);

private:
    Hero * owner;
    MapWidget * mapWidget;
    const std::deque<EchoMoment> moments;
    size_t next = 0;
    Ticker moveTicker;

    void step();
    void show(const EchoMoment & moment);
};

#endif // ECHO_H
