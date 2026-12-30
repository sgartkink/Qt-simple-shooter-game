#include <QtTest>
#include <QKeyEvent>
#include <QPointer>

#include "tests/helpers.h"
#include "world/door.h"
#include "world/windowpane.h"

// House A: cells (108,30) 12×8, i.e. x 1080..1200, y 300..380, walls 10 px thick, the inside x 1090..1190, y 310..370.
// A door in the bottom wall (x 1130..1150, y 370..380), windows in the top wall (x 1100..1120 and 1160..1180,
// y 300..310) and in the right wall (x 1190..1200, y 330..350).
class TestHouses : public QObject
{
    Q_OBJECT

private slots:
    void cleanup() { GameClock::reset(); }

    void theGrid();
    void closedDoorsAndWindowsBlockWalkingOpenDoorsDont();
    void eOpensAndClosesTheNearestDoor();
    void seeingThroughWindowsAndOpenDoorsOnly();
    void bulletsGoThroughWindowsAndOpenDoors();
    void grenadesFlyOverTheWallsAndThroughWindowsAboveTheSill();
    void heroesNeverRespawnIndoorsChestsMay();
    void theBotWalksInOpeningTheDoor();
    void theBotShootsThroughWindowsNotClosedDoors();

private:
    static Door * doorA(World & world);
    static void key(QWidget * widget, int key);
    static QPointF walk(Player * player, QPointF start, void (Hero::*direction)(bool), int ms);
};

static const QRectF INSIDE_A(1090, 310, 100, 60);

Door * TestHouses::doorA(World &world)
{
    for (Door * door : world.map()->getDoors())
        if (door->pos() == QPointF(1130, 370))
            return door;
    return nullptr;
}

void TestHouses::key(QWidget *widget, int key)
{
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
    QApplication::sendEvent(widget, &event);
}

QPointF TestHouses::walk(Player *player, QPointF start, void (Hero::*direction)(bool), int ms)
{
    player->setPos(start);
    (player->*direction)(true);
    runFor(ms);
    (player->*direction)(false);
    return player->pos();
}

void TestHouses::theGrid()
{
    World world;
    Map * map = world.map();
    QCOMPARE(map->getHouses().size(), 6);
    QVERIFY(doorA(world) && !doorA(world)->isOpen());
    QVERIFY(map->checkIfPointIsTaken(QPoint(108, 30)));   // a wall corner
    QVERIFY(map->checkIfPointIsTaken(QPoint(110, 30)));   // a window
    QVERIFY(!map->checkIfPointIsTaken(QPoint(113, 37)));  // the doorway: routes go through it
    QVERIFY(map->isDoorCell(QPoint(114, 37)));
    QVERIFY(!map->checkIfPointIsTaken(QPoint(112, 33)));  // inside
    QVERIFY(map->isIndoors(QPoint(112, 33)));
    QVERIFY(!map->isIndoors(QPoint(112, 40)));
    // every house: walls on its edge, free inside
    for (const QRect & house : map->getHouses())
    {
        QVERIFY(map->checkIfPointIsTaken(house.topLeft()));
        QVERIFY(!map->checkIfPointIsTaken(house.center()));
    }
}

void TestHouses::closedDoorsAndWindowsBlockWalkingOpenDoorsDont()
{
    World world;
    Player * player = world.player();
    player->start();
    QVERIFY(walk(player, QPointF(1135, 400), &Hero::setDirectionUp, 400).y() >= 380);         // the closed door
    QVERIFY(walk(player, QPointF(1210, 335), &Hero::setDirectionLeft, 300).x() >= 1200);       // a window
    QVERIFY(walk(player, QPointF(1060, 335), &Hero::setDirectionRight, 300).x() + 10 <= 1080); // a wall
    world.mapWidget.setDoorOpen(doorA(world), true);
    const QPointF in = walk(player, QPointF(1135, 400), &Hero::setDirectionUp, 600);     // well inside: 400 ms would just do
    QVERIFY2(INSIDE_A.contains(QRectF(in, QSizeF(10, 10))), qPrintable(QString("at %1,%2").arg(in.x()).arg(in.y())));
}

void TestHouses::eOpensAndClosesTheNearestDoor()
{
    World world;
    Player * player = world.player();
    player->start();
    Door * door = doorA(world);
    player->setPos(1135, 385);                            // just below the door
    key(&world.mapWidget, Qt::Key_E);
    QVERIFY(door->isOpen());
    key(&world.mapWidget, Qt::Key_E);
    QVERIFY(!door->isOpen());

    player->setPos(1135, 460);                            // too far
    key(&world.mapWidget, Qt::Key_E);
    QVERIFY(!door->isOpen());

    world.mapWidget.setDoorOpen(door, true);
    player->setPos(1135, 371);                            // standing in the doorway: it can't close on the player
    key(&world.mapWidget, Qt::Key_E);
    QVERIFY(door->isOpen());

    player->setPos(1135, 385);                            // out of the doorway first
    world.mapWidget.setDoorOpen(door, false);
    QVERIFY(!door->isOpen());
    world.map()->addChest(QPointF(112, 40));              // a chest within reach comes first
    key(&world.mapWidget, Qt::Key_E);
    QCOMPARE(chestsIn(world.scene()), 0);
    QVERIFY(!door->isOpen());
    key(&world.mapWidget, Qt::Key_E);                     // then the door
    QVERIFY(door->isOpen());
}

void TestHouses::seeingThroughWindowsAndOpenDoorsOnly()
{
    World world;
    const FieldOfView & fov = world.mapWidget.getFieldOfView();
    const QPointF belowDoor(1140, 420), inside(1140, 340);
    QVERIFY(!fov.canSee(belowDoor, 90, inside));          // closed door
    world.mapWidget.setDoorOpen(doorA(world), true);
    QVERIFY(fov.canSee(belowDoor, 90, inside));           // open
    world.mapWidget.setDoorOpen(doorA(world), false);
    QVERIFY(!fov.canSee(belowDoor, 90, inside));          // closed again (the walls are cached)

    QVERIFY(fov.canSee(QPointF(1110, 260), 270, QPointF(1110, 340)));    // through the top window
    QVERIFY(!fov.canSee(QPointF(1060, 340), 0, QPointF(1120, 340)));     // not through the left wall
    QVERIFY(fov.canSee(QPointF(1150, 340), 180, QPointF(1100, 340)));    // inside it is open
    QVERIFY(fov.canSee(QPointF(1150, 340), 0, QPointF(1260, 340)));      // and out through the right window
}

void TestHouses::bulletsGoThroughWindowsAndOpenDoors()
{
    World world;
    world.player()->setPos(100, 1400);
    Bot * shooter = world.addBot(QPointF(700, 700));
    auto fire = [&](QPointF from, qreal dy) {
        QPointer<Bullet> bullet = new Bullet(shooter, 1, 0, dy);
        bullet->setPos(from);
        world.scene()->addItem(bullet);
        return bullet;
    };
    QPointer<Bullet> throughWindow = fire(QPointF(1109, 280), 5);
    runFor(120);                                          // ~60 px: past the window, inside
    QVERIFY(throughWindow && throughWindow->y() > 310);
    runFor(300);
    QVERIFY(!throughWindow);                              // then stopped by the bottom wall

    QPointer<Bullet> atDoor = fire(QPointF(1139, 420), -5);
    runFor(150);
    QVERIFY(!atDoor);                                     // the closed door stops it
    world.mapWidget.setDoorOpen(doorA(world), true);
    QPointer<Bullet> throughDoor = fire(QPointF(1139, 420), -5);
    runFor(150);
    QVERIFY(throughDoor && throughDoor->y() < 370);       // inside
    delete throughDoor;
}

void TestHouses::grenadesFlyOverTheWallsAndThroughWindowsAboveTheSill()
{
    // a grenade stepped by hand, with its height set by when it was thrown
    World world;
    auto grenadeAt = [&](QPointF at, double power, qint64 msAgo, qreal dx, qreal dy) {
        Grenade * g = new Grenade(world.player(), power);
        g->moveTicker.stop();
        world.scene()->addItem(g);
        g->setPos(at);
        g->thrownAt = GameClock::now() - msAgo;
        g->dx = dx;
        g->dy = dy;
        return g;
    };
    // strong and high (~100): over the left wall (x 1080..1090) into the house, as it has no roof
    Grenade * high = grenadeAt(QPointF(1070, 335), 100, 1500, 1, 0);
    for (int i = 0; i < 40; i++)
        high->move();
    QVERIFY2(high->x() > 1095, qPrintable(QString::number(high->x())));
    // low (10): bounces off the same wall
    Grenade * low = grenadeAt(QPointF(1070, 335), 0, 0, 1, 0);
    for (int i = 0; i < 40; i++)
        low->move();
    QVERIFY(low->x() < 1080);
    // a weak one at ~30, through the top window (sill at 10)
    Grenade * overSill = grenadeAt(QPointF(1108, 290), 0, 600, 0, 1);
    for (int i = 0; i < 30; i++)
        overSill->move();
    QVERIFY2(overSill->y() > 310, qPrintable(QString::number(overSill->y())));
    // almost down (~3): bounces off the sill
    Grenade * underSill = grenadeAt(QPointF(1108, 290), 0, 2150, 0, 1);
    for (int i = 0; i < 30; i++)
        underSill->move();
    QVERIFY(underSill->y() < 300);
    // the closed door is a wall; the open one isn't
    Grenade * atDoor = grenadeAt(QPointF(1138, 390), 0, 600, 0, -1);
    for (int i = 0; i < 30; i++)
        atDoor->move();
    QVERIFY(atDoor->y() > 380);
    world.mapWidget.setDoorOpen(doorA(world), true);
    Grenade * throughDoor = grenadeAt(QPointF(1138, 390), 0, 600, 0, -1);
    for (int i = 0; i < 30; i++)
        throughDoor->move();
    QVERIFY(throughDoor->y() < 370);
}

void TestHouses::heroesNeverRespawnIndoorsChestsMay()
{
    World world;
    Map * map = world.map();
    int chestsIndoors = 0;
    for (int i = 0; i < 3000; i++)
    {
        const QPoint hero = world.mapWidget.randNewFreePos();
        QVERIFY(!map->isIndoors(hero) && !map->isIndoors(hero + QPoint(1, 0)));
        const QPoint chest = world.mapWidget.randNewChestPos();
        QVERIFY(!map->isDoorCell(chest) && !map->isDoorCell(chest + QPoint(1, 0)));
        QVERIFY(!map->checkIfPointIsTaken(chest) && !map->checkIfPointIsTaken(chest + QPoint(1, 0)));
        if (map->isIndoors(chest))
            chestsIndoors++;
    }
    QVERIFY2(chestsIndoors > 0, "no chest ever indoors");   // ~2% of the map is indoors: ~60 expected
}

void TestHouses::theBotWalksInOpeningTheDoor()
{
    World world;
    world.player()->setPos(100, 1400);
    Bot & bot = *world.addBot(QPointF(1135, 430));
    bot.destinationPoint = QPoint(1140, 330);             // (not started: driven one tick at a time)             // inside, behind the closed door
    bot.lineHeroMouse.setLine(bot.x(), bot.y(), bot.x(), bot.y() - 100);
    const QRectF outer(1080, 300, 120, 80);
    int ticks = 0;
    for (; ticks < 400 && !INSIDE_A.contains(QRectF(bot.pos(), QSizeF(10, 10))); ticks++)
    {
        bot.nextMove();
        for (QGraphicsItem * item : world.scene()->items(QRectF(bot.x() + 1, bot.y() + 1, 8, 8)))
            QVERIFY2(!dynamic_cast<Building *>(item) && !dynamic_cast<WindowPane *>(item),
                     qPrintable(QString("in a wall at tick %1: %2,%3").arg(ticks).arg(bot.x()).arg(bot.y())));
    }
    QVERIFY2(INSIDE_A.contains(QRectF(bot.pos(), QSizeF(10, 10))), qPrintable(QString("at %1,%2").arg(bot.x()).arg(bot.y())));
    QVERIFY(doorA(world)->isOpen());
}

void TestHouses::theBotShootsThroughWindowsNotClosedDoors()
{
    World world;
    Player * player = world.player();
    Bot & bot = *world.addBot(QPointF(1135, 420));
    player->setPos(1135, 335);                            // inside
    bot.targetAttack = player;
    QVERIFY(bot.checkIfItemsBetweenBotAndTarget());      // the closed door
    world.mapWidget.setDoorOpen(doorA(world), true);
    QVERIFY(!bot.checkIfItemsBetweenBotAndTarget());
    bot.setPos(1105, 250);                                // above the top window
    player->setPos(1105, 335);
    QVERIFY(!bot.checkIfItemsBetweenBotAndTarget());
    bot.setPos(1050, 335);                                // left of the wall
    QVERIFY(bot.checkIfItemsBetweenBotAndTarget());
    bot.targetAttack = nullptr;
}

int runTestHouses(int argc, char *argv[])
{
    TestHouses test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_houses.moc"
