#ifndef PLAYER_H
#define PLAYER_H

#include <QGraphicsView>

#include "characters/hero.h"

class Player : public Hero
{

public:
    Player(QGraphicsView * mapView, MapWidget * mapWidget);

public slots:
    void updateLineHeroMouse(QPoint mousePoint);

protected slots:
    virtual void nextMove();

private:
    const QGraphicsView * mapView;

    QPoint savedMousePoint;
    QPointF mappedPoint;

    void changePosAndUpdateLine(int x_, int y_);
    void checkCorners(int addToX_corner1, int addToY_corner1, int addToX_corner2, int addToY_corner2, int x_, int y_);
    void newMove(int x_, int y_);

    virtual void death();
    void jumped() override;
    // waiting to come back: a filled grey square, so the player sees where it will appear
    void showAsDead(bool dead) override;
};

#endif // PLAYER_H
