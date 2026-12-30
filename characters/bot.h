#ifndef BOT_H
#define BOT_H

#include <QPointer>
#include <QRandomGenerator>

class Chest;

#include "characters/hero.h"
#include "world/gridelement.h"
#include "characters/bfs_algorithm.h"
#include "core/settings.h"

class Bot : public Hero
{
    friend class TestBot;
    friend class TestHouses;
    friend class TestSounds;
    friend class TestEcho;

public:
    // with the MapWidget's bot difficulty
    Bot(MapWidget * mapWidget);
    virtual ~Bot() {}

    // what a difficulty changes: how long it takes from first seeing the target to shooting, how far off its aim
    // may be (a new error, up to this either way, every AIM_ERROR_TICKS), how long between grenades
    struct Skill
    {
        int reactionMs;
        qreal aimErrorDegrees;
        int grenadeCooldownTicks;
        int echoEveryMs;        // calls an echo at most this often
        bool swapsWithEcho;     // whether it escapes to its echo
    };
    static Skill skillFor(Settings::BotDifficulty difficulty);
    const Skill & getSkill() const { return skill; }

protected slots:
    virtual void nextMove();

private slots:
    virtual void updateLineHeroMouse(QPoint mousePoint = QPoint());

private:
    QPoint destinationPoint;
    BFS_Algorithm bfs_Algorithm;

    ItemsOnScene * targetAttack = nullptr;      // the player or its echo: it can't tell them apart

    QVector<QPoint> path;

    int viewRange = 300;
    unsigned int numberOfAvailableDirections = 0;

    bool goingOpenChest = false;
    bool pathFromAlgorithm = false;

    bool STATE_ATTACK = false;
    bool STATE_HIDE = false;

    // memory: after losing sight of the target, go to where it was last seen and look around there
    bool chasing = false;
    bool headingToLastSeen = false;
    QPointF lastSeenTarget;
    int lookAroundTicks = 0;
    qreal lookAroundAngle = 0;
    const int LOOK_AROUND_TICKS = 50;

    // grenades: thrown where the target was last seen, or at it while reloading
    QPointer<Grenade> ownGrenade;               // the one in the air or on the ground, until it has gone off
    int grenadeCooldownTicks = 0;
    const qreal GRENADE_MIN_DISTANCE = 100;     // never close enough to catch itself in the blast
    const qreal GRENADE_MAX_DISTANCE = 390;     // lands before the 5 s fuse runs out (a throw with power ~50)
    const qreal GRENADE_DANGER = 70;            // stays this far from a live grenade (blast radius 40)

    // the sniper rifle: switched to when the target is further than SNIPE_FROM, back to the rifle under SNIPE_UNTIL;
    // like the player it stands still looking through the scope, which follows the target. While looking around it
    // scans through the scope too, SCAN_DISTANCE ahead (never past a building)
    const qreal SNIPE_FROM = 320;
    const qreal SNIPE_UNTIL = 250;
    const qreal SCAN_DISTANCE = 400;
    const qreal MAX_LOOK_DISTANCE = 1000;
    bool sniperHasAmmo() { return sniper.ammoLoaded() + sniper.ammoOwned() > 0; }
    void chooseWeapon();
    void openDoorsInTheWay();
    void updateScope();
    QPointF lookOffsetTowards(QPointF point) const;

    // other heroes' grenades it has seen, and where it last saw each: it dodges only what it has noticed
    struct SeenGrenade
    {
        QPointer<Grenade> grenade;
        QPointF at;
    };
    QVector<SeenGrenade> seenGrenades;

    void checkNearestArea();
    bool canSee(QGraphicsItem * item);
    void updateMemory();
public:
    // a sound from somewhere it can't see: it goes to check the area (like the spot where it last saw the player)
    void hearSound(QPointF at);
private:
    bool seesTarget = false;    // whether it saw the player at its last tick

    Skill skill;
    int ticksSeeingTarget = 0;  // in a row: it shoots once that is its reaction time
    static constexpr int AIM_ERROR_TICKS = 10;
    int aimErrorTicks = 0;
    qreal aimError = 0;         // degrees, added to its aim at the target
    bool hasReacted() const { return ticksSeeingTarget * TIME_MOVE >= skill.reactionMs; }
    void updateAimError();

    // its echo: called when hurt or reloading in a fight, taken the place of when badly hurt
    const int ECHO_ESCAPE_HEALTH = 10;          // hp and armour together (20 at the start)
    const qreal ECHO_MIN_DISTANCE = 60;         // no use if the echo is about where it stands
    int healthBefore = 0;
    qint64 nextEchoAt = 0;                      // game time
    void considerEcho();

    // safety net: wanting to move but staying within STUCK_RADIUS for STUCK_TICKS (3 s) drops the plan
    static constexpr qreal STUCK_RADIUS = 8;
    static constexpr int STUCK_TICKS = 150;
    QPointF progressFrom;
    int ticksWithoutProgress = 0;
    int timesUnstuck = 0;
    bool waitingForGrenade = false;
    void checkProgress();
    void startLookingAround();
    void dependingOnReloadingSetState();
    bool throwGrenadeAt(QPointF target);
    void noticeGrenade(Grenade * grenade);
    QVector<QPointF> grenadesToAvoid();
    bool avoidGrenades();
    bool checkIfItemsBetweenBotAndTarget();

    void move();
    void checkIfBotIsCloseToDestinationPoint();
    void botIsCloseToDestinationPoint();
    void openChestNearby();
    QPoint freeCellNextToChest(Chest * chest);

    void randomNewDestinationPoint();
    void randNewDestPointUntilItMeetsRequirements();
    void newDestinationPointBasingOnHideState();
    void newDestinationPointBasingOnTargetPos();
    void newDestinationPoint(int x1, int y1, int x2, int y2);

    void setDirectionBasingOnAlgorithmAndCorners(bool * direction, int addToX_corner1, int addToY_corner1,
                                                 int addToX_corner2, int addToY_corner2);
    bool checkIfCornersAvailable(int addToX_corner1, int addToY_corner1, int addToX_corner2, int addToY_corner2);
    void findPath();
    void resetDirections();
    void attack();

    virtual void death();
    void jumped() override;
};

#endif // BOT_H
