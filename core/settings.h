#ifndef SETTINGS_H
#define SETTINGS_H

#include <QVector>
#include <QSize>

// Player-chosen options, remembered between runs (an ini file in the user's config folder).
namespace Settings
{
    const QVector<int> ROUND_MINUTES_CHOICES {1, 3, 5};
    const int DEFAULT_ROUND_MINUTES = 3;

    int roundMinutes();                     // one of ROUND_MINUTES_CHOICES
    void setRoundMinutes(int minutes);      // ignored unless it is one of them

    // how good the bot is (Bot::skillFor): reaction time, aim, grenades
    enum class BotDifficulty { Easy, Normal, Hard };
    const BotDifficulty DEFAULT_BOT_DIFFICULTY = BotDifficulty::Normal;
    BotDifficulty botDifficulty();
    void setBotDifficulty(BotDifficulty difficulty);

    bool fullscreen();
    void setFullscreen(bool on);
    // the window: maximized (an empty size, the default) or one of these common sizes, fixed
    const QVector<QSize> WINDOW_SIZE_CHOICES {QSize(1280, 720), QSize(1366, 768), QSize(1600, 900), QSize(1920, 1080)};
    QSize windowSize();
    void setWindowSize(QSize size);         // ignored unless empty or one of the choices
}

#endif // SETTINGS_H
