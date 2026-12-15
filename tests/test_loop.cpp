#include <QtTest>
#include <QThread>

#include "core/gameloop.h"
#include "core/gameclock.h"
#include "helpers.h"

// The shared GameLoop: fixed steps on game time, in a fixed order, caught up after a stall.
class TestLoop : public QObject
{
    Q_OBJECT

private slots:
    void stepsKeepTime();
    void aStallIsCaughtUp();
    void heroesThenBulletsThenGrenades();
    void everyOtherStepTogether();
    void pausingStopsTheSteps();
    void aStepMayDeleteAnotherTicker();
};

void TestLoop::stepsKeepTime()
{
    Ticker ticker(GameLoop::Bullets);
    int steps = 0;
    connect(&ticker, &Ticker::tick, this, [&steps]() { steps++; });
    QElapsedTimer real;
    ticker.start();
    real.start();
    runFor(500);
    const int expected = int(real.elapsed() / GameLoop::TICK_MS);
    QVERIFY2(qAbs(steps - expected) <= 2, qPrintable(QString("%1 steps in %2 ms").arg(steps).arg(real.elapsed())));
}

void TestLoop::aStallIsCaughtUp()
{
    Ticker ticker(GameLoop::Bullets);
    QList<qint64> times;
    connect(&ticker, &Ticker::tick, this, [&times]() { times.append(GameLoop::now()); });
    ticker.start();
    runFor(50);
    const int before = times.size();
    QElapsedTimer real;
    real.start();
    QThread::msleep(60);            // a busy frame: no events for 6 steps
    runFor(15);
    const int expected = int(real.elapsed() / GameLoop::TICK_MS);
    const int caughtUp = times.size() - before;
    QVERIFY2(qAbs(caughtUp - expected) <= 2, qPrintable(QString("%1 steps for %2 ms").arg(caughtUp).arg(real.elapsed())));
    // each step has its own time, also the ones run at once
    for (int i = 1; i < times.size(); i++)
        QCOMPARE(times[i] - times[i - 1], qint64(GameLoop::TICK_MS));
}

void TestLoop::heroesThenBulletsThenGrenades()
{
    QStringList order;
    Ticker grenade(GameLoop::Grenades), bullet(GameLoop::Bullets), hero(GameLoop::Heroes);    // made backwards
    connect(&grenade, &Ticker::tick, this, [&order]() { order << "grenade"; });
    connect(&bullet, &Ticker::tick, this, [&order]() { order << "bullet"; });
    connect(&hero, &Ticker::tick, this, [&order]() { order << "hero"; });
    grenade.start();
    bullet.start();
    hero.start();
    QTRY_VERIFY(order.size() >= 3);
    QCOMPARE(order.mid(0, 3), QStringList({"hero", "bullet", "grenade"}));
}

void TestLoop::everyOtherStepTogether()
{
    Ticker first(GameLoop::Heroes, 2), second(GameLoop::Heroes, 2);
    QList<qint64> a, b;
    connect(&first, &Ticker::tick, this, [&a]() { a.append(GameLoop::ticks()); });
    connect(&second, &Ticker::tick, this, [&b]() { b.append(GameLoop::ticks()); });
    first.start();
    runFor(35);                     // the second starts a few steps later
    second.start();
    runFor(100);
    first.stop();
    second.stop();
    QVERIFY(b.size() >= 3);
    for (qint64 step : b)
        QVERIFY(a.contains(step));
    for (int i = 1; i < a.size(); i++)
        QCOMPARE(a[i] - a[i - 1], qint64(2));
}

void TestLoop::pausingStopsTheSteps()
{
    Ticker ticker(GameLoop::Heroes);
    int steps = 0;
    connect(&ticker, &Ticker::tick, this, [&steps]() { steps++; });
    ticker.start();
    runFor(50);
    GameClock::setPaused(true);
    const int atPause = steps;
    runFor(200);
    QCOMPARE(steps, atPause);
    GameClock::setPaused(false);
    runFor(50);
    QVERIFY(steps > atPause);
    QVERIFY(steps < atPause + 10);  // nothing caught up from the pause
    GameClock::reset();
}

void TestLoop::aStepMayDeleteAnotherTicker()
{
    Ticker * first = new Ticker(GameLoop::Bullets);
    Ticker * second = new Ticker(GameLoop::Bullets);
    int secondSteps = 0;
    connect(first, &Ticker::tick, this, [&]() { delete second; second = nullptr; delete first; first = nullptr; });
    connect(second, &Ticker::tick, this, [&secondSteps]() { secondSteps++; });
    first->start();
    second->start();
    QTRY_VERIFY(first == nullptr);
    runFor(30);
    QCOMPARE(secondSteps, 0);
}

int runTestLoop(int argc, char *argv[])
{
    TestLoop test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_loop.moc"
