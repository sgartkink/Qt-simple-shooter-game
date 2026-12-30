#ifndef OPTIONSWIDGET_H
#define OPTIONSWIDGET_H

#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QCheckBox>
#include <QHBoxLayout>

class OptionsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit OptionsWidget(QWidget *parent = nullptr, Qt::WindowFlags f = Qt::WindowFlags());

private:
    QVBoxLayout *qvBoxLayout = new QVBoxLayout(this);
    QLabel lUp {"Up: W"};
    QLabel lDown {"Down: S"};
    QLabel lRight {"Right: D"};
    QLabel lLeft {"Left: A"};
    QLabel lReload {"Reload: R"};
    QLabel lGrenade {"Start throwing grenade: Q (hold to throw stronger)"};
    QLabel lChest {"Open a chest or a door: E"};
    QLabel lGuns {"1 - PISTOL, 2 - RIFLE, 3 - SHOTGUN, 4 - SNIPER RIFLE"};
    QLabel lScope {"Sniper rifle: right click to look through the scope, hold Shift to move the view with the mouse"};
    QLabel lLeaderboard {"Show leaderboard: X"};
    QLabel lSneak {"Sneak (half speed, no footsteps): hold Ctrl"};
    QLabel lEcho {"Echo: F (it repeats your last 5 seconds and fools enemies; F again to take its place)"};
    QLabel lPause {"Pause: Esc"};

    QHBoxLayout * roundLayout = new QHBoxLayout();
    QLabel lRoundLength {"Round length:"};
    QComboBox * roundLength = new QComboBox();
    QCheckBox * fullscreen = new QCheckBox("Fullscreen (F11)");
    QHBoxLayout * windowSizeLayout = new QHBoxLayout();
    QLabel lWindowSize {"Window size:"};
    QComboBox * windowSize = new QComboBox();
    QLabel lRoundLocked {"(a game is in progress: start a new game to change it)"};
    QHBoxLayout * difficultyLayout = new QHBoxLayout();
    QLabel lDifficulty {"Bot difficulty:"};
    QComboBox * difficulty = new QComboBox();
    QLabel lDifficultyLocked {"(a game is in progress: start a new game to change it)"};

public:
    QComboBox * getRoundLengthBox() { return roundLength; }
    QComboBox * getDifficultyBox() { return difficulty; }
    // a game is frozen behind the menu: its round length and bot difficulty can't change under it
    void setRoundLengthLocked(bool locked);
    void setFullscreenChecked(bool on);     // without emitting fullscreenToggled
    // the sizes on offer, as (label, size; empty = maximized), and the current one; without emitting windowSizeChosen
    void setWindowSizes(const QVector<QPair<QString, QSize>> & sizes, QSize current);
    QComboBox * getWindowSizeBox() { return windowSize; }

signals:
    void backClicked();
    void fullscreenToggled(bool on);
    void windowSizeChosen(QSize size);

private:

    QPushButton * bBack = new QPushButton("Back");
};

#endif // OPTIONSWIDGET_H
