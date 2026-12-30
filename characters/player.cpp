#include "characters/player.h"
#include "core/global_consts.h"
#include "world/mapwidget.h"

Player::Player(QGraphicsView *mapView, MapWidget *mapWidget)
    : Hero(mapWidget, Qt::blue, 0, 0, 10, 10), mapView(mapView)
{
    shooting = new Shooting(this, currentGun, mapWidget->getScene(), true);
    heroStats.setName("player");
    showAsDead(true);       // until start() (the countdown at the start of a game) it waits like for a respawn
}

void Player::updateLineHeroMouse(QPoint mousePoint)
{
    savedMousePoint = mousePoint;
    mappedPoint = mapView->mapToScene(mousePoint);

    lineHeroMouse.setLine(x() + size/2, y() + size/2, mappedPoint.x(), mappedPoint.y());
    setRotation(-1 * lineHeroMouse.angle());

    emit viewChanged();
}

void Player::nextMove()
{
    // sneaking: half speed as 1 px every tick (not 2 px every other one, which stuttered)
    const int step = sneaking ? 1 : 2;
    if (directionUp)
        changePosAndUpdateLine(0, -step);
    if (directionRight)
        changePosAndUpdateLine(step, 0);
    if (directionDown)
        changePosAndUpdateLine(0, step);
    if (directionLeft)
        changePosAndUpdateLine(-step, 0);
}

void Player::changePosAndUpdateLine(int x_, int y_)
{
    // the two leading corners just past the step, and the map's edges
    if (x_ < 0 && x() + x_ >= 0)
        checkCorners(x_, 0, x_, size, x_, 0);
    else if (x_ > 0 && x() + x_ <= MAP_SIZE_X_FULL-size)
        checkCorners(size + x_, 0, size + x_, size, x_, 0);
    else if (y_ < 0 && y() + y_ >= 0)
        checkCorners(0, y_, size, y_, 0, y_);
    else if (y_ > 0 && y() + y_ <= MAP_SIZE_Y_FULL-size)
        checkCorners(0, size + y_, size, size + y_, 0, y_);
}

void Player::checkCorners(int addToX_corner1, int addToY_corner1, int addToX_corner2, int addToY_corner2, int x_, int y_)
{
    if (!isBlockedAt(x() + addToX_corner1, y() + addToY_corner1) && !isBlockedAt(x() + addToX_corner2, y() + addToY_corner2))
        newMove(x_,y_);
}

void Player::newMove(int x_, int y_)
{
    setPos(x() + x_, y() + y_);
    walked(qAbs(x_) + qAbs(y_));
    updateLineHeroMouse(savedMousePoint);

    emit (posChanged());
}

void Player::showAsDead(bool dead)
{
    Hero::showAsDead(dead);
    if (dead)
    {
        setPen(QPen(Qt::darkGray, 1));
        setBrush(QColor(0, 0, 0, 90));
    }
    else
        setBrush(Qt::NoBrush);
}

void Player::jumped()
{
    mapWidget->exitScope();
    mapWidget->showPlayerPlace();           // the screen first: what is under the cursor depends on it
    updateLineHeroMouse(savedMousePoint);
}

void Player::death()
{
    if (throwingGrenade)
        mapWidget->stopThrowingGrenade();

    resetHero();

    mapWidget->showCountdown("Back in:", TIME_RETURN_TO_LIFE/1000);
}
