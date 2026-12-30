#include <QtTest>
#include <QPointer>

#include "tests/helpers.h"
#include "characters/echo.h"

// (700,700) is open ground. Histories are written by hand (walked) so tests needn't walk for seconds.
class TestEcho : public QObject
{
    Q_OBJECT

private slots:
    void repeatsWhatTheHeroDid();
    void itsShotsHurtNobody();
    void swapsPlaces();
    void refusesWhenItCannot();
    void aHitShattersIt();
    void aGrenadeShattersItEvenIfTheHeroDies();
    void deathEndsIt();
    void pausingFreezesIt();
    void theBarAndTheKey();
    void theBotTakesItForThePlayer();
    void theBotCallsOneWhenHurt();
    void theBotEscapesWhenBadlyHurt();

private:
    // alive at `to`, having walked there from `from` over the last ECHO_MOVES moves
    static void walked(Hero * hero, QPointF from, QPointF to)
    {
        hero->start();
        hero->moments.clear();
        for (int i = 1; i <= Hero::ECHO_MOVES; i++)
        {
            hero->setPos(from + (to - from) * i / Hero::ECHO_MOVES);
            hero->rememberMoment();
        }
        emit hero->posChanged();
    }
    static int bullets(World & world)
    {
        int n = 0;
        for (QGraphicsItem * item : world.scene()->items())
            n += dynamic_cast<Bullet *>(item) != nullptr;
        return n;
    }
};

void TestEcho::repeatsWhatTheHeroDid()
{
    World world;
    Player * player = world.player();
    player->setPos(700, 700);
    player->start();
    player->setDirectionRight(true);
    runFor(600);
    player->setDirectionRight(false);
    player->startShooting();
    runFor(30);
    player->stopShooting();
    const int fired = bullets(world);
    QVERIFY(fired > 0);
    runFor(700);
    const QPointF end = player->pos();
    QVERIFY(end.x() > 740);
    QVERIFY(player->useEcho());
    QPointer<Echo> echo = player->getEcho();
    QVERIFY(qAbs(echo->x() - 700) <= 4);            // where it was, the hero stays
    QCOMPARE(player->pos(), end);
    const int before = bullets(world);
    int phantoms = 0;
    QElapsedTimer timer;
    timer.start();
    while (echo && timer.elapsed() < 3000)
    {
        runFor(5);
        for (QGraphicsItem * item : world.scene()->items())
            if (Bullet * b = dynamic_cast<Bullet *>(item))
                phantoms += b->isPhantom();
        if (echo)
            QVERIFY(echo->x() <= end.x());
    }
    QVERIFY(!echo);                                 // over once it has caught up
    QVERIFY(timer.elapsed() > 1000);
    QVERIFY2(phantoms > 0, qPrintable(QString::number(before)));
    QCOMPARE(player->pos(), end);
}

void TestEcho::itsShotsHurtNobody()
{
    World world;
    Bot * bot = world.addBot(QPointF(760, 700));
    bot->start();
    bot->moveTicker.stop();
    const int hp = bot->getHP(), armor = bot->getArmor();
    Bullet * bullet = new Bullet(world.player(), 0, 5, 0);
    bullet->makePhantom();
    bullet->setPos(720, 705);
    world.scene()->addItem(bullet);
    runFor(300);
    QCOMPARE(bullets(world), 0);                    // stopped by the bot
    QCOMPARE(bot->getHP(), hp);
    QCOMPARE(bot->getArmor(), armor);
}

void TestEcho::swapsPlaces()
{
    World world;
    Player * player = world.player();
    walked(player, QPointF(700, 700), QPointF(900, 700));
    QVERIFY(player->useEcho());
    runFor(100);
    const QPointF there = player->getEcho()->pos();
    QVERIFY(player->useEcho());
    QCOMPARE(player->pos(), there);
    QVERIFY(!player->getEcho());
    QVERIFY(world.view()->sceneRect().contains(player->centre()));
    QVERIFY(qAbs(world.view()->sceneRect().center().x() - player->centre().x()) <= 1);   // the screen came along
    QVERIFY(!player->useEcho());                    // not charged yet
    QVERIFY(player->echoMsLeft() > Hero::ECHO_COOLDOWN_MS - 1000);
}

void TestEcho::refusesWhenItCannot()
{
    World world;
    Player * player = world.player();
    player->setPos(700, 700);
    QVERIFY(!player->useEcho());                    // not alive yet
    player->start();
    QVERIFY(!player->useEcho());                    // nothing to repeat
    walked(player, QPointF(700, 700), QPointF(900, 700));
    QVERIFY(player->useEcho());
    world.map()->addChest(QPointF(70, 70));         // in its way now
    QVERIFY(!player->useEcho());
    QCOMPARE(player->pos(), QPointF(900, 700));
    QVERIFY(player->getEcho());
}

void TestEcho::aHitShattersIt()
{
    World world;
    Player * player = world.player();
    walked(player, QPointF(700, 700), QPointF(900, 900));
    QVERIFY(player->useEcho());
    player->getEcho()->moveTicker.stop();
    auto shoot = [&](Hero * owner)
    {
        Bullet * bullet = new Bullet(owner, 5, 5, 0);
        bullet->setPos(660, 705);
        world.scene()->addItem(bullet);
        runFor(200);
    };
    shoot(player);
    QVERIFY(player->getEcho());                     // its own shots pass through
    Bot * bot = world.addBot(QPointF(1300, 1300));
    shoot(bot);
    QVERIFY(!player->getEcho());
    QCOMPARE(player->getHP(), 10);
    QCOMPARE(player->getArmor(), 10);
}

void TestEcho::aGrenadeShattersItEvenIfTheHeroDies()
{
    World world;
    Player * player = world.player();
    walked(player, QPointF(700, 700), QPointF(710, 700));
    QVERIFY(player->useEcho());
    player->getEcho()->moveTicker.stop();
    player->hp = 1;
    player->armor = 0;
    Bot * bot = world.addBot(QPointF(1300, 1300));
    Grenade * grenade = new Grenade(bot, 0, world.view());
    grenade->setPos(705, 705);
    world.scene()->addItem(grenade);
    QVERIFY(QMetaObject::invokeMethod(grenade, "explode"));
    QVERIFY(!player->isAlive());
    QVERIFY(!player->getEcho());
    runFor(500);
}

void TestEcho::deathEndsIt()
{
    World world;
    Player * player = world.player();
    walked(player, QPointF(700, 700), QPointF(900, 700));
    QVERIFY(player->useEcho());
    player->attackItem(1000, nullptr);
    QVERIFY(!player->getEcho());
    QVERIFY(player->moments.empty());
}

void TestEcho::pausingFreezesIt()
{
    World world;
    Player * player = world.player();
    walked(player, QPointF(700, 700), QPointF(900, 700));
    QVERIFY(player->useEcho());
    runFor(100);
    GameClock::setPaused(true);
    const QPointF at = player->getEcho()->pos();
    const int left = player->echoMsLeft();
    runFor(200);
    QCOMPARE(player->getEcho()->pos(), at);
    QCOMPARE(player->echoMsLeft(), left);
    GameClock::reset();
}

void TestEcho::theBarAndTheKey()
{
    World world;
    Player * player = world.player();
    walked(player, QPointF(700, 700), QPointF(900, 700));
    QCOMPARE(world.playerBar.getEchoText(), QString("READY"));
    QTest::keyClick(&world.mapWidget, Qt::Key_F);
    QVERIFY(player->getEcho());
    QCOMPARE(world.playerBar.getEchoText(), QString("SWAP"));
    // outlined for the player even in the dark
    runFor(50);
    const QImage image = world.view()->viewport()->grab().toImage();
    const QPoint at = world.view()->mapFromScene(player->getEcho()->centre());
    int violet = 0;
    for (int x = at.x() - 12; x <= at.x() + 12; x++)
        for (int y = at.y() - 12; y <= at.y() + 12; y++)
        {
            const QColor c = image.pixelColor(x, y);
            violet += c.blue() > 180 && c.green() < 130;
        }
    QVERIFY2(violet > 20, qPrintable(QString::number(violet)));
    QTest::keyClick(&world.mapWidget, Qt::Key_F);
    QVERIFY(!player->getEcho());
    QCOMPARE(world.playerBar.getEchoText(), QString("12 s"));
}

void TestEcho::theBotTakesItForThePlayer()
{
    World world;
    Player * player = world.player();
    walked(player, QPointF(700, 700), QPointF(700, 1300));
    QVERIFY(player->useEcho());
    player->getEcho()->moveTicker.stop();
    Bot * bot = world.addBot(QPointF(560, 700));
    bot->lineHeroMouse.setLine(560, 700, 700, 700);
    bot->start();
    QTRY_VERIFY_WITH_TIMEOUT(!player->getEcho(), 2000);     // it shot it
    QCOMPARE(player->getArmor(), 10);
}

void TestEcho::theBotCallsOneWhenHurt()
{
    World world;
    Bot * bot = world.addBot(QPointF(700, 700));
    walked(bot, QPointF(700, 700), QPointF(900, 700));
    bot->considerEcho();
    QVERIFY(!bot->getEcho());                       // no reason to
    bot->attackItem(1, world.player());
    bot->considerEcho();
    QVERIFY(bot->getEcho());

    World other;                                    // standing still: it would only stand in itself
    Bot * still = other.addBot(QPointF(700, 700));
    walked(still, QPointF(700, 700), QPointF(700, 700));
    still->considerEcho();
    still->attackItem(1, other.player());
    still->considerEcho();
    QVERIFY(!still->getEcho());
}

void TestEcho::theBotEscapesWhenBadlyHurt()
{
    for (Settings::BotDifficulty difficulty : {Settings::BotDifficulty::Easy, Settings::BotDifficulty::Hard})
    {
        World world;
        world.mapWidget.setBotDifficulty(difficulty);
        Bot * bot = world.addBot(QPointF(700, 700));
        walked(bot, QPointF(700, 700), QPointF(900, 700));
        bot->considerEcho();
        bot->attackItem(1, world.player());
        bot->considerEcho();
        QVERIFY(bot->getEcho());
        bot->attackItem(2, world.player());
        bot->considerEcho();
        QCOMPARE(bot->pos(), QPointF(900, 700));    // not that badly yet
        bot->attackItem(8, world.player());
        bot->considerEcho();
        const bool escapes = difficulty == Settings::BotDifficulty::Hard;
        QCOMPARE(bot->getEcho() == nullptr, escapes);
        QCOMPARE(bot->x() < 710, escapes);
    }
}

int runTestEcho(int argc, char *argv[])
{
    TestEcho test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_echo.moc"
