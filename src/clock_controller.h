#pragma once

#include "clock_state_store.h"
#include "clock_types.h"
#include "desktop_notifier.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class ClockController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("ClockController is provided as an initial property from C++.")

    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(bool demoMode READ demoMode CONSTANT)
    Q_PROPERTY(bool startDark READ startDark CONSTANT)
    Q_PROPERTY(QString initialTab READ initialTab CONSTANT)

    Q_PROPERTY(bool use24Hour READ use24Hour WRITE setUse24Hour NOTIFY formatChanged)
    // The cities, changed only when one is added or removed, so the cards
    // stay; worldTimes, in the same order, is what changes every second.
    Q_PROPERTY(QVariantList worldClocks READ worldClocks NOTIFY worldClocksChanged)
    Q_PROPERTY(QVariantList worldTimes READ worldTimes NOTIFY worldTimesChanged)
    Q_PROPERTY(QVariantList alarms READ alarms NOTIFY alarmsChanged)

    // Stopwatch
    Q_PROPERTY(bool stopwatchRunning READ stopwatchRunning NOTIFY stopwatchChanged)
    Q_PROPERTY(bool stopwatchHasElapsed READ stopwatchHasElapsed NOTIFY stopwatchChanged)
    Q_PROPERTY(QString stopwatchText READ stopwatchText NOTIFY stopwatchChanged)
    Q_PROPERTY(QVariantList stopwatchLaps READ stopwatchLaps NOTIFY stopwatchLapsChanged)

    // Timer
    Q_PROPERTY(bool timerRunning READ timerRunning NOTIFY timerChanged)
    Q_PROPERTY(int timerTotalSeconds READ timerTotalSeconds NOTIFY timerChanged)
    Q_PROPERTY(int timerRemainingSeconds READ timerRemainingSeconds NOTIFY timerChanged)
    Q_PROPERTY(QString timerText READ timerText NOTIFY timerChanged)
    Q_PROPERTY(QString timerLabel READ timerLabel NOTIFY timerChanged)
    Q_PROPERTY(double timerProgress READ timerProgress NOTIFY timerChanged)
    Q_PROPERTY(QString timerEndsAtText READ timerEndsAtText NOTIFY timerChanged)

    // Active Alert Banner (Alarm or Timer finished)
    Q_PROPERTY(bool alertActive READ alertActive NOTIFY alertChanged)
    Q_PROPERTY(bool alertCanSnooze READ alertCanSnooze NOTIFY alertChanged)
    Q_PROPERTY(QString alertTitle READ alertTitle NOTIFY alertChanged)
    Q_PROPERTY(QString alertSubtitle READ alertSubtitle NOTIFY alertChanged)

public:
    explicit ClockController(bool demoMode = false, bool startDark = false,
                             const QString &initialTab = QStringLiteral("world"),
                             int cliTimerSeconds = -1, QObject *parent = nullptr);
    ~ClockController() override;

    QString appVersion() const;
    bool demoMode() const { return m_demoMode; }
    bool startDark() const { return m_startDark; }
    QString initialTab() const { return m_initialTab; }

    bool use24Hour() const { return m_state.use24Hour; }
    void setUse24Hour(bool v);

    QVariantList worldClocks() const { return m_worldModel; }
    QVariantList worldTimes() const { return m_worldTimes; }
    QVariantList alarms() const { return m_alarmsModel; }

    bool stopwatchRunning() const { return m_swRunning; }
    bool stopwatchHasElapsed() const { return currentStopwatchMs() > 0; }
    QString stopwatchText() const;
    QVariantList stopwatchLaps() const { return m_lapsModel; }

    bool timerRunning() const { return m_timerRunning; }
    int timerTotalSeconds() const { return m_timerTotalSec; }
    int timerRemainingSeconds() const { return m_timerRemainingSec; }
    QString timerText() const;
    QString timerLabel() const { return m_timerLabel; }
    double timerProgress() const;
    QString timerEndsAtText() const;

    bool alertActive() const { return !m_alertTitle.isEmpty(); }
    bool alertCanSnooze() const { return !m_alertAlarmId.isEmpty(); }
    QString alertTitle() const { return m_alertTitle; }
    QString alertSubtitle() const { return m_alertSubtitle; }

    // World Clock actions
    Q_INVOKABLE QVariantList searchCities(const QString &query) const;
    Q_INVOKABLE void addCity(const QString &timeZoneId, const QString &city,
                             const QString &country);
    Q_INVOKABLE void removeCity(const QString &id);

    // Alarm actions
    Q_INVOKABLE void addAlarm(int hour, int minute, const QString &label, int daysMask);
    Q_INVOKABLE void updateAlarm(const QString &id, int hour, int minute, const QString &label,
                                 int daysMask);
    Q_INVOKABLE void toggleAlarm(const QString &id);
    Q_INVOKABLE void deleteAlarm(const QString &id);

    // Stopwatch actions
    Q_INVOKABLE void toggleStopwatch();
    Q_INVOKABLE void lapStopwatch();
    Q_INVOKABLE void resetStopwatch();

    // Timer actions
    Q_INVOKABLE void setTimerPreset(int seconds, const QString &label = { });
    Q_INVOKABLE void toggleTimer();
    Q_INVOKABLE void resetTimer();
    Q_INVOKABLE void addOneMinute();

    // Alert & misc actions
    Q_INVOKABLE void snoozeAlert();
    Q_INVOKABLE void dismissAlert();
    Q_INVOKABLE void openExternalUrl(const QString &url);

signals:
    void formatChanged();
    void worldClocksChanged();
    void worldTimesChanged();
    void alarmsChanged();
    void stopwatchChanged();
    void stopwatchLapsChanged();
    void timerChanged();
    void alertChanged();

private:
    QDateTime currentReferenceTime() const;
    qint64 currentStopwatchMs() const;
    void loadDemoState();
    void saveState();
    void rebuildWorldClocks();
    void updateWorldTimes();
    void checkAlarms();
    void updateTimer();
    void startTimerClock();
    void rebuildAlarms();
    void rebuildLaps();
    void onSecondTick();
    void triggerAlert(const QString &title, const QString &subtitle, const QString &alarmId = { });

    bool m_demoMode = false;
    bool m_startDark = false;
    QString m_initialTab;

    freesbee::clock::ClockStateStore m_store;
    freesbee::clock::ClockState m_state;
    DesktopNotifier m_notifier;

    QVariantList m_worldModel;
    QVariantList m_worldTimes;
    QVariantList m_alarmsModel;

    // Stopwatch state
    bool m_swRunning = false;
    qint64 m_swAccumulatedMs = 0;
    QElapsedTimer m_swElapsed;
    QVector<freesbee::clock::StopwatchLap> m_laps;
    QVariantList m_lapsModel;

    // Timer state. While it runs, the time left comes from the wall clock and
    // m_timerEndMs, not from counting ticks: ticks drift, and none arrive
    // while the computer sleeps.
    bool m_timerRunning = false;
    qint64 m_timerEndMs = 0;
    int m_timerTotalSec = 25 * 60;
    int m_timerRemainingSec = 25 * 60;
    QString m_timerLabel;

    // Alert state
    QString m_alertTitle;
    QString m_alertSubtitle;
    QString m_alertAlarmId;
    QHash<QString, QString> m_lastFiredByAlarm;
    QDateTime m_lastAlarmCheck; // alarms due since then ring on the next tick

    QTimer m_secondTimer;
    QTimer m_swTimer;
};
