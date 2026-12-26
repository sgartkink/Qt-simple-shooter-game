#include <QtTest>
#include <QComboBox>
#include <QCheckBox>
#include <QScreen>
#include <QKeyEvent>
#include <QPointer>
#include <QVariantAnimation>

#include "tests/helpers.h"
#include "core/gameclock.h"
#include "core/settings.h"
#include "ui/mainwindow.h"

// the game clock, pausing, the menus and the round
class TestFlow : public QObject
{
    Q_OBJECT

private slots:
    void cleanup() { GameClock::reset(); }

    void pausingTheClockFreezesTimersCallbacksAndAnimations();
    void pausingFreezesTheGame();
    void escPausesAndResumes();
    void backToMenuFreezesTheGame();
    void roundResult();
    void roundEndsWhenTimeIsUp();
    void roundDoesNotEndEarlyWhenItsTimerFiresEarly();
    void theLastSecondsPulseRed();
    void roundLengthComesFromTheOptions();
    void botDifficultyComesFromTheOptions();
    void eachWindowSizeIsFilledByTheGame();
    void maximizedByDefaultAndRemembered();
    void anyOtherShapeZoomsToFit();
    void fullscreenWithF11OrTheOptions();

private:
    static void key(QWidget * widget, int key, QEvent::Type type = QEvent::KeyPress);
    static QPushButton * button(QWidget * parent, const QString & text);
};

void TestFlow::key(QWidget *widget, int key, QEvent::Type type)
{
    QKeyEvent event(type, key, Qt::NoModifier);
    QApplication::sendEvent(widget, &event);
}

QPushButton * TestFlow::button(QWidget *parent, const QString &text)
{
    for (QPushButton * b : parent->findChildren<QPushButton *>())
        if (b->text() == text)
            return b;
    return nullptr;
}

void TestFlow::pausingTheClockFreezesTimersCallbacksAndAnimations()
{
    QObject context;
    GameTimer timer;
    int ticks = 0;
    connect(&timer, &GameTimer::timeout, [&]{ ticks++; });
    timer.start(50);
    bool called = false;
    GameClock::singleShot(250, &context, [&]{ called = true; });
    QVariantAnimation animation;
    animation.setStartValue(0.0);
    animation.setEndValue(1.0);
    animation.setDuration(600);
    animation.start();
    GameClock::track(&animation);

    runFor(130);
    GameClock::setPaused(true);
    const int ticksAtPause = ticks;
    const qint64 timeAtPause = GameClock::now();
    const int animationAtPause = animation.currentTime();
    QVERIFY(ticksAtPause >= 1);
    runFor(400);
    QCOMPARE(ticks, ticksAtPause);
    QVERIFY(!called);                                     // 250 ms of game time haven't passed
    QCOMPARE(GameClock::now(), timeAtPause);
    QCOMPARE(animation.currentTime(), animationAtPause);
    QVERIFY(timer.isActive());                            // only paused

    GameClock::setPaused(false);
    runFor(70);
    QVERIFY(!called);                                     // ~120 ms of its 250 were left
    runFor(130);
    QVERIFY(called);
    QVERIFY(ticks > ticksAtPause);
    QVERIFY(animation.currentTime() > animationAtPause);

    // a callback whose context is gone is dropped
    bool dropped = true;
    {
        QObject gone;
        GameClock::singleShot(10, &gone, [&]{ dropped = false; });
    }
    runFor(50);
    QVERIFY(dropped);
}

void TestFlow::pausingFreezesTheGame()
{
    World world;
    Player * player = world.player();
    player->start();
    player->setPos(300, 1200);
    Bot * bot = world.addBot(QPointF(700, 1200));
    bot->start();
    Bullet * bullet = new Bullet(bot, 1, 5, 0);
    bullet->setPos(800, 1100);
    world.scene()->addItem(bullet);
    QPointer<Grenade> grenade = bot->throwGrenade(30, world.view());
    player->setDirectionRight(true);
    runFor(200);

    GameClock::setPaused(true);
    const QPointF playerAt = player->pos(), botAt = bot->pos(), bulletAt = bullet->pos(), grenadeAt = grenade->pos();
    runFor(5500);                                         // longer than the grenade's fuse
    QCOMPARE(player->pos(), playerAt);
    QCOMPARE(bot->pos(), botAt);
    QCOMPARE(bullet->pos(), bulletAt);
    QVERIFY(grenade);
    QCOMPARE(grenade->pos(), grenadeAt);

    GameClock::setPaused(false);
    runFor(200);
    QVERIFY(player->x() > playerAt.x());
    QVERIFY(grenade && grenade->pos() != grenadeAt);
    runFor(5200);
    QVERIFY(!grenade);                                    // its 5 s ran out after all
}

void TestFlow::escPausesAndResumes()
{
    MainWindow window;
    window.show();
    window.startProgram();
    runFor(3200);                                         // past the start countdown
    MainWidget * game = window.getMainWidget();
    MapWidget * mapWidget = game->getMapWidget();
    Player * player = mapWidget->getPlayer();
    QVERIFY(player->isAlive());

    key(mapWidget, Qt::Key_D);                            // walking right...
    runFor(100);
    key(mapWidget, Qt::Key_Escape);                       // ...then pause
    QVERIFY(GameClock::isPaused());
    QVERIFY(game->getPauseMenu()->isVisible());
    const QPointF at = player->pos();
    key(mapWidget, Qt::Key_W);                            // ignored while paused
    key(mapWidget, Qt::Key_D, QEvent::KeyRelease);
    runFor(300);
    QCOMPARE(player->pos(), at);
    const int leftAtPause = mapWidget->roundMsLeft();

    key(game->getPauseMenu(), Qt::Key_Escape);            // Esc again resumes
    QVERIFY(!GameClock::isPaused());
    QVERIFY(!game->getPauseMenu()->isVisible());
    runFor(200);
    QCOMPARE(player->pos(), at);                          // the keys were let go at the pause
    QVERIFY(mapWidget->roundMsLeft() < leftAtPause);      // and the round's time runs again

    key(mapWidget, Qt::Key_Escape);
    button(game->getPauseMenu(), "Resume")->click();
    QVERIFY(!GameClock::isPaused());
}

void TestFlow::backToMenuFreezesTheGame()
{
    MainWindow window;
    window.show();
    window.startProgram();
    runFor(3200);
    MainWidget * game = window.getMainWidget();
    MapWidget * mapWidget = game->getMapWidget();
    Player * player = mapWidget->getPlayer();
    player->getHeroStats()->increaseKills();
    QPushButton * start = button(&window, "Start game");
    QVERIFY(start && !button(&window, "Continue")->isVisible());

    key(mapWidget, Qt::Key_Escape);
    button(game->getPauseMenu(), "Back to menu")->click();
    QCoreApplication::processEvents();
    QCOMPARE(window.getMainWidget(), game);               // still there, frozen
    QVERIFY(GameClock::isPaused());
    QVERIFY(!game->isVisible());
    QVERIFY(button(&window, "Continue")->isVisible());
    QCOMPARE(start->text(), QString("New game"));
    const QPointF playerAt = player->pos(), botAt = mapWidget->getBot()->pos();
    const int left = mapWidget->roundMsLeft();
    runFor(400);
    QCOMPARE(player->pos(), playerAt);
    QCOMPARE(mapWidget->getBot()->pos(), botAt);
    QCOMPARE(mapWidget->roundMsLeft(), left);

    window.showOptions();                                 // its round length can't change under it
    QVERIFY(!window.findChild<QComboBox *>()->isEnabled());
    window.backToMenu();
    QCOMPARE(window.getMainWidget(), game);               // the options' Back doesn't end it either

    button(&window, "Continue")->click();
    QVERIFY(game->isVisible());
    QVERIFY(!game->getPauseMenu()->isVisible());
    QVERIFY(!GameClock::isPaused());
    QCOMPARE(player->getHeroStats()->getKills(), 1u);
    runFor(200);
    QVERIFY(mapWidget->roundMsLeft() < left);

    key(mapWidget, Qt::Key_Escape);
    button(game->getPauseMenu(), "Back to menu")->click();
    QCoreApplication::processEvents();
    start->click();                                       // New game: the frozen one goes
    QVERIFY(window.getMainWidget() != game);
    QCOMPARE(window.findChildren<MapWidget *>().size(), 1);
    QVERIFY(!GameClock::isPaused());
    mapWidget = window.getMainWidget()->getMapWidget();
    QCOMPARE(mapWidget->getPlayer()->getHeroStats()->getKills(), 0u);
    int bots = 0;
    for (QGraphicsItem * item : mapWidget->getScene()->items())
        if (dynamic_cast<Bot *>(item))
            bots++;
    QCOMPARE(bots, 1);
    window.showOptions();
    QVERIFY(window.findChild<QComboBox *>()->isEnabled() == false);   // this new one is in progress too
    window.backToMenu();
}

void TestFlow::roundResult()
{
    HeroStats you(nullptr), bot(nullptr);
    you.setName("player");
    bot.setName("bot");
    const QVector<HeroStats *> heroes {&you, &bot};
    QCOMPARE(RoundOverWidget::resultFor(heroes, &you), QString("Draw"));
    you.increaseKills();
    QCOMPARE(RoundOverWidget::resultFor(heroes, &you), QString("You win!"));
    bot.increaseKills();
    bot.increaseKills();
    QCOMPARE(RoundOverWidget::resultFor(heroes, &you), QString("bot wins"));
}

void TestFlow::roundEndsWhenTimeIsUp()
{
    MainWindow window;
    window.show();
    window.startProgram();
    MainWidget * game = window.getMainWidget();
    MapWidget * mapWidget = game->getMapWidget();
    mapWidget->setRoundLength(1500);                      // before the countdown ends and the round starts
    runFor(3000 + 1500 + 300);

    QVERIFY(mapWidget->isRoundOver());
    QVERIFY(GameClock::isPaused());                       // everything stopped
    QVERIFY(game->getRoundOverWidget()->isVisible());
    QVERIFY(game->getRoundOverWidget()->getTitle().startsWith("Time's up - "));
    QVERIFY(game->getRoundOverWidget()->getTable().contains("player"));
    QVERIFY(game->getRoundOverWidget()->getTable().contains("bot"));
    QCOMPARE(game->getPlayerBarWidget()->getTimeLeftText(), QString("0:00"));
    key(mapWidget, Qt::Key_Escape);                       // no pause menu over the result
    QVERIFY(!game->getPauseMenu()->isVisible());

    button(game->getRoundOverWidget(), "Play again")->click();
    QCoreApplication::processEvents();
    QVERIFY(window.getMainWidget() && window.getMainWidget() != game);
    QVERIFY(!GameClock::isPaused());
    QVERIFY(!window.getMainWidget()->getMapWidget()->isRoundOver());

    // a finished round can't be continued: back to the menu ends it
    game = window.getMainWidget();
    game->getMapWidget()->setRoundLength(100);
    runFor(3000 + 100 + 300);
    QVERIFY(game->getRoundOverWidget()->isVisible());
    button(game->getRoundOverWidget(), "Back to menu")->click();
    QCoreApplication::processEvents();
    QVERIFY(!window.getMainWidget());
    QVERIFY(!button(&window, "Continue")->isVisible());
    QCOMPARE(button(&window, "New game"), nullptr);
    QVERIFY(!GameClock::isPaused());
    window.showOptions();
    QVERIFY(window.findChild<QComboBox *>()->isEnabled());
}

void TestFlow::roundDoesNotEndEarlyWhenItsTimerFiresEarly()
{
    // timers may fire a few ms early; the round used to end then, with the bar still showing 0:01
    MainWindow window;
    window.show();
    window.startProgram();
    MainWidget * game = window.getMainWidget();
    MapWidget * mapWidget = game->getMapWidget();
    mapWidget->setRoundLength(800);
    runFor(3000 + 200);
    QVERIFY(mapWidget->roundMsLeft() > 0);

    emit mapWidget->roundTimer.timeout();                 // fires ~600 ms early
    QVERIFY(!mapWidget->isRoundOver());
    QVERIFY(!GameClock::isPaused());
    QVERIFY(mapWidget->roundTimer.isActive());            // waiting out the rest

    runFor(800);
    QVERIFY(mapWidget->isRoundOver());
    QCOMPARE(mapWidget->roundMsLeft(), 0);
    QCOMPARE(game->getPlayerBarWidget()->getTimeLeftText(), QString("0:00"));
}

void TestFlow::theLastSecondsPulseRed()
{
    PlayerBarWidget bar;
    bar.show();
    const QColor usual = bar.getTimeLeftColour();
    bar.updateTimeLeft(12);
    QVERIFY(!bar.isTimeLeftPulsing());
    QCOMPARE(bar.getTimeLeftColour(), usual);
    bar.updateTimeLeft(9);                                // under 10 s
    QVERIFY(bar.isTimeLeftPulsing());
    QSet<QRgb> seen;
    for (int i = 0; i < 8; i++)
    {
        runFor(PlayerBarWidget::PULSE_MS / 8);
        const QColor c = bar.getTimeLeftColour();
        QVERIFY2(c.red() > 100 && c.green() < 60 && c.blue() < 60, qPrintable(c.name()));   // red, all along
        seen.insert(c.rgb());
    }
    QVERIFY(seen.size() >= 4);                            // and changing: pulsing
    bar.updateTimeLeft(8);                                // keeps going, not restarting each second
    QVERIFY(bar.isTimeLeftPulsing());

    GameClock::setPaused(true);                           // frozen with the game
    runFor(50);
    const QColor atPause = bar.getTimeLeftColour();
    runFor(PlayerBarWidget::PULSE_MS);
    QCOMPARE(bar.getTimeLeftColour(), atPause);
    GameClock::reset();

    bar.updateTimeLeft(0);                                // time's up: steady red
    QVERIFY(!bar.isTimeLeftPulsing());
    QCOMPARE(bar.getTimeLeftColour(), QColor(220, 0, 0));
    bar.updateTimeLeft(180);                              // a new round: back to normal
    QCOMPARE(bar.getTimeLeftColour(), usual);
}

void TestFlow::roundLengthComesFromTheOptions()
{
    MainWindow window;
    QComboBox * box = window.findChild<QComboBox *>();
    QVERIFY(box);
    QCOMPARE(box->count(), 3);
    QCOMPARE(box->currentData().toInt(), Settings::roundMinutes());

    box->setCurrentIndex(box->findData(5));
    QCOMPARE(Settings::roundMinutes(), 5);
    window.startProgram();
    QCOMPARE(window.getMainWidget()->getPlayerBarWidget()->getTimeLeftText(), QString("5:00"));
    QCOMPARE(window.getMainWidget()->getMapWidget()->roundMsLeft(), 5 * 60000);

    box->setCurrentIndex(box->findData(1));
    window.startProgram();
    QCOMPARE(window.getMainWidget()->getPlayerBarWidget()->getTimeLeftText(), QString("1:00"));

    Settings::setRoundMinutes(7);                         // not a choice: ignored
    QCOMPARE(Settings::roundMinutes(), 1);
    Settings::setRoundMinutes(Settings::DEFAULT_ROUND_MINUTES);
}

void TestFlow::botDifficultyComesFromTheOptions()
{
    QCOMPARE(Settings::botDifficulty(), Settings::BotDifficulty::Normal);     // the default
    MainWindow window;
    QComboBox * box = window.findChild<OptionsWidget *>()->getDifficultyBox();
    QCOMPARE(box->count(), 3);
    QCOMPARE(box->currentText(), QString("Normal"));
    window.showOptions();
    QVERIFY(box->isEnabled());                            // no game yet

    box->setCurrentIndex(box->findText("Easy"));
    QCOMPARE(Settings::botDifficulty(), Settings::BotDifficulty::Easy);
    window.startProgram();
    MapWidget * mapWidget = window.getMainWidget()->getMapWidget();
    QCOMPARE(mapWidget->getBotDifficulty(), Settings::BotDifficulty::Easy);
    QCOMPARE(mapWidget->getBot()->getSkill().reactionMs, Bot::skillFor(Settings::BotDifficulty::Easy).reactionMs);

    // while a game exists it is locked, like the round length
    window.showOptions();
    QVERIFY(!box->isEnabled());

    Settings::setBotDifficulty(Settings::DEFAULT_BOT_DIFFICULTY);
}

void TestFlow::eachWindowSizeIsFilledByTheGame()
{
    for (QSize size : Settings::WINDOW_SIZE_CHOICES)
    {
        Settings::setWindowSize(size);
        MainWindow window;
        window.show();
        window.startProgram();
        runFor(100);
        MapView * view = window.findChild<MapView *>();
        const QString at = QString("%1x%2").arg(size.width()).arg(size.height());
        QCOMPARE(window.size(), size);
        QCOMPARE(view->sceneRect().size(), QSizeF(GAME_VIEW_WIDTH, GAME_VIEW_HEIGHT));
        // the game fills the view one way and nearly all of it the other: bars of a few per cent at most
        const QRect area = view->mapFromScene(view->sceneRect()).boundingRect();
        const QSize viewport = view->viewport()->size();
        const bool fillsHeight = qAbs(area.height() - viewport.height()) <= 2 && area.width() >= 0.9 * viewport.width();
        const bool fillsWidth = qAbs(area.width() - viewport.width()) <= 2 && area.height() >= 0.9 * viewport.height();
        QVERIFY2(fillsHeight || fillsWidth, qPrintable(at + QString(": %1x%2 in %3x%4").arg(area.width()).arg(area.height())
                                                       .arg(viewport.width()).arg(viewport.height())));
        // and it can't be resized by hand
        QCOMPARE(window.minimumSize(), window.maximumSize());
        window.resize(size + QSize(300, 200));
        QCoreApplication::processEvents();
        QCOMPARE(window.size(), size);
    }
    Settings::setWindowSize(QSize());
}

void TestFlow::maximizedByDefaultAndRemembered()
{
    {
        MainWindow window;
        window.show();
        QTRY_VERIFY(window.isMaximized());                // the default
        QComboBox * sizes = window.findChildren<QComboBox *>().last();
        QCOMPARE(sizes->itemText(0), QString("Maximized"));
        QVERIFY(sizes->currentData().toSize().isEmpty());
        // then exactly the sizes that fit this screen (none on Qt 5's 800x600 test screen)
        const QVector<QSize> fitting = window.sizesThatFit(window.screen()->availableGeometry().size());
        QCOMPARE(sizes->count(), 1 + fitting.size());
        for (int i = 0; i < fitting.size(); i++)
            QCOMPARE(sizes->itemData(1 + i).toSize(), fitting[i]);
        window.setWindowSize(QSize(1366, 768));           // what choosing it does
        QVERIFY(!window.isMaximized());
        QCOMPARE(window.size(), QSize(1366, 768));
    }
    {
        MainWindow again;                                 // remembered
        QCOMPARE(again.size(), QSize(1366, 768));
        again.setWindowSize(QSize());
        again.show();
        QTRY_VERIFY(again.isMaximized());
    }
    // only what fits the screen's free area (this one: 1920x1080 with a 50 px taskbar)
    const QVector<QSize> fit = MainWindow().sizesThatFit(QSize(1920, 1030));
    QCOMPARE(fit, (QVector<QSize> {QSize(1280, 720), QSize(1366, 768), QSize(1600, 900)}));
    QCOMPARE(MainWindow().sizesThatFit(QSize(2560, 1400)).size(), 4);
    Settings::setWindowSize(QSize(1000, 700));            // not a choice: ignored
    QVERIFY(Settings::windowSize().isEmpty());
}

void TestFlow::anyOtherShapeZoomsToFit()
{
    // maximized or fullscreen windows are whatever the screen is: the game zooms to fit, keeping its shape
    World world;
    MapView * view = world.view();
    const QSize chrome = world.mapWidget.size() - view->viewport()->size();
    const QPair<QSize, qreal> cases[] = { {QSize(1920, 870), 1.5}, {QSize(1280, 590), 590.0 / 580}, {QSize(2400, 1160), 2.0},
                                          {QSize(900, 580), 0.75} };
    for (const auto & c : cases)
    {
        world.mapWidget.resize(c.first + chrome);
        QCoreApplication::processEvents();
        QVERIFY2(qAbs(view->zoom() - c.second) < 0.001, qPrintable(QString("%1x%2: zoom %3").arg(c.first.width()).arg(c.first.height()).arg(view->zoom())));
    }
}

void TestFlow::fullscreenWithF11OrTheOptions()
{
    Settings::setWindowSize(QSize(1280, 720));
    {
        MainWindow window;
        window.show();
        window.activateWindow();                          // shortcuts fire in the active window
        QVERIFY(QTest::qWaitForWindowActive(&window));
        QCheckBox * box = window.findChild<QCheckBox *>();
        QVERIFY(box && !box->isChecked());
        QTest::keyClick(&window, Qt::Key_F11);
        QVERIFY(window.isFullScreen());
        QVERIFY(box->isChecked());                        // the Options checkbox follows
        QVERIFY(Settings::fullscreen());
        box->setChecked(false);                           // and works itself
        QVERIFY(!window.isFullScreen());
        QVERIFY(!Settings::fullscreen());
        QCOMPARE(window.size(), QSize(1280, 720));       // back to the chosen size
        box->setChecked(true);
    }
    MainWindow again;                                     // remembered
    again.show();
    QTRY_VERIFY(again.isFullScreen());                    // (the window system settles it after showing)
    again.setFullscreen(false);
    QVERIFY(!Settings::fullscreen());
    Settings::setWindowSize(QSize());
}

int runTestFlow(int argc, char *argv[])
{
    TestFlow test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_flow.moc"
