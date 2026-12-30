#include "clock_controller.h"
#include "clock_utils.h"

#include <QDesktopServices>
#include <QTimeZone>
#include <QUrl>
#include <QUuid>
#include <QVariantMap>

using namespace freesbee::clock;

namespace {
constexpr int kSnoozeSeconds = 9 * 60;
} // namespace

ClockController::ClockController(bool demoMode, bool startDark, const QString &initialTab,
                                 int cliTimerSeconds, QObject *parent)
    : QObject(parent), m_demoMode(demoMode), m_startDark(startDark), m_initialTab(initialTab)
{
    if (m_demoMode) {
        loadDemoState();
    } else {
        if (!m_store.load(&m_state)) {
            m_state.use24Hour = true;
            m_state.lastTimerSeconds = 25 * 60;
            // clang-format off
            m_state.cities = {
                {QStringLiteral("Europe/Lisbon"),    QStringLiteral("Lisbon"),   QStringLiteral("Portugal"),      QStringLiteral("Europe/Lisbon"),    false},
                {QStringLiteral("America/New_York"), QStringLiteral("New York"), QStringLiteral("United States"), QStringLiteral("America/New_York"), false},
                {QStringLiteral("Asia/Tokyo"),       QStringLiteral("Tokyo"),    QStringLiteral("Japan"),         QStringLiteral("Asia/Tokyo"),       false},
            };
            // clang-format on
        }

        // Always prepend the local system city (deduplicated against saved cities)
        const WorldCity local = detectLocalCity();
        for (int i = m_state.cities.size() - 1; i >= 0; --i) {
            if (m_state.cities[i].timeZoneId == local.timeZoneId)
                m_state.cities.removeAt(i);
        }
        m_state.cities.prepend(local);

        m_timerTotalSec = qBound(1, m_state.lastTimerSeconds, 24 * 3600);
        m_timerRemainingSec = m_timerTotalSec;
        m_timerLabel = m_state.lastTimerLabel;
    }

    if (cliTimerSeconds > 0) {
        m_initialTab = QStringLiteral("timer");
        m_timerTotalSec = cliTimerSeconds;
        m_timerRemainingSec = cliTimerSeconds;
        m_timerLabel = tr("Timer");
        startTimerClock();
    }

    rebuildWorldClocks();
    rebuildAlarms();
    rebuildLaps();

    m_secondTimer.setInterval(1000);
    m_secondTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_secondTimer, &QTimer::timeout, this, &ClockController::onSecondTick);
    m_secondTimer.start();

    m_swTimer.setInterval(33);
    connect(&m_swTimer, &QTimer::timeout, this, [this]() {
        if (m_swRunning)
            emit stopwatchChanged();
    });
}

ClockController::~ClockController()
{
    saveState();
}

QString ClockController::appVersion() const
{
    return QStringLiteral(CLOCK_VERSION);
}

void ClockController::setUse24Hour(bool v)
{
    if (m_state.use24Hour == v)
        return;
    m_state.use24Hour = v;
    saveState();
    updateWorldTimes();
    rebuildAlarms();
    emit formatChanged();
    emit timerChanged();
}

QDateTime ClockController::currentReferenceTime() const
{
    if (m_demoMode) {
        // Fixed deterministic reference time for --demo: 2026-12-27 15:52:00 UTC-3
        return QDateTime(QDate(2026, 12, 27), QTime(15, 52, 0),
                         QTimeZone::fromSecondsAheadOfUtc(-3 * 3600));
    }
    return QDateTime::currentDateTime();
}

qint64 ClockController::currentStopwatchMs() const
{
    return m_swRunning ? (m_swAccumulatedMs + m_swElapsed.elapsed()) : m_swAccumulatedMs;
}

QString ClockController::stopwatchText() const
{
    return formatStopwatchMs(currentStopwatchMs());
}

QString ClockController::timerText() const
{
    return formatCountdownSeconds(m_timerRemainingSec);
}

double ClockController::timerProgress() const
{
    if (m_timerTotalSec <= 0)
        return 0.0;
    return qBound(0.0,
                  static_cast<double>(m_timerRemainingSec) / static_cast<double>(m_timerTotalSec),
                  1.0);
}

QString ClockController::timerEndsAtText() const
{
    if (m_timerRemainingSec <= 0)
        return tr("Finished");
    const QDateTime ends = m_timerRunning ? QDateTime::fromMSecsSinceEpoch(m_timerEndMs)
                                          : currentReferenceTime().addSecs(m_timerRemainingSec);
    return tr("Ends at %1").arg(formatClockTime(ends, m_state.use24Hour));
}

QVariantList ClockController::searchCities(const QString &query) const
{
    QVariantList out;
    const QDateTime nowLocal = currentReferenceTime();
    for (const WorldCity &c : freesbee::clock::searchCities(query, 40)) {
        QVariantMap m;
        m.insert(QStringLiteral("timeZoneId"), c.timeZoneId);
        m.insert(QStringLiteral("city"), c.city);
        m.insert(QStringLiteral("country"), c.country);
        const QTimeZone tz(c.timeZoneId.toUtf8());
        const QDateTime cityDt = tz.isValid() ? nowLocal.toTimeZone(tz) : nowLocal;
        m.insert(QStringLiteral("timeText"), formatClockTime(cityDt, m_state.use24Hour));
        m.insert(QStringLiteral("zoneAbbr"), tz.isValid() ? tz.abbreviation(cityDt) : QString());
        out.append(m);
    }
    return out;
}

void ClockController::addCity(const QString &timeZoneId, const QString &city,
                              const QString &country)
{
    if (!isValidTimeZoneId(timeZoneId))
        return;
    for (const WorldCity &existing : m_state.cities) {
        if (existing.timeZoneId == timeZoneId)
            return;
    }
    WorldCity c;
    c.id = timeZoneId;
    c.timeZoneId = timeZoneId;
    c.city = sanitizeText(city, 48);
    c.country = sanitizeText(country, 48);
    if (c.city.isEmpty())
        c.city = timeZoneId;
    c.isLocal = false;
    m_state.cities.append(c);
    saveState();
    rebuildWorldClocks();
}

void ClockController::removeCity(const QString &id)
{
    for (int i = 0; i < m_state.cities.size(); ++i) {
        if (m_state.cities[i].id == id && !m_state.cities[i].isLocal) {
            m_state.cities.removeAt(i);
            saveState();
            rebuildWorldClocks();
            return;
        }
    }
}

void ClockController::addAlarm(int hour, int minute, const QString &label, int daysMask)
{
    AlarmItem a;
    a.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    a.hour = qBound(0, hour, 23);
    a.minute = qBound(0, minute, 59);
    a.label = sanitizeText(label, 64);
    if (a.label.isEmpty())
        a.label = tr("Alarm");
    a.daysMask = daysMask & 0x7F;
    a.enabled = true;
    m_state.alarms.append(a);
    saveState();
    rebuildAlarms();
}

void ClockController::updateAlarm(const QString &id, int hour, int minute, const QString &label,
                                  int daysMask)
{
    for (AlarmItem &a : m_state.alarms) {
        if (a.id == id) {
            a.hour = qBound(0, hour, 23);
            a.minute = qBound(0, minute, 59);
            a.label = sanitizeText(label, 64);
            if (a.label.isEmpty())
                a.label = tr("Alarm");
            a.daysMask = daysMask & 0x7F;
            a.snoozeUntilEpoch = 0;
            saveState();
            rebuildAlarms();
            return;
        }
    }
}

void ClockController::toggleAlarm(const QString &id)
{
    for (AlarmItem &a : m_state.alarms) {
        if (a.id == id) {
            a.enabled = !a.enabled;
            a.snoozeUntilEpoch = 0;
            saveState();
            rebuildAlarms();
            return;
        }
    }
}

void ClockController::deleteAlarm(const QString &id)
{
    for (int i = 0; i < m_state.alarms.size(); ++i) {
        if (m_state.alarms[i].id == id) {
            m_state.alarms.removeAt(i);
            saveState();
            rebuildAlarms();
            return;
        }
    }
}

void ClockController::toggleStopwatch()
{
    if (m_swRunning) {
        m_swAccumulatedMs += m_swElapsed.elapsed();
        m_swRunning = false;
        m_swTimer.stop();
    } else {
        m_swElapsed.start();
        m_swRunning = true;
        m_swTimer.start();
    }
    emit stopwatchChanged();
}

void ClockController::lapStopwatch()
{
    const qint64 total = currentStopwatchMs();
    if (total <= 0)
        return;
    const qint64 prevTotal = m_laps.isEmpty() ? 0 : m_laps.first().totalMs;
    StopwatchLap lap;
    lap.number = static_cast<int>(m_laps.size()) + 1;
    lap.totalMs = total;
    lap.splitMs = qMax<qint64>(0, total - prevTotal);
    m_laps.prepend(lap);
    rebuildLaps();
}

void ClockController::resetStopwatch()
{
    m_swRunning = false;
    m_swTimer.stop();
    m_swAccumulatedMs = 0;
    m_laps.clear();
    rebuildLaps();
    emit stopwatchChanged();
}

void ClockController::setTimerPreset(int seconds, const QString &label)
{
    const int clamped = qBound(1, seconds, 24 * 3600);
    m_timerRunning = false;
    m_timerTotalSec = clamped;
    m_timerRemainingSec = clamped;
    m_timerLabel = sanitizeText(label, 64);
    m_state.lastTimerSeconds = clamped;
    m_state.lastTimerLabel = m_timerLabel;
    saveState();
    emit timerChanged();
}

void ClockController::startTimerClock()
{
    m_timerEndMs = QDateTime::currentMSecsSinceEpoch() + qint64(m_timerRemainingSec) * 1000;
    m_timerRunning = true;
}

void ClockController::toggleTimer()
{
    if (m_timerRunning) {
        updateTimer(); // keeps what is left at the moment of pausing
        m_timerRunning = false;
    } else {
        if (m_timerRemainingSec <= 0)
            m_timerRemainingSec = m_timerTotalSec;
        startTimerClock();
    }
    emit timerChanged();
}

void ClockController::resetTimer()
{
    m_timerRunning = false;
    m_timerRemainingSec = m_timerTotalSec;
    emit timerChanged();
}

void ClockController::addOneMinute()
{
    if (m_timerRunning)
        updateTimer();
    m_timerRemainingSec = qMin(24 * 3600, m_timerRemainingSec + 60);
    if (m_timerRunning)
        startTimerClock();
    if (m_timerRemainingSec > m_timerTotalSec)
        m_timerTotalSec = m_timerRemainingSec;
    emit timerChanged();
}

void ClockController::snoozeAlert()
{
    if (!m_alertAlarmId.isEmpty()) {
        const qint64 until = QDateTime::currentSecsSinceEpoch() + kSnoozeSeconds;
        for (AlarmItem &a : m_state.alarms) {
            if (a.id == m_alertAlarmId) {
                a.snoozeUntilEpoch = until;
                a.enabled = true;
                break;
            }
        }
        saveState(); // a snooze survives quitting Clock
        rebuildAlarms();
    }
    dismissAlert();
}

void ClockController::dismissAlert()
{
    if (m_alertTitle.isEmpty())
        return;
    m_alertTitle.clear();
    m_alertSubtitle.clear();
    m_alertAlarmId.clear();
    emit alertChanged();
}

void ClockController::openExternalUrl(const QString &url)
{
    if (!isSafeExternalUrl(url))
        return;
    QDesktopServices::openUrl(QUrl(url, QUrl::StrictMode));
}

void ClockController::loadDemoState()
{
    m_state.use24Hour = true;
    // clang-format off
    m_state.cities = {
        {QStringLiteral("America/Sao_Paulo"), QStringLiteral("São Paulo"), QStringLiteral("Brazil"),        QStringLiteral("America/Sao_Paulo"), true},
        {QStringLiteral("Europe/Lisbon"),     QStringLiteral("Lisbon"),    QStringLiteral("Portugal"),      QStringLiteral("Europe/Lisbon"),     false},
        {QStringLiteral("America/New_York"),  QStringLiteral("New York"),  QStringLiteral("United States"), QStringLiteral("America/New_York"),  false},
        {QStringLiteral("Asia/Tokyo"),        QStringLiteral("Tokyo"),     QStringLiteral("Japan"),         QStringLiteral("Asia/Tokyo"),        false},
    };
    m_state.alarms = {
        {QStringLiteral("a1"), 7,  0,  QStringLiteral("Wake up"),        0x1F, true,  0},
        {QStringLiteral("a2"), 9,  30, QStringLiteral("Daily Standup"),  0x1F, true,  0},
        {QStringLiteral("a3"), 18, 0,  QStringLiteral("Stretch & walk"), 0x7F, false, 0},
    };
    // clang-format on

    // Deterministic demo stopwatch at 01:24.38 with 4 laps
    m_swAccumulatedMs = 84380;
    m_swRunning = false;
    m_laps = {
        { 4, 18920, 84380 },
        { 3, 24100, 65460 },
        { 2, 20840, 41360 },
        { 1, 20520, 20520 },
    };

    // Deterministic demo Pomodoro timer at 18:42 remaining of 25:00
    m_timerTotalSec = 25 * 60;
    m_timerRemainingSec = 18 * 60 + 42;
    m_timerLabel = QStringLiteral("Pomodoro");
    m_timerRunning = false;
}

void ClockController::saveState()
{
    if (m_demoMode)
        return;
    m_store.save(m_state);
}

// The cities themselves: rebuilt when one is added or removed, which is
// when the cards have to change.
void ClockController::rebuildWorldClocks()
{
    m_worldModel.clear();
    for (const WorldCity &c : m_state.cities) {
        QVariantMap m;
        m.insert(QStringLiteral("id"), c.id);
        m.insert(QStringLiteral("city"), c.city);
        m.insert(QStringLiteral("isLocal"), c.isLocal);
        m_worldModel.append(m);
    }
    emit worldClocksChanged();
    updateWorldTimes();
}

// What each card shows that moves with the clock, in the cities' order.
// Replacing this list every second leaves the cards (and their dials) in
// place: only their bindings re-read it.
void ClockController::updateWorldTimes()
{
    m_worldTimes.clear();
    const QDateTime localNow = currentReferenceTime();

    for (const WorldCity &c : m_state.cities) {
        const QTimeZone tz(c.timeZoneId.toUtf8());
        const QDateTime dt = (c.isLocal || !tz.isValid()) ? localNow : localNow.toTimeZone(tz);
        const int hr = dt.time().hour();
        const bool isDay = (hr >= 6 && hr < 18);

        // The abbreviation can change (summer time), so it lives here.
        QString abbr = c.isLocal ? tr("Local") : (tz.isValid() ? tz.abbreviation(dt) : QString());
        QString sub = c.country.isEmpty()
                ? abbr
                : (abbr.isEmpty() ? c.country : (c.country + QStringLiteral(" · ") + abbr));

        QVariantMap m;
        m.insert(QStringLiteral("subtitle"), sub);
        m.insert(QStringLiteral("timeText"), formatClockTime(dt, m_state.use24Hour));
        m.insert(QStringLiteral("offsetText"), formatRelativeOffset(dt, localNow, c.isLocal));
        m.insert(QStringLiteral("hour"), hr);
        m.insert(QStringLiteral("minute"), dt.time().minute());
        m.insert(QStringLiteral("isDaytime"), isDay);
        m_worldTimes.append(m);
    }
    emit worldTimesChanged();
}

void ClockController::rebuildAlarms()
{
    m_alarmsModel.clear();
    for (const AlarmItem &a : m_state.alarms) {
        const QDateTime sample(QDate::currentDate(), QTime(a.hour, a.minute));
        QVariantMap m;
        m.insert(QStringLiteral("id"), a.id);
        m.insert(QStringLiteral("hour"), a.hour);
        m.insert(QStringLiteral("minute"), a.minute);
        m.insert(QStringLiteral("timeText"), formatClockTime(sample, m_state.use24Hour));
        m.insert(QStringLiteral("label"), a.label);
        m.insert(QStringLiteral("daysMask"), a.daysMask);
        m.insert(QStringLiteral("daysText"),
                 a.snoozeUntilEpoch > 0 ? tr("Snoozed (+9 min)") : formatAlarmDays(a.daysMask));
        m.insert(QStringLiteral("enabled"), a.enabled);
        m_alarmsModel.append(m);
    }
    emit alarmsChanged();
}

void ClockController::rebuildLaps()
{
    m_lapsModel.clear();
    qint64 minSplit = -1;
    qint64 maxSplit = -1;
    if (m_laps.size() >= 2) {
        for (const StopwatchLap &l : m_laps) {
            if (minSplit < 0 || l.splitMs < minSplit)
                minSplit = l.splitMs;
            if (maxSplit < 0 || l.splitMs > maxSplit)
                maxSplit = l.splitMs;
        }
    }

    for (const StopwatchLap &l : m_laps) {
        QString tag;
        if (m_laps.size() >= 2 && minSplit != maxSplit) {
            if (l.splitMs == minSplit)
                tag = QStringLiteral("fastest");
            else if (l.splitMs == maxSplit)
                tag = QStringLiteral("slowest");
        }
        QVariantMap m;
        m.insert(QStringLiteral("label"), tr("Lap %1").arg(l.number));
        m.insert(QStringLiteral("splitText"), formatStopwatchMs(l.splitMs));
        m.insert(QStringLiteral("totalText"), formatStopwatchMs(l.totalMs));
        m.insert(QStringLiteral("tag"), tag);
        m_lapsModel.append(m);
    }
    emit stopwatchLapsChanged();
}

void ClockController::onSecondTick()
{
    if (!m_demoMode) {
        updateWorldTimes();
        checkAlarms();
    }
    updateTimer();
}

// Rings each alarm that came due since the last check: normally the last
// second, after the computer slept the whole sleep (alarmDueBetween).
void ClockController::checkAlarms()
{
    const QDateTime now = QDateTime::currentDateTime();
    // The first check also covers the minute before Clock started, so an
    // alarm set for the minute it opens in still rings.
    const QDateTime from = m_lastAlarmCheck.isValid() ? m_lastAlarmCheck : now.addSecs(-60);
    m_lastAlarmCheck = now;

    bool alarmsDirty = false;
    for (AlarmItem &a : m_state.alarms) {
        const QDateTime due = alarmDueBetween(a, from, now);
        if (!due.isValid())
            continue;
        const QString minuteKey = due.toString(QStringLiteral("yyyyMMddHHmm"));
        if (m_lastFiredByAlarm.value(a.id) == minuteKey)
            continue;
        m_lastFiredByAlarm.insert(a.id, minuteKey);
        if (a.snoozeUntilEpoch > 0)
            alarmsDirty = true;
        a.snoozeUntilEpoch = 0;
        if (a.daysMask == 0) {
            a.enabled = false;
            alarmsDirty = true;
        }
        // The time it was due, which after a sleep is not now.
        triggerAlert(a.label.isEmpty() ? tr("Alarm") : a.label,
                     formatClockTime(due, m_state.use24Hour), a.id);
    }
    if (alarmsDirty) {
        saveState();
        rebuildAlarms();
    }
}

void ClockController::updateTimer()
{
    if (!m_timerRunning)
        return;
    const qint64 leftMs = m_timerEndMs - QDateTime::currentMSecsSinceEpoch();
    // Rounded up: "0:01" shows until the last second is over.
    const int left = leftMs <= 0 ? 0 : int((leftMs + 999) / 1000);
    if (left != m_timerRemainingSec) {
        m_timerRemainingSec = left;
        emit timerChanged();
    }
    if (m_timerRemainingSec <= 0) {
        m_timerRunning = false;
        emit timerChanged();
        const QString label =
                m_timerLabel.isEmpty() ? tr("Timer finished") : tr("%1 finished").arg(m_timerLabel);
        triggerAlert(label, formatCountdownSeconds(m_timerTotalSec));
    }
}

void ClockController::triggerAlert(const QString &title, const QString &subtitle,
                                   const QString &alarmId)
{
    m_alertTitle = title;
    m_alertSubtitle = subtitle;
    m_alertAlarmId = alarmId;
    // Critical: an alarm or a finished timer gets through Do Not Disturb and
    // stays on screen until dismissed, like the banner in the window.
    m_notifier.send(title, subtitle, DesktopNotifier::Urgency::Critical);
    emit alertChanged();
}
