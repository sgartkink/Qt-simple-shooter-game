#include <QtTest>
#include <QPointer>

#include "tests/helpers.h"
#include "world/hitfeedback.h"

// (700,700) is open ground; the player looks right
class TestFeedback : public QObject
{
    Q_OBJECT

private slots:
    void cleanup() { GameClock::reset(); }

    void beingHurtFlashesTheEdges();
    void yourHitsAreMarkedWhereYouCanSeeThem();
    void aKillGetsABiggerMarkAndAMessage();
    void grenadeHitsAreMarkedToo();
    void killMessages();
    void youCanSeeYourselfDuringTheCountdown();
    void youCanSeeWhereYouWillComeBack();
    void theFlashAndTheMarksAreDrawn();

private:
    static Player * ready(World & world);
    static QPointer<Bullet> fire(World & world, Hero * shooter, QPointF from, QPointF step);
};

Player * TestFeedback::ready(World &world)
{
    Player * player = world.player();
    player->start();
    player->setPos(700, 700);
    emit player->posChanged();
    player->updateLineHeroMouse(world.view()->mapFromScene(QPointF(900, 705)));
    return player;
}

QPointer<Bullet> TestFeedback::fire(World &world, Hero *shooter, QPointF from, QPointF step)
{
    QPointer<Bullet> bullet = new Bullet(shooter, 1, step.x(), step.y());
    bullet->setPos(from);
    world.scene()->addItem(bullet);
    return bullet;
}

void TestFeedback::beingHurtFlashesTheEdges()
{
    World world;
    Player * player = ready(world);
    const HitFeedback & feedback = world.view()->getHitFeedback();
    QCOMPARE(feedback.hurtAlphaAt(GameClock::now()), 0.0);
    player->attackItem(2, nullptr);
    const qreal weak = feedback.hurtAlphaAt(GameClock::now());
    QVERIFY(weak > 0);
    runFor(HitFeedback::HURT_MS + 50);
    QCOMPARE(feedback.hurtAlphaAt(GameClock::now()), 0.0);          // gone
    player->attackItem(10, nullptr);
    QVERIFY(feedback.hurtAlphaAt(GameClock::now()) > weak);         // stronger for more damage
    QVERIFY(HitFeedback::hurtStrengthFor(20) <= 1);

    runFor(100);
    GameClock::setPaused(true);                                     // frozen with the game
    const qreal atPause = feedback.hurtAlphaAt(GameClock::now());
    runFor(HitFeedback::HURT_MS);
    QCOMPARE(feedback.hurtAlphaAt(GameClock::now()), atPause);
    GameClock::reset();

    // the bot being hurt flashes nothing on the player's screen
    runFor(HitFeedback::HURT_MS + 50);
    Bot * bot = world.addBot(QPointF(900, 700));
    bot->start();
    bot->attackItem(5, player);
    QCOMPARE(feedback.hurtAlphaAt(GameClock::now()), 0.0);
}

void TestFeedback::yourHitsAreMarkedWhereYouCanSeeThem()
{
    World world;
    Player * player = ready(world);
    const HitFeedback & feedback = world.view()->getHitFeedback();
    Player inViewHero(world.view(), &world.mapWidget);   // a hero that stands still
    Player * inView = &inViewHero;
    world.scene()->addItem(inView);
    inView->setPos(850, 700);
    inView->start();
    fire(world, player, QPointF(712, 704), QPointF(5, 0));
    runFor(400);
    QCOMPARE(inView->getArmor(), 9);
    QCOMPARE(feedback.getMarks().size(), 1);
    QVERIFY(!feedback.getMarks().first().kill);
    QVERIFY(inView->sceneBoundingRect().adjusted(-6, -6, 6, 6).contains(feedback.getMarks().first().at));

    // a hit the player can't see (behind it) isn't marked
    Player behindHero(world.view(), &world.mapWidget);
    Player * behind = &behindHero;
    world.scene()->addItem(behind);
    behind->setPos(550, 700);
    behind->start();
    fire(world, player, QPointF(690, 704), QPointF(-5, 0));
    runFor(400);                                          // (the first mark has faded by now: 0.3 s)
    QCOMPARE(behind->getArmor(), 9);
    QVERIFY(feedback.getMarks().isEmpty());

    // another hero's hits aren't the player's
    Bot * bot = world.addBot(QPointF(1300, 1300));
    fire(world, bot, QPointF(838, 704), QPointF(-5, 0));
    runFor(100);
    QVERIFY(feedback.getMarks().isEmpty());
    world.scene()->removeItem(inView);
    world.scene()->removeItem(behind);
}

void TestFeedback::aKillGetsABiggerMarkAndAMessage()
{
    World world;
    Player * player = ready(world);
    Player target(world.view(), &world.mapWidget);
    Player * bot = &target;
    world.scene()->addItem(bot);
    bot->setPos(850, 700);
    bot->start();
    QPointer<Bullet> bullet = new Bullet(player, 1000, 5, 0);
    bullet->setPos(712, 704);
    world.scene()->addItem(bullet);
    runFor(400);
    QVERIFY(!bot->isAlive());
    const auto & marks = world.view()->getHitFeedback().getMarks();
    QCOMPARE(marks.size(), 1);
    QVERIFY(marks.first().kill);
    QCOMPARE(world.message.text(), QString("You killed player"));   // (the target is another Player)
    runFor(3300);                                         // its respawn timer, before it goes
    world.scene()->removeItem(bot);
}

void TestFeedback::grenadeHitsAreMarkedToo()
{
    World world;
    Player * player = ready(world);
    Bot * bot = world.addBot(QPointF(800, 700));
    bot->start();
    Grenade * grenade = new Grenade(player, 0, world.view());
    grenade->setPos(bot->centre() + QPointF(5, 0));
    world.scene()->addItem(grenade);
    QMetaObject::invokeMethod(grenade, "explode");
    QCOMPARE(bot->getArmor(), 8);
    QCOMPARE(world.view()->getHitFeedback().getMarks().size(), 1);
    QVERIFY(QLineF(world.view()->getHitFeedback().getMarks().first().at, bot->centre()).length() < 1);
    runFor(400);
}

void TestFeedback::killMessages()
{
    World world;
    Player * player = ready(world);
    Bot * bot = world.addBot(QPointF(1300, 1300));
    bot->start();
    player->attackItem(1000, bot);
    QCOMPARE(world.message.text(), QString("bot killed you"));
    runFor(3200);                                         // back to life
    player->start();
    player->attackItem(1000, player);                     // own grenade
    QCOMPARE(world.message.text(), QString("You killed yourself"));
    QCOMPARE(player->getHeroStats()->getKills(), 0u);
    runFor(3200);
    player->start();
    bot->attackItem(1000, player);
    QCOMPARE(world.message.text(), QString("You killed bot"));
}

void TestFeedback::youCanSeeYourselfDuringTheCountdown()
{
    // before the round starts the player was drawn white on the white ground, like the dead one used to be
    World world;
    Player * player = world.player();
    player->setPos(700, 700);
    auto colour = [](Hero * hero) { return static_cast<QGraphicsRectItem *>(hero)->pen().color(); };
    QVERIFY(!player->isAlive());
    QCOMPARE(colour(player), QColor(Qt::darkGray));
    QCOMPARE(static_cast<QGraphicsRectItem *>(player)->brush().style(), Qt::SolidPattern);
    player->start();
    QCOMPARE(colour(player), QColor(Qt::blue));
    QCOMPARE(static_cast<QGraphicsRectItem *>(player)->brush().style(), Qt::NoBrush);
}

void TestFeedback::youCanSeeWhereYouWillComeBack()
{
    // dead, the player was drawn white on the white ground: invisible until it came back
    World world;
    Player * player = ready(world);
    Bot * bot = world.addBot(QPointF(1300, 1300));
    player->attackItem(1000, bot);
    QVERIFY(!player->isAlive());
    auto colour = [](Hero * hero) { return static_cast<QGraphicsRectItem *>(hero)->pen().color(); };
    QCOMPARE(colour(player), QColor(Qt::darkGray));
    emit player->posChanged();
    runFor(100);
    const QImage image = world.view()->viewport()->grab().toImage();
    const QRect drawn = world.view()->mapFromScene(player->sceneBoundingRect()).boundingRect();
    int grey = 0;
    for (int x = drawn.left(); x <= drawn.right(); x++)
        for (int y = drawn.top(); y <= drawn.bottom(); y++)
            if (qGray(image.pixel(x, y)) < 200)
                grey++;
    QVERIFY2(grey > 50, qPrintable(QString::number(grey)));     // the whole square, not a faint outline
    runFor(3200);
    QVERIFY(player->isAlive());
    QCOMPARE(colour(player), QColor(Qt::blue));          // back in its colour, not filled
    QCOMPARE(static_cast<QGraphicsRectItem *>(player)->brush().style(), Qt::NoBrush);
}

void TestFeedback::theFlashAndTheMarksAreDrawn()
{
    World world;
    Player * player = ready(world);
    MapView * view = world.view();
    auto at = [&](QPoint p) { return QColor(view->viewport()->grab().toImage().pixel(p)); };
    const QPoint edge(view->viewport()->width() / 2, 2);  // top edge: dark normally
    QVERIFY(at(edge).red() < 40);
    player->attackItem(10, nullptr);
    runFor(40);
    QVERIFY2(at(edge).red() > 100 && at(edge).green() < 60, qPrintable(at(edge).name()));
    runFor(HitFeedback::HURT_MS + 100);
    QVERIFY(at(edge).red() < 40);

    view->showHitMark(QPointF(600, 600), true);           // in the dark, so the red × shows clearly
    runFor(40);
    const QPoint centre = view->mapFromScene(QPointF(600, 600));
    int red = 0;
    const QImage image = view->viewport()->grab().toImage();
    for (int dx = -9; dx <= 9; dx++)
        for (int dy = -9; dy <= 9; dy++)
        {
            const QColor c(image.pixel(centre + QPoint(dx, dy)));
            if (c.red() > 150 && c.green() < 80)
                red++;
        }
    QVERIFY2(red > 10, qPrintable(QString::number(red)));
}

int runTestFeedback(int argc, char *argv[])
{
    TestFeedback test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_feedback.moc"
