#ifndef HERO_H
#define HERO_H

class MapWidget;
#include <QObject>
#include <QTimer>
#include <QtMath>
#include <QVector>
#include <QPointer>
#include "core/gameclock.h"
#include "core/gameloop.h"

#include "weapons/shooting.h"
#include "core/global_consts.h"
#include "world/itemsonscene.h"
#include "weapons/gun.h"
#include "weapons/pistol.h"
#include "weapons/rifle.h"
#include "weapons/shotgun.h"
#include "weapons/sniper.h"
#include "weapons/grenade.h"
#include "characters/herostats.h"
#include "characters/echo.h"
#include "world/sounds.h"

class Hero : public QObject, public ItemsOnScene
{
    Q_OBJECT
    friend class TestSounds;
    friend class TestEcho;
    Q_PROPERTY(QPointF pos READ pos WRITE setPos)

public:
    explicit Hero(MapWidget * mapWidget, Qt::GlobalColor color, qreal x, qreal y, qreal width, qreal height,
                  QGraphicsItem * parent = nullptr);
    ~Hero();

    Shooting * getShooting() { return shooting; }
    HeroStats * getHeroStats() { return &heroStats; }
    QGraphicsScene * getScene() { return scene; }
    qreal lineAngle() { return lineHeroMouse.angle(); }
    Gun * gun() { return currentGun; }
    guns gunENUM(){ return currentGunENUM; }
    int getHP() { return hp; }
    int getGrenades() { return grenades; }
    int getArmor() { return armor; }
    bool isThrowingGrenade() { return throwingGrenade; }
    bool isCurrentlyShooting() { return currentlyShooting; }
    bool isAlive() { return alive; }
    QPointF centre() const { return sceneBoundingRect().center(); }
    // looking through the sniper's scope: its screen is moved by viewOffset from the hero, which stays put
    bool isScoped() const { return scoped; }
    QPointF viewCentre() const { return centre() + viewOffset; }
    void setScope(bool on, QPointF offset = QPointF());

    virtual void attackItem(int damage = 0, Hero * owner = nullptr);
    void announceAttack(QPointF origin);
    void makeSound(Sounds::Kind kind, QPointF at);      // everyone else who can't see it hears it (MapWidget)
    // footsteps: one every FOOTSTEP_EVERY px walked, unless sneaking (Ctrl: half speed, no footsteps)
    void walked(qreal px);
    // a hit of this hero's landed on `target` at `at` (MapWidget shows the player's own)
    void landedHit(Hero * target, QPointF at);
    bool isSneaking() const { return sneaking; }
    void setSneaking(bool on) { sneaking = on; }
    static constexpr qreal FOOTSTEP_EVERY = 20;     // tells the map this hero just fired, or its grenade went off, at origin
    // the echo (F): the first use calls one up, repeating the hero's last ECHO_MOVES moves; a second one, while it
    // lasts, puts the hero where the echo is and ends it. False if it couldn't be used now
    bool useEcho();
    Echo * getEcho() const { return echo; }
    bool canCallEcho() const;
    int echoMsLeft() const;                             // until it is charged again
    void rememberBullet(QPointF from, QPointF step);    // Shooting tells it, for the echo to repeat
    static constexpr int ECHO_MOVES = 250;              // 5 s
    static constexpr int ECHO_MIN_MOVES = 50;           // alive for at least 1 s before there is anything to repeat
    static constexpr int ECHO_COOLDOWN_MS = 12000;      // from calling it
    void start();
    void heroAttacked(Hero * owner);
    void addKill();
    void setCurrentGun(int gun_);
    void addGrenades(int grenades_);
    void addHP(int hp_);
    void addArmor(int armor_);
    void addAmmo(int ammo);
    void refillCurrentLoadedAmmo();
    void refillCurrentOwnedAmmo();
    Grenade * throwGrenade(double addedVelocity, MapView * mapView);

    void setCurrentlyShooting(bool c) { currentlyShooting = c; }
    void setDirectionUp(bool d) { directionUp = d; }
    void setDirectionRight(bool d) { directionRight = d; }
    void setDirectionDown(bool d) { directionDown = d; }
    void setDirectionLeft(bool d) { directionLeft = d; }
    void toggleThrowingGrenade() { throwingGrenade = !throwingGrenade; }
    void toggleCurrentlyShooting() { currentlyShooting = !currentlyShooting; }

public slots:
    void startShooting();
    void stopShooting();

protected:
    static constexpr int TIME_MOVE = 20;     // ms per move: a step every 2 of the GameLoop's
    const int size = 10;
    const int TIME_RETURN_TO_LIFE = 3000;
    HeroStats heroStats {this};

    int hp = 10;
    int armor = 10;
    int grenades = 3;

    Gun * currentGun;
    Shooting * shooting;
    MapWidget * mapWidget;
    QGraphicsScene * scene;

    guns currentGunENUM;
    Pistol pistol;
    Rifle rifle;
    Shotgun shotgun;
    Sniper sniper;
    QLineF lineHeroMouse;
    QVector<Gun *> heroGuns {&pistol, &rifle, &shotgun, &sniper};

    bool directionUp = false;
    bool directionRight = false;
    bool directionDown = false;
    bool directionLeft = false;
    bool throwingGrenade = false;
    bool currentlyShooting = false;
    bool scoped = false;
    bool sneaking = false;
    qreal walkedSinceFootstep = 0;
    QPointF viewOffset;

    void resetHero();
    void randNewPos();
    virtual void death() = 0;
    virtual void jumped() {}         // it has just taken its echo's place
    std::deque<EchoMoment> moments;  // its last moves, oldest first
    // how it is drawn while waiting to come back (dead) or alive: white while dead (unseen on the ground) unless a
    // hero shows itself otherwise
    virtual void showAsDead(bool dead);
    void resetGuns();
    bool isBlockedAt(qreal x_, qreal y_);

protected slots:
    virtual void updateLineHeroMouse(QPoint mousePoint) = 0;
    virtual void nextMove() = 0;

private:
    const int MAX_HP = 15;
    const int MAX_ARMOR = 15;
    const int MAX_GRENADES = 3;
    const Qt::GlobalColor heroColor;
    bool alive = false;
    Ticker moveTicker {GameLoop::Heroes, TIME_MOVE / GameLoop::TICK_MS};
    QPointer<Echo> echo;
    EchoMoment moment;          // what happens until its next move is over
    qint64 echoReadyAt = 0;     // game time
    void rememberMoment();
    void forgetMoments();
    bool fitsAt(QPointF pos);
    void checkIfStillExist(Hero *owner = nullptr);

    void changeCurrentGun(Gun &newGun, guns newGunENUM);
    void addValue(int &valueChanged, int &valueAdded, const int valueMax);

signals:
    void posChanged();
    void hpChanged();
    void ammoChangedReloading();
    void ammoChangedNoReloading();
    void grenadesChanged();
    void armorChanged();
    void gunChanged();
    void viewChanged();
    void died();
    void echoChanged();
};

#endif // HERO_H
