#ifndef MAPWIDGET_H
#define MAPWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QTimer>
#include "core/gameclock.h"
#include "core/settings.h"
#include <QRandomGenerator>

class MainWidget;
#include "world/mapview.h"
#include "characters/bot.h"
#include "characters/player.h"
#include "ui/playerbarwidget.h"
#include "world/chest.h"
#include "ui/powergrenadethrowing.h"
#include "world/map.h"
#include "world/fieldofview.h"
#include "ui/countdown.h"
#include "ui/leaderboard.h"
#include "ui/messageattopofscreen.h"

class MapWidget : public QWidget
{
    Q_OBJECT
    friend class TestFlow;
    friend class TestSniper;
public:
    explicit MapWidget(PlayerBarWidget * playerBarWidget,
                       MainWidget *parent = nullptr, Qt::WindowFlags f = Qt::WindowFlags());
    ~MapWidget();

    void start();
    void setRoundLength(int ms) { roundLengthMs = ms; updateRoundClock(); }
    // for the bots made from now on (set before start())
    void setBotDifficulty(Settings::BotDifficulty difficulty) { botDifficulty = difficulty; }
    Settings::BotDifficulty getBotDifficulty() const { return botDifficulty; }
    int roundMsLeft() const;
    bool isRoundOver() const { return roundIsOver; }

    // the sniper's scope (right click): the hero stands still; holding Shift the mouse moves the target (the point
    // under the cursor) and the screen follows it, so the cursor stays put. The target never goes where the hero
    // couldn't see it: behind a building, more than MAX_LOOK_DISTANCE away, off the map; it slides along instead.
    // Where the screen can't follow (the map's edge), the cursor moves. A crosshair cursor and a line at the top show
    // which mode is on.
    void toggleScope();
    void exitScope();
    void setPanning(bool on);
    void panScope(QPointF delta);
    bool isPanning() const { return panning; }
    QPointF getLookPoint() const { return lookPoint; }
    QString getScopeHint() const { return scopeHint->isVisible() ? scopeHint->text() : QString(); }
    static constexpr qreal MAX_LOOK_DISTANCE = 1000;
    Player * getPlayer() { return player; }
    Bot * getBot() { return bot; }
    QVector<HeroStats *> heroStats();
    void releaseControls();     // as if every key and the mouse button were let go
    void focusGame();
    void setPowerGrenadeThrowing(PowerGrenadeThrowing * p) { powerGrenadeThrowing = p; }
    void setLeaderboard(Leaderboard * l) { leaderboard = l; }
    void setMessageAtTopOfScreen(MessageAtTopOfScreen * m) { messageAtTopOfScreen = m; }
    void setCountdown(Countdown * c) { countdown = c; }

    QGraphicsScene * getScene() { return scene; }
    Map * getMap() { return map; }
    MapView * getMapView() { return mapView; }
    const FieldOfView & getFieldOfView() const { return fieldOfView; }
    QSize viewSize() const { return QSize(GAME_VIEW_WIDTH, GAME_VIEW_HEIGHT); }   // what the player (and the bot) sees

    QPoint randNewFreePos();            // two free cells side by side, outside the houses (for heroes)
    QPoint randNewChestPos();           // two free cells side by side, maybe indoors, never in a doorway
    // E: a door within reach opens or closes (anyone may open one; the bot does when it walks into one)
    Door * doorWithinReach(QPointF from) const;
    void setDoorOpen(Door * door, bool open);
    void showPlayerPlace() { changeSceneRect(); }       // moves the screen to the player at once
    void heroAttacked(Hero * attacker, QPointF origin);
    // a sound: every other living hero that can't see where it came from hears it, muffled by walls
    void heroMadeSound(Hero * source, QPointF at, Sounds::Kind kind);
    // feedback on the player's screen: being hurt, its own hits landing (where it can see them), kills
    void heroHurt(Hero * hero, int damage);
    void heroLandedHit(Hero * attacker, Hero * target, QPointF at);
    void heroKilled(Hero * victim, Hero * killer);     // marks an enemy's shot or grenade explosion around the player
    void showCountdown(const QString &text, const int &s);

public slots:
    void stopThrowingGrenade();

signals:
    void pauseRequested();      // Esc
    void roundOver();           // time's up; the game clock is paused

private:
    const int mainItemSize = 10;

    QGraphicsScene * scene = new QGraphicsScene();
    MapView * mapView = new MapView(scene, this);
    QHBoxLayout * qhboxLayout = new QHBoxLayout(this);
    Map * map = new Map(scene);
    FieldOfView fieldOfView {scene};
    Player * player = new Player(mapView, this);
    PowerGrenadeThrowing * powerGrenadeThrowing = nullptr;
    PlayerBarWidget * playerBarWidget = nullptr;
    Leaderboard * leaderboard = nullptr;
    MessageAtTopOfScreen * messageAtTopOfScreen = nullptr;
    Countdown * countdown = nullptr;

    Bot * bot = nullptr;
    GameTimer roundTimer;
    GameTimer roundClock;       // refreshes the time left on the bar
    int roundLengthMs = Settings::DEFAULT_ROUND_MINUTES * 60000;
    Settings::BotDifficulty botDifficulty = Settings::DEFAULT_BOT_DIFFICULTY;
    qint64 roundEndsAt = -1;    // game time; -1 until the round starts
    bool roundIsOver = false;
    GameTimer timerChestCreating;
    GameTimer throwingGrenadeTimer;
    QTimer fieldOfViewTimer;
    bool fieldOfViewPending = false;
    const int FIELD_OF_VIEW_FRAME = 16;

    virtual void keyPressEvent(QKeyEvent *event);
    virtual void keyReleaseEvent(QKeyEvent *event);

    void startThrowingGrenade();
    void roundTimeUp();
    void endRound();
    void updateRoundClock();
    void updateEcho();              // the player's echo on the bar and on the view
    bool checkChestsInArea();       // returns whether one was opened

    bool panning = false;
    QPointF lookPoint;          // the target while panning: under the cursor, always somewhere the hero can see
    QPoint cursorAt;            // the cursor on the view, kept still while panning
    QLabel * scopeHint = new QLabel(this);

    void cursorMoved(QPoint at);
    bool canLookAt(QPointF point) const;
    QPointF cameraCentreFor(QPointF centre) const;      // the nearest screen centre that keeps the screen on the map
    void followTarget();
    void showScopeMode();

private slots:
    void changeSceneRect();
    void updateFieldOfView();
    void applyFieldOfView();
    void createChest();
};

#endif // MAPWIDGET_H
