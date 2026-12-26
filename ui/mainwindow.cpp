#include "ui/mainwindow.h"
#include "core/global_consts.h"
#include "core/gameclock.h"
#include "core/settings.h"

#include <QApplication>
#include <QScreen>
#include <QShortcut>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent)
{
    setWindowTitle("Shooter");
    if (Settings::fullscreen())
        setWindowState(windowState() | Qt::WindowFullScreen);
    else
        applyWindowSize();

    stackedWidget->addWidget(mainMenu);
    stackedWidget->addWidget(optionsWidget);
    stackedWidget->setCurrentWidget(mainMenu);

    setCentralWidget(stackedWidget);

    connect(mainMenu, &MainMenu::continueClicked, this, &MainWindow::continueGame);
    connect(mainMenu, &MainMenu::startClicked, this, &MainWindow::startProgram);
    connect(mainMenu, &MainMenu::optionsClicked, this, &MainWindow::showOptions);
    connect(mainMenu, &MainMenu::exitClicked, this, &MainWindow::stopProgram);
    connect(optionsWidget, &OptionsWidget::backClicked, this, &MainWindow::backToMenu);
    connect(optionsWidget, &OptionsWidget::fullscreenToggled, this, &MainWindow::setFullscreen);
    connect(optionsWidget, &OptionsWidget::windowSizeChosen, this, &MainWindow::setWindowSize);
    offerWindowSizes();
    optionsWidget->setFullscreenChecked(Settings::fullscreen());
    QShortcut * f11 = new QShortcut(QKeySequence(Qt::Key_F11), this);
    f11->setContext(Qt::ApplicationShortcut);
    connect(f11, &QShortcut::activated, this, [this]() { setFullscreen(!isFullScreen()); });
}

void MainWindow::startProgram()
{
    endGame();
    mainWidget = new MainWidget(this);
    mainWidget->setMouseTracking(true);
    // queued: both are clicked inside the game, which goes away with them
    connect(mainWidget, &MainWidget::backToMenuRequested, this, &MainWindow::leaveGame, Qt::QueuedConnection);
    connect(mainWidget, &MainWidget::playAgainRequested, this, &MainWindow::startProgram, Qt::QueuedConnection);
    stackedWidget->addWidget(mainWidget);
    stackedWidget->setCurrentWidget(mainWidget);

    MapWidget * mapWidget = mainWidget->getMapWidget();
    mapWidget->setRoundLength(Settings::roundMinutes() * 60000);
    mapWidget->setBotDifficulty(Settings::botDifficulty());
    mapWidget->start();
    mapWidget->focusGame();
}

QVector<QSize> MainWindow::sizesThatFit(QSize available) const
{
    // the window's frame (title bar) as the window system draws it; before it is shown, a usual title bar
    const QSize frame = isVisible() && frameGeometry().size() != size() ? frameGeometry().size() - size() : QSize(0, 30);
    QVector<QSize> fitting;
    for (QSize size : Settings::WINDOW_SIZE_CHOICES)
        if (size.width() + frame.width() <= available.width() && size.height() + frame.height() <= available.height())
            fitting.append(size);
    return fitting;
}

void MainWindow::offerWindowSizes()
{
    QVector<QPair<QString, QSize>> sizes {{"Maximized", QSize()}};
    const QSize available = screen() ? screen()->availableGeometry().size() : QSize(1920, 1080);
    for (QSize size : sizesThatFit(available))
        sizes.append({QString("%1 \u00d7 %2").arg(size.width()).arg(size.height()), size});
    optionsWidget->setWindowSizes(sizes, Settings::windowSize());
}

void MainWindow::applyWindowSize()
{
    if (isFullScreen())
        return;                         // applied again when leaving fullscreen
    const QSize chosen = Settings::windowSize();
    if (chosen.isEmpty())
    {
        setMinimumSize(0, 0);
        setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
        setWindowState(windowState() | Qt::WindowMaximized);
    }
    else
    {
        setWindowState(windowState() & ~Qt::WindowMaximized);
        setFixedSize(chosen);           // not to be resized by hand
    }
}

void MainWindow::setWindowSize(QSize size)
{
    Settings::setWindowSize(size);
    applyWindowSize();
}

void MainWindow::endGame()
{
    // the game and everything in it is freed; the clock runs again for the next one
    if (mainWidget)
    {
        stackedWidget->removeWidget(mainWidget);
        delete mainWidget;
        mainWidget = nullptr;
    }
    GameClock::reset();
    mainMenu->setGameInProgress(false);
}

void MainWindow::continueGame()
{
    if (!mainWidget)
        return;
    stackedWidget->setCurrentWidget(mainWidget);
    mainWidget->resume();
}

void MainWindow::leaveGame()
{
    // left from the pause menu the game is already paused and stays so behind the menu; a finished round can't go on
    if (mainWidget && mainWidget->getMapWidget()->isRoundOver())
        endGame();
    else if (mainWidget)
        mainWidget->pause();
    showMenu();
}

void MainWindow::showOptions()
{
    optionsWidget->setRoundLengthLocked(mainWidget != nullptr);
    stackedWidget->setCurrentWidget(optionsWidget);
}

void MainWindow::backToMenu()
{
    showMenu();
}

void MainWindow::showMenu()
{
    mainMenu->setGameInProgress(mainWidget != nullptr);
    stackedWidget->setCurrentWidget(mainMenu);
}

void MainWindow::setFullscreen(bool on)
{
    if (on)
    {
        setMinimumSize(0, 0);
        setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
        showFullScreen();
    }
    else
    {
        setWindowState(windowState() & ~Qt::WindowFullScreen);
        applyWindowSize();
        show();
    }
    Settings::setFullscreen(on);
    optionsWidget->setFullscreenChecked(on);
}

void MainWindow::stopProgram()
{
    qApp->quit();
}

MainWindow::~MainWindow()
{
    endGame();          // first: it updates the menu
    delete mainMenu;
    delete optionsWidget;
}
