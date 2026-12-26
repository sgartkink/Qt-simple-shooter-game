#include "core/settings.h"

#include <QSettings>

namespace
{
    const char * ORGANIZATION = "simple-shooter";
    const char * APPLICATION = "shooter";
    const char * ROUND_MINUTES_KEY = "round/minutes";
    const char * BOT_DIFFICULTY_KEY = "bot/difficulty";
}

int Settings::roundMinutes()
{
    QSettings store(QSettings::IniFormat, QSettings::UserScope, ORGANIZATION, APPLICATION);
    const int minutes = store.value(ROUND_MINUTES_KEY, DEFAULT_ROUND_MINUTES).toInt();
    return ROUND_MINUTES_CHOICES.contains(minutes) ? minutes : DEFAULT_ROUND_MINUTES;
}

void Settings::setRoundMinutes(int minutes)
{
    if (!ROUND_MINUTES_CHOICES.contains(minutes))
        return;
    QSettings store(QSettings::IniFormat, QSettings::UserScope, ORGANIZATION, APPLICATION);
    store.setValue(ROUND_MINUTES_KEY, minutes);
}

Settings::BotDifficulty Settings::botDifficulty()
{
    QSettings store(QSettings::IniFormat, QSettings::UserScope, ORGANIZATION, APPLICATION);
    const int stored = store.value(BOT_DIFFICULTY_KEY, int(DEFAULT_BOT_DIFFICULTY)).toInt();
    if (stored < int(BotDifficulty::Easy) || stored > int(BotDifficulty::Hard))
        return DEFAULT_BOT_DIFFICULTY;
    return BotDifficulty(stored);
}

void Settings::setBotDifficulty(BotDifficulty difficulty)
{
    QSettings store(QSettings::IniFormat, QSettings::UserScope, ORGANIZATION, APPLICATION);
    store.setValue(BOT_DIFFICULTY_KEY, int(difficulty));
}

bool Settings::fullscreen()
{
    QSettings store(QSettings::IniFormat, QSettings::UserScope, ORGANIZATION, APPLICATION);
    return store.value("window/fullscreen", false).toBool();
}

void Settings::setFullscreen(bool on)
{
    QSettings store(QSettings::IniFormat, QSettings::UserScope, ORGANIZATION, APPLICATION);
    store.setValue("window/fullscreen", on);
}

QSize Settings::windowSize()
{
    QSettings store(QSettings::IniFormat, QSettings::UserScope, ORGANIZATION, APPLICATION);
    const QSize size = store.value("window/size", QSize()).toSize();
    return WINDOW_SIZE_CHOICES.contains(size) ? size : QSize();
}

void Settings::setWindowSize(QSize size)
{
    if (!size.isEmpty() && !WINDOW_SIZE_CHOICES.contains(size))
        return;
    QSettings store(QSettings::IniFormat, QSettings::UserScope, ORGANIZATION, APPLICATION);
    store.setValue("window/size", size);
}
