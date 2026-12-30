#include "clock_controller.h"
#include "clock_utils.h"

#include <freesbee/application.h>

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QTranslator>

namespace {

bool loadTranslation(QTranslator &translator)
{
    const QLocale loc = QLocale::system();
    const QStringList dirs = {
        QStringLiteral(CLOCK_BUILD_TRANSLATIONS),
        QStringLiteral(CLOCK_INSTALL_TRANSLATIONS),
        QCoreApplication::applicationDirPath() + QStringLiteral("/translations"),
    };
    for (const QString &dir : dirs) {
        if (!QDir(dir).exists())
            continue;
        if (translator.load(loc, QStringLiteral("freesbee-clock"), QStringLiteral("_"), dir))
            return true;
    }
    return false;
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-clock"));
    app.setApplicationVersion(QStringLiteral(CLOCK_VERSION));
    app.setOrganizationName(QStringLiteral("Freesbee"));
    app.setDesktopFileName(QStringLiteral("freesbee-clock"));
    app.setWindowIcon(
            QIcon(QStringLiteral(":/qt/qml/Freesbee/Clock/assets/icons/freesbee-clock.svg")));

    QTranslator translator;
    if (loadTranslation(translator))
        app.installTranslator(&translator);

    app.setApplicationDisplayName(QCoreApplication::translate("main", "Clock"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate(
            "main", "World clocks, alarms, stopwatch, and timer for Freesbee."));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption demoOpt(
            QStringLiteral("demo"),
            QCoreApplication::translate(
                    "main", "Run with deterministic sample clocks, alarms, laps, and timer."));
    QCommandLineOption darkOpt(QStringLiteral("dark"),
                               QCoreApplication::translate("main", "Start in dark mode."));
    QCommandLineOption tabOpt(
            QStringLiteral("tab"),
            QCoreApplication::translate("main", "Initial tab: world, alarms, stopwatch, or timer."),
            QStringLiteral("tab"), QStringLiteral("world"));
    QCommandLineOption timerOpt(
            QStringLiteral("timer"),
            QCoreApplication::translate("main",
                                        "Start a countdown immediately (e.g. 25m, 90s, 1h15m)."),
            QStringLiteral("duration"));

    parser.addOption(demoOpt);
    parser.addOption(darkOpt);
    parser.addOption(tabOpt);
    parser.addOption(timerOpt);
    parser.process(app);

    const bool demoMode = parser.isSet(demoOpt);
    const bool startDark = parser.isSet(darkOpt);

    QString initialTab = parser.value(tabOpt).trimmed().toLower();
    if (initialTab != QStringLiteral("world") && initialTab != QStringLiteral("alarms")
        && initialTab != QStringLiteral("stopwatch") && initialTab != QStringLiteral("timer")) {
        initialTab = QStringLiteral("world");
    }

    const int cliTimerSec = parser.isSet(timerOpt)
            ? freesbee::clock::parseDurationSeconds(parser.value(timerOpt))
            : -1;

    ClockController controller(demoMode, startDark, initialTab, cliTimerSec);

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);

    QObject::connect(
            &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
            []() { QCoreApplication::exit(1); }, Qt::QueuedConnection);

    engine.setInitialProperties(
            { { QStringLiteral("controller"), QVariant::fromValue(&controller) } });
    engine.loadFromModule(QStringLiteral("Freesbee.Clock"), QStringLiteral("Main"));

    return app.exec();
}
