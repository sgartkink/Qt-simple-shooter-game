#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>

#include "ui/mainwidget.h"
#include "ui/mainmenu.h"
#include "ui/optionswidget.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    MainWidget * getMainWidget() { return mainWidget; }

public slots:
    void startProgram();
    void continueGame();
    void showOptions();
    void backToMenu();
    void leaveGame();     // from the game: frozen as it is, or ended if its round is over
    void stopProgram();
    void setFullscreen(bool on);            // also F11 and the Options checkbox; remembered
    void setWindowSize(QSize size);         // empty: maximized; or one of the common sizes, fixed; remembered

public:
    // the size choices that fit into `available` (a screen's free area) with the window's frame
    QVector<QSize> sizesThatFit(QSize available) const;

private:
    QStackedWidget * stackedWidget = new QStackedWidget(this);
    MainMenu * mainMenu = new MainMenu(this);
    MainWidget * mainWidget = nullptr;     // the game being played; a new one for every game

    void endGame();
    void applyWindowSize();
    void offerWindowSizes();

    void showMenu();
    OptionsWidget * optionsWidget = new OptionsWidget(this);
};

#endif // MAINWINDOW_H
