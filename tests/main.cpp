#include <QApplication>
#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include <QFile>

int runTestPathfinding(int argc, char *argv[]);
int runTestWeapons(int argc, char *argv[]);
int runTestFieldOfView(int argc, char *argv[]);
int runTestBot(int argc, char *argv[]);
int runTestGame(int argc, char *argv[]);
int runTestShotMarker(int argc, char *argv[]);
int runTestFlow(int argc, char *argv[]);
int runTestSniper(int argc, char *argv[]);
int runTestHouses(int argc, char *argv[]);
int runTestSounds(int argc, char *argv[]);
int runTestFeedback(int argc, char *argv[]);
int runTestLoop(int argc, char *argv[]);
int runTestEcho(int argc, char *argv[]);

int main(int argc, char *argv[])
{
    // headless by default, so the tests also run without a display; Qt 6's offscreen screen is made 2560x1440
    // (its default, 800x600, would squeeze the fixed window sizes)
    QTemporaryDir screenConfig;
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
    {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        QFile config(screenConfig.filePath("screen.json"));
        if (!config.open(QIODevice::WriteOnly))
            qFatal("cannot write the test screen config");
        config.write(R"({"screens": [{"name": "test", "x": 0, "y": 0, "width": 2560, "height": 1440,
                         "logicalDpi": 96, "logicalBaseDpi": 96, "dpr": 1}]})");
        config.close();
        qputenv("QT_QPA_PLATFORM", ("offscreen:configfile=" + config.fileName()).toLocal8Bit());
#else
        qputenv("QT_QPA_PLATFORM", "offscreen");
#endif
    }
    QApplication app(argc, argv);

    // the options the tests change go to a throwaway folder, not the player's own settings
    QTemporaryDir settings;
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());

    int failedClasses = 0;
    for (auto run : {runTestPathfinding, runTestWeapons, runTestFieldOfView, runTestBot, runTestGame, runTestShotMarker, runTestFlow, runTestSniper, runTestHouses, runTestSounds, runTestFeedback, runTestLoop, runTestEcho})
        if (run(argc, argv) != 0)
            failedClasses++;
    return failedClasses;
}
