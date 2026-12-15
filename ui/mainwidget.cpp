#include "ui/mainwidget.h"
#include "core/global_consts.h"
#include <QtDebug>
MainWidget::MainWidget(QWidget *parent, Qt::WindowFlags f)
    : QWidget(parent, f)
{
    playerBarWidget->setMinimumHeight(100);

    countdown = new Countdown(this);
    countdown->setMinimumHeight(50);

    messageAtTopOfScreen = new MessageAtTopOfScreen(this);


    powerGrenadeThrowing = new PowerGrenadeThrowing(this);
    powerGrenadeThrowing->move(20,10);
    powerGrenadeThrowing->setMinimumWidth(300);

    leaderboard = new Leaderboard(this);

    pauseMenu = new PauseMenu(this);
    pauseMenu->setFixedSize(300, 180);
    connect(pauseMenu, &PauseMenu::resumeClicked, this, &MainWidget::resume);
    connect(pauseMenu, &PauseMenu::backToMenuClicked, this, &MainWidget::backToMenuRequested);

    roundOverWidget = new RoundOverWidget(this);
    roundOverWidget->setFixedSize(420, 260);
    connect(roundOverWidget, &RoundOverWidget::playAgainClicked, this, &MainWidget::playAgainRequested);
    connect(roundOverWidget, &RoundOverWidget::backToMenuClicked, this, &MainWidget::backToMenuRequested);

    connect(mapWidget, &MapWidget::pauseRequested, this, &MainWidget::pause);
    connect(mapWidget, &MapWidget::roundOver, this, &MainWidget::showRoundOver);

    mapWidget->setPowerGrenadeThrowing(powerGrenadeThrowing);
    mapWidget->setLeaderboard(leaderboard);
    mapWidget->setMessageAtTopOfScreen(messageAtTopOfScreen);
    mapWidget->setCountdown(countdown);

    setLayout(qvboxLayout);
    qvboxLayout->setContentsMargins(0, 0, 0, 0);    // the game view edge to edge, so a fixed window size fits it exactly
    qvboxLayout->addWidget(mapWidget);
    qvboxLayout->addWidget(playerBarWidget);
}

void MainWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    layOutOverlays();
}

void MainWidget::layOutOverlays()
{
    // over the game area (above the bar), whatever the window's size
    const int w = width();
    const int gameHeight = height() - playerBarWidget->height();
    countdown->setGeometry(0, gameHeight / 2 - 50, w, qMax(50, countdown->sizeHint().height()));
    messageAtTopOfScreen->setGeometry(0, 20, w, messageAtTopOfScreen->sizeHint().height());
    leaderboard->setGeometry(0, 0, w, gameHeight);
    pauseMenu->move((w - pauseMenu->width()) / 2, (gameHeight - pauseMenu->height()) / 2);
    roundOverWidget->move((w - roundOverWidget->width()) / 2, (gameHeight - roundOverWidget->height()) / 2);
}

void MainWidget::pause()
{
    if (GameClock::isPaused() || mapWidget->isRoundOver())
        return;
    mapWidget->releaseControls();
    GameClock::setPaused(true);
    pauseMenu->showMenu();
}

void MainWidget::resume()
{
    if (mapWidget->isRoundOver())
        return;
    pauseMenu->setVisible(false);
    GameClock::setPaused(false);
    mapWidget->focusGame();
}

void MainWidget::showRoundOver()
{
    pauseMenu->setVisible(false);
    roundOverWidget->showResult(mapWidget->heroStats(), mapWidget->getPlayer()->getHeroStats());
}

MainWidget::~MainWidget()
{
    delete qvboxLayout;
    delete playerBarWidget;
    delete mapWidget;
}
