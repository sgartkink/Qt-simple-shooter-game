#ifndef PLAYERBARWIDGET_H
#define PLAYERBARWIDGET_H

#include <QWidget>
#include <QGridLayout>
#include <QLCDNumber>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QTimer>
#include <QLabel>
#include <QVariantAnimation>

class PlayerBarWidget : public QWidget
{
    Q_OBJECT
public:
    explicit PlayerBarWidget(QWidget *parent = nullptr, Qt::WindowFlags f = Qt::WindowFlags());
    ~PlayerBarWidget();

public slots:
    void updateCurrentGun(int gun);
    void updatePlayerHP(int hp);
    void updateGrenades(int grenades);
    void updateArmor(int armor);
    void updateAmmoNoReloading(int ammoLoaded, int ammoOwned);
    void updateAmmoReloading(int ammoLoaded, int ammoOwned);
    void updateTimeLeft(int seconds);
    void updateEcho(bool active, int secondsLeft);      // SWAP while there is one, else READY or the wait

public:
    QString getEchoText() const { return echo.text(); }
    QString getTimeLeftText() const { return timeLeft.text(); }
    bool isTimeLeftPulsing() const { return timeLeftPulse->state() == QAbstractAnimation::Running; }
    QColor getTimeLeftColour() const { return timeLeft.palette().color(QPalette::WindowText); }

    static constexpr int PULSE_BELOW_SECONDS = 10;      // the time left pulses red under this
    static constexpr int PULSE_MS = 500;                // one pulse

private:
    QProgressBar * reloadingBar = new QProgressBar();

    QGridLayout gridLayout;
    QLCDNumber qlcdLoadedAmmo;
    QLCDNumber qlcdOwnedAmmo;
    QLCDNumber qlcdPlayerHP;
    QLCDNumber qlcdGrenades;
    QLCDNumber qlcdArmor;
    QLabel textCurrentGun;
    QLabel currentGun;
    QLabel textReloardingBar;
    QLabel textLoadedAmmo;
    QLabel textOwnedAmmo;
    QLabel textHP;
    QLabel textGrenades;
    QLabel textArmor;
    QLabel textTimeLeft;
    QLabel timeLeft;
    QLabel textEcho;
    QLabel echo;
    // dark red to bright red and back, over and over (on game time: it stops while paused)
    QVariantAnimation * timeLeftPulse = new QVariantAnimation(this);
    void setTimeLeftColour(const QColor & colour);

    void reloadingAnimation();
};

#endif // PLAYERBARWIDGET_H
