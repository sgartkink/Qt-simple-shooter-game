#ifndef GAMELOOP_H
#define GAMELOOP_H

#include <QObject>
#include <QTimer>
#include <QList>
#include <QPointer>

class Ticker;

// One fixed step for everything that moves: every TICK_MS of game time it runs each started Ticker, heroes first,
// then bullets, then grenades. It counts steps on the GameClock, so when the program is late (a busy frame) it runs
// the missed steps at once and everything still moves at the right speed; while the clock is paused it runs none.
// During a step, now() is that step's time, so the steps it catches up on are each a step apart.
class GameLoop : public QObject
{
    Q_OBJECT
public:
    static constexpr int TICK_MS = 10;
    static constexpr int MAX_CATCH_UP = 10;     // steps at most at once; later than that the rest are dropped

    enum Phase { Heroes, Bullets, Grenades, PHASES };

    static GameLoop & instance();
    static qint64 now();                        // game time: the current step's during a step
    static qint64 ticks() { return instance().tickCount; }

private:
    GameLoop();

    QTimer timer;                               // real time, wakes it up to see which steps are due
    QList<Ticker *> tickers[PHASES];            // in the order they were made
    qint64 tickCount = 0;
    qint64 lastTickAt = 0;                      // game time of the last step
    bool ticking = false;
    qint64 tickingAt = 0;

    void wake();
    void tick();
    void updateRunning();
    void add(Ticker * ticker);
    void remove(Ticker * ticker);

    friend class Ticker;
};

// Something moved by the GameLoop: emits tick() every `every` steps while started. All tickers with the same
// `every` fire on the same steps (the player and the bot step together).
class Ticker : public QObject
{
    Q_OBJECT
public:
    explicit Ticker(GameLoop::Phase phase, int every = 1, QObject * parent = nullptr);
    ~Ticker();

    void start();
    void stop();
    bool isActive() const { return active; }
    int every() const { return everyTicks; }

signals:
    void tick();

private:
    const GameLoop::Phase phase;
    const int everyTicks;
    bool active = false;

    friend class GameLoop;
};

#endif // GAMELOOP_H
