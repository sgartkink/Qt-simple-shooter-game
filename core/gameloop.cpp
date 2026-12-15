#include "core/gameloop.h"
#include "core/gameclock.h"

GameLoop::GameLoop()
{
    timer.setTimerType(Qt::PreciseTimer);
    timer.setInterval(TICK_MS / 2);             // looks twice a step, so a step is never more than half a step late
    connect(&timer, &QTimer::timeout, this, &GameLoop::wake);
    connect(&GameClock::instance(), &GameClock::pausedChanged, this, [this]() { updateRunning(); });
    lastTickAt = GameClock::now();
}

GameLoop & GameLoop::instance()
{
    static GameLoop loop;
    return loop;
}

qint64 GameLoop::now()
{
    const GameLoop & loop = instance();
    return loop.ticking ? loop.tickingAt : GameClock::now();
}

void GameLoop::wake()
{
    const qint64 time = GameClock::now();
    if (time - lastTickAt > MAX_CATCH_UP * TICK_MS)
        lastTickAt = time - MAX_CATCH_UP * TICK_MS;

    while (time - lastTickAt >= TICK_MS && !GameClock::isPaused())     // a step may pause it (the round ends)
    {
        lastTickAt += TICK_MS;
        tick();
    }
}

void GameLoop::tick()
{
    tickCount++;
    ticking = true;
    tickingAt = lastTickAt;
    for (int phase = 0; phase < PHASES; phase++)
    {
        // a copy: a step may start, stop or delete tickers (a bullet hitting something deletes itself);
        // the ones deleted meanwhile are null, the ones started meanwhile wait for the next step
        QList<QPointer<Ticker>> now;
        for (Ticker * ticker : tickers[phase])
            if (tickCount % ticker->everyTicks == 0)
                now.append(ticker);
        for (const QPointer<Ticker> & ticker : now)
            if (ticker && ticker->active && !GameClock::isPaused())
                emit ticker->tick();
    }
    ticking = false;
}

void GameLoop::updateRunning()
{
    bool any = false;
    for (const QList<Ticker *> & list : tickers)
        any |= !list.isEmpty();

    if (any && !GameClock::isPaused())
    {
        if (!timer.isActive())
        {
            lastTickAt = GameClock::now();      // nothing to catch up on from while it slept
            timer.start();
        }
    }
    else
        timer.stop();
}

void GameLoop::add(Ticker *ticker)
{
    if (!tickers[ticker->phase].contains(ticker))
        tickers[ticker->phase].append(ticker);
    updateRunning();
}

void GameLoop::remove(Ticker *ticker)
{
    tickers[ticker->phase].removeOne(ticker);
    updateRunning();
}


Ticker::Ticker(GameLoop::Phase phase, int every, QObject *parent)
    : QObject(parent), phase(phase), everyTicks(qMax(1, every))
{
}

Ticker::~Ticker()
{
    GameLoop::instance().remove(this);
}

void Ticker::start()
{
    active = true;
    GameLoop::instance().add(this);
}

void Ticker::stop()
{
    active = false;
    GameLoop::instance().remove(this);
}
