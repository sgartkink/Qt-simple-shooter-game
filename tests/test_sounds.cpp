#include <QtTest>
#include <QKeyEvent>

#include "tests/helpers.h"
#include "world/sounds.h"

// house A: x 1080..1200, y 300..380, door in the bottom wall at x 1130..1150; (700,700) is open ground
class TestSounds : public QObject
{
    Q_OBJECT

private slots:
    void cleanup() { GameClock::reset(); }

    void rangesAndMuffling();
    void countingWallsInBetween();
    void thePlayerHearsWhatItCantSee();
    void wallsMuffleFootsteps();
    void sneakingIsSilentAndSlow();
    void sneakingMovesEveryTick();
    void theBotGoesToCheckWhatItHeard();
    void shotsAndExplosionsCarryFurther();
    void ripplesFadeAndPauseWithTheGame();
    void aRippleIsDrawnInTheDark();

private:
    // the player at `at`, aiming at `aimAt`, with the camera on it
    static Player * ready(World & world, QPointF at, QPointF aimAt);
    static int ripples(World & world, Sounds::Kind kind);
};

Player * TestSounds::ready(World &world, QPointF at, QPointF aimAt)
{
    Player * player = world.player();
    player->start();
    player->setPos(at);
    emit player->posChanged();
    player->updateLineHeroMouse(world.view()->mapFromScene(aimAt));
    return player;
}

int TestSounds::ripples(World &world, Sounds::Kind kind)
{
    int n = 0;
    for (const HeardSounds::Ripple & r : world.view()->getHeardSounds().getRipples())
        if (r.kind == kind)
            n++;
    return n;
}

void TestSounds::rangesAndMuffling()
{
    QVERIFY(Sounds::loudness(Sounds::Footstep, 100, 0) > 0);
    QCOMPARE(Sounds::loudness(Sounds::Footstep, 260, 0), 0.0);
    QVERIFY(Sounds::loudness(Sounds::Footstep, 100, 1) > 0);       // one wall: half as far, 125
    QCOMPARE(Sounds::loudness(Sounds::Footstep, 130, 1), 0.0);
    QCOMPARE(Sounds::loudness(Sounds::Footstep, 70, 2), 0.0);      // two: 62.5
    QVERIFY(Sounds::loudness(Sounds::Shot, 850, 0) > 0);
    QCOMPARE(Sounds::loudness(Sounds::Shot, 950, 0), 0.0);
    QVERIFY(Sounds::loudness(Sounds::Explosion, 2100, 0) > 0);    // across the whole map
    QVERIFY(Sounds::loudness(Sounds::Footstep, 50, 0) > Sounds::loudness(Sounds::Footstep, 150, 0));
    for (int i = 0; i < 200; i++)
    {
        QVERIFY(QLineF(Sounds::blurred(QPointF(500, 500), 100), QPointF(500, 500)).length() <= 15.01);
        QVERIFY(QLineF(Sounds::blurred(QPointF(500, 500), 800), QPointF(500, 500)).length() <= 40.01);
    }
}

void TestSounds::countingWallsInBetween()
{
    World world;
    const FieldOfView & fov = world.mapWidget.getFieldOfView();
    QCOMPARE(fov.wallsBetween(QPointF(600, 600), QPointF(800, 600)), 0);
    QCOMPARE(fov.wallsBetween(QPointF(1060, 325), QPointF(1220, 325)), 2);   // in and out through two walls
    QCOMPARE(fov.wallsBetween(QPointF(1060, 340), QPointF(1220, 340)), 1);   // out through the right window
    QCOMPARE(fov.wallsBetween(QPointF(1140, 420), QPointF(1140, 340)), 1);   // the closed door
    Door * door = nullptr;
    for (Door * d : world.map()->getDoors())
        if (d->pos() == QPointF(1130, 370))
            door = d;
    world.mapWidget.setDoorOpen(door, true);
    QCOMPARE(fov.wallsBetween(QPointF(1140, 420), QPointF(1140, 340)), 0);
}

void TestSounds::thePlayerHearsWhatItCantSee()
{
    World world;
    ready(world, QPointF(700, 700), QPointF(900, 705));    // looking right
    Bot * bot = world.addBot(QPointF(700, 850));         // 150 px below: not in view
    bot->start();
    bot->walked(Hero::FOOTSTEP_EVERY);
    QCOMPARE(ripples(world, Sounds::Footstep), 1);
    const QPointF heard = world.view()->getHeardSounds().getRipples().first().at;
    QVERIFY(QLineF(heard, bot->centre()).length() <= 40);      // roughly there
    QVERIFY(QLineF(heard, bot->centre()).length() <= 0.15 * 150 + 0.01);

    bot->setPos(850, 700);                                // in view: nothing to hear
    bot->walked(Hero::FOOTSTEP_EVERY);
    QCOMPARE(ripples(world, Sounds::Footstep), 1);
    bot->setPos(700, 1000);                               // 300 px: too far
    bot->walked(Hero::FOOTSTEP_EVERY);
    QCOMPARE(ripples(world, Sounds::Footstep), 1);
    bot->walked(Hero::FOOTSTEP_EVERY / 2);                // half a step: no footstep yet
    bot->setPos(700, 850);
    bot->walked(Hero::FOOTSTEP_EVERY / 2);
    QCOMPARE(ripples(world, Sounds::Footstep), 2);
}

void TestSounds::wallsMuffleFootsteps()
{
    // the player inside house A looking up; the bot outside below the closed door
    World world;
    ready(world, QPointF(1135, 335), QPointF(1140, 200));
    Bot * bot = world.addBot(QPointF(1135, 445));         // 110 px, through the door: heard (one wall: 125 px)
    bot->start();
    bot->walked(Hero::FOOTSTEP_EVERY);
    QCOMPARE(ripples(world, Sounds::Footstep), 1);
    bot->setPos(1135, 475);                               // 140 px: not through a wall
    bot->walked(Hero::FOOTSTEP_EVERY);
    QCOMPARE(ripples(world, Sounds::Footstep), 1);
    for (Door * d : world.map()->getDoors())
        if (d->pos() == QPointF(1130, 370))
            world.mapWidget.setDoorOpen(d, true);         // open: heard again (and still out of sight below)
    bot->walked(Hero::FOOTSTEP_EVERY);
    QCOMPARE(ripples(world, Sounds::Footstep), 2);
}

void TestSounds::sneakingIsSilentAndSlow()
{
    World world;
    Player * player = ready(world, QPointF(700, 700), QPointF(900, 705));
    Bot & bot = *world.addBot(QPointF(700, 850));
    bot.start();
    bot.moveTicker.stop();
    bot.lineHeroMouse.setLine(bot.x(), bot.y(), bot.x(), bot.y() + 100);   // looking away, down

    QKeyEvent ctrl(QEvent::KeyPress, Qt::Key_Control, Qt::NoModifier);
    QApplication::sendEvent(&world.mapWidget, &ctrl);
    QVERIFY(player->isSneaking());
    player->setDirectionRight(true);
    runFor(400);
    player->setDirectionRight(false);
    const qreal sneaked = player->x() - 700;
    QVERIFY(!bot.headingToLastSeen);                      // heard nothing
    QKeyEvent ctrlUp(QEvent::KeyRelease, Qt::Key_Control, Qt::NoModifier);
    QApplication::sendEvent(&world.mapWidget, &ctrlUp);
    QVERIFY(!player->isSneaking());

    const qreal from = player->x();
    player->setDirectionRight(true);
    runFor(400);
    player->setDirectionRight(false);
    const qreal walkedNormally = player->x() - from;
    QVERIFY2(sneaked > 0.3 * walkedNormally && sneaked < 0.7 * walkedNormally,
             qPrintable(QString("sneaked %1 px, walked %2 px").arg(sneaked).arg(walkedNormally)));
    QVERIFY(bot.headingToLastSeen);                       // walking normally it heard the player
}

void TestSounds::sneakingMovesEveryTick()
{
    // half speed as 1 px every tick: moving 2 px every other tick stuttered
    World world;
    Player * player = ready(world, QPointF(700, 700), QPointF(900, 705));
    player->setSneaking(true);
    player->setDirectionRight(true);
    for (int i = 0; i < 10; i++)
    {
        const qreal before = player->x();
        static_cast<Hero *>(player)->nextMove();          // one tick (Player's, through Hero, whose friend this is)
        QCOMPARE(player->x(), before + 1);
    }
    player->setDirectionRight(false);
}

void TestSounds::theBotGoesToCheckWhatItHeard()
{
    World world;
    Player * player = ready(world, QPointF(700, 830), QPointF(900, 835));
    Bot & bot = *world.addBot(QPointF(700, 700));
    bot.start();
    bot.moveTicker.stop();
    bot.destinationPoint = QPoint(700, 400);
    bot.lineHeroMouse.setLine(bot.x(), bot.y(), bot.x(), bot.y() - 100);   // looking up, away from the player
    player->walked(Hero::FOOTSTEP_EVERY);
    QVERIFY(bot.headingToLastSeen);
    QVERIFY2(QLineF(QPointF(bot.destinationPoint) + QPointF(5, 5), player->centre()).length() <= 30,
             qPrintable(QString("going to %1,%2").arg(bot.destinationPoint.x()).arg(bot.destinationPoint.y())));
    const qreal before = QLineF(bot.centre(), player->centre()).length();
    for (int i = 0; i < 20; i++)
        bot.nextMove();
    QVERIFY(QLineF(bot.centre(), player->centre()).length() < before);

    // seeing the player it fights instead of following sounds
    World other;
    ready(other, QPointF(900, 700), QPointF(700, 705));
    Bot & b2 = *other.addBot(QPointF(700, 700));
    b2.start();
    b2.moveTicker.stop();
    b2.lineHeroMouse.setLine(b2.x(), b2.y(), b2.x() + 100, b2.y());
    b2.nextMove();                                        // sees it
    QVERIFY(b2.seesTarget);
    b2.headingToLastSeen = false;
    b2.hearSound(QPointF(300, 300));
    QVERIFY(!b2.headingToLastSeen);
}

void TestSounds::shotsAndExplosionsCarryFurther()
{
    World world;
    ready(world, QPointF(700, 700), QPointF(900, 705));
    Bot * bot = world.addBot(QPointF(700, 1300));        // 600 px below: no footsteps from there
    bot->start();
    bot->walked(Hero::FOOTSTEP_EVERY);
    QCOMPARE(ripples(world, Sounds::Footstep), 0);
    bot->getShooting()->start();                          // but a shot is heard
    bot->getShooting()->stop();
    QCOMPARE(ripples(world, Sounds::Shot), 1);
    QVERIFY(QLineF(world.view()->getHeardSounds().getRipples().last().at, bot->centre()).length() <= 40);

    Grenade * grenade = new Grenade(bot, 0, world.view());
    grenade->setPos(100, 100);                            // ~850 px away, off the screen
    world.scene()->addItem(grenade);
    QMetaObject::invokeMethod(grenade, "explode");
    QCOMPARE(ripples(world, Sounds::Explosion), 1);
    runFor(400);
}

void TestSounds::ripplesFadeAndPauseWithTheGame()
{
    World world;
    ready(world, QPointF(700, 700), QPointF(900, 705));
    world.view()->showSound(QPointF(600, 600), Sounds::Footstep, 1);
    GameClock::setPaused(true);
    runFor(HeardSounds::RIPPLE_MS + 200);                 // frozen with the game
    HeardSounds copy = world.view()->getHeardSounds();
    QVERIFY(!copy.isEmpty(GameClock::now()));
    GameClock::setPaused(false);
    runFor(HeardSounds::RIPPLE_MS + 200);
    copy = world.view()->getHeardSounds();
    QVERIFY(copy.isEmpty(GameClock::now()));
}

void TestSounds::aRippleIsDrawnInTheDark()
{
    World world;
    ready(world, QPointF(700, 700), QPointF(900, 705));
    MapView * view = world.view();
    const QPointF at(600, 600);                           // dark: behind the player, out of the near circle
    const QRect around = view->mapFromScene(QRectF(at - QPointF(20, 20), QSizeF(40, 40))).boundingRect();
    auto bright = [&]() {
        const QImage image = view->viewport()->grab().toImage();
        int n = 0;
        for (int x = around.left(); x <= around.right(); x++)
            for (int y = around.top(); y <= around.bottom(); y++)
                if (qGray(image.pixel(x, y)) > 80)
                    n++;
        return n;
    };
    QCOMPARE(bright(), 0);
    view->showSound(at, Sounds::Footstep, 1);
    runFor(200);
    QVERIFY(bright() > 10);
    runFor(HeardSounds::RIPPLE_MS + 100);
    QCOMPARE(bright(), 0);                                // gone again
}

int runTestSounds(int argc, char *argv[])
{
    TestSounds test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_sounds.moc"
