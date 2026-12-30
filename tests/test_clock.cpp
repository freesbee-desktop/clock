#include "clock_state_store.h"
#include "clock_utils.h"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QTemporaryDir>
#include <QTimeZone>
#include <cstdio>
#include <cstdlib>

using namespace freesbee::clock;

namespace {

int g_failures = 0;

void expect(bool cond, const char *msg)
{
    if (!cond) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_failures;
    }
}

void testFormattingAndDurationParsing()
{
    expect(parseDurationSeconds(QStringLiteral("25m")) == 1500, "parse 25m");
    expect(parseDurationSeconds(QStringLiteral("1h30m")) == 5400, "parse 1h30m");
    expect(parseDurationSeconds(QStringLiteral("90s")) == 90, "parse 90s");
    expect(parseDurationSeconds(QStringLiteral("90")) == 90, "parse plain seconds");
    expect(parseDurationSeconds(QStringLiteral("05:30")) == 330, "parse MM:SS");
    expect(parseDurationSeconds(QStringLiteral("1:05:00")) == 3900, "parse HH:MM:SS");
    expect(parseDurationSeconds(QStringLiteral("0m")) == -1, "zero duration rejected");
    expect(parseDurationSeconds(QStringLiteral("-5m")) == -1, "negative duration rejected");
    expect(parseDurationSeconds(QStringLiteral("999h")) == -1, "over-24h duration rejected");
    expect(parseDurationSeconds(QStringLiteral("abc")) == -1, "garbage duration rejected");

    expect(formatStopwatchMs(0) == QStringLiteral("00:00.00"), "stopwatch 0ms");
    expect(formatStopwatchMs(84380) == QStringLiteral("01:24.38"), "stopwatch mm:ss.cc");
    expect(formatStopwatchMs(3661500) == QStringLiteral("1:01:01.50"), "stopwatch h:mm:ss.cc");

    expect(formatCountdownSeconds(0) == QStringLiteral("00:00"), "countdown 0s");
    expect(formatCountdownSeconds(1122) == QStringLiteral("18:42"), "countdown mm:ss");
    expect(formatCountdownSeconds(3665) == QStringLiteral("1:01:05"), "countdown h:mm:ss");
}

void testWorldClocksAndAlarms()
{
    const auto found = searchCities(QStringLiteral("tokyo"));
    expect(!found.isEmpty() && found.first().timeZoneId == QStringLiteral("Asia/Tokyo"),
           "offline catalog finds Tokyo");

    const QDateTime localDt(QDate(2026, 12, 27), QTime(15, 52),
                            QTimeZone::fromSecondsAheadOfUtc(-3 * 3600));
    const QDateTime lisbonDt = localDt.toTimeZone(QTimeZone("Europe/Lisbon"));
    const QString rel = formatRelativeOffset(lisbonDt, localDt, false);
    expect(rel.contains(QStringLiteral("+3h")), "relative offset +3h computed");

    AlarmItem a;
    a.id = QStringLiteral("a1");
    a.hour = 7;
    a.minute = 30;
    a.daysMask = 0x1F; // Mon..Fri
    a.enabled = true;

    const QTimeZone utc = QTimeZone::utc();
    const auto at = [&utc](int day, int h, int m, int sec) {
        return QDateTime(QDate(2026, 12, day), QTime(h, m, sec), utc);
    };
    // 2026-12-28 is a Monday, 2026-12-27 a Sunday. Each second, the controller
    // asks about the second that just passed.
    expect(alarmDueBetween(a, at(28, 7, 29, 59), at(28, 7, 30, 0)) == at(28, 7, 30, 0),
           "weekday alarm due on Monday at its minute");
    expect(!alarmDueBetween(a, at(28, 7, 30, 0), at(28, 7, 30, 1)).isValid(),
           "the next second does not ring it again");
    expect(!alarmDueBetween(a, at(27, 7, 29, 59), at(27, 7, 30, 0)).isValid(),
           "weekday alarm skipped on Sunday");

    // Asleep from 06:00 to 08:15: the alarm still rings on waking, once,
    // with the time it was due.
    expect(alarmDueBetween(a, at(28, 6, 0, 0), at(28, 8, 15, 0)) == at(28, 7, 30, 0),
           "alarm missed during sleep rings on waking");
    // Asleep for three days: once, for the latest time only.
    expect(alarmDueBetween(a, at(25, 6, 0, 0), at(28, 8, 15, 0)) == at(28, 7, 30, 0),
           "a long sleep rings once, for the latest time");
    AlarmItem off = a;
    off.enabled = false;
    expect(!alarmDueBetween(off, at(28, 6, 0, 0), at(28, 8, 15, 0)).isValid(),
           "a disabled alarm never rings");

    // A snooze rings at its deadline instead of the alarm's own time.
    AlarmItem snoozed = a;
    snoozed.snoozeUntilEpoch = at(28, 7, 39, 0).toSecsSinceEpoch();
    expect(!alarmDueBetween(snoozed, at(28, 7, 38, 0), at(28, 7, 38, 30)).isValid(),
           "snooze waits for its deadline");
    expect(alarmDueBetween(snoozed, at(28, 7, 38, 59), at(28, 7, 39, 0)) == at(28, 7, 39, 0),
           "snooze rings at its deadline");
}

void testStopwatchFollowsLocale()
{
    QLocale::setDefault(QLocale(QLocale::Portuguese, QLocale::Brazil));
    expect(formatStopwatchMs(84380) == QStringLiteral("01:24,38"),
           "stopwatch uses the pt_BR decimal comma");
    QLocale::setDefault(QLocale::c());
    expect(formatStopwatchMs(84380) == QStringLiteral("01:24.38"),
           "stopwatch uses the C decimal point");
}

void testStateStoreAndSecurityBoundaries()
{
    QTemporaryDir tmp;
    expect(tmp.isValid(), "temp dir created");
    const QString stateFile = tmp.filePath(QStringLiteral("clock/state.json"));

    ClockState st;
    st.use24Hour = false;
    st.lastTimerSeconds = 600;
    st.lastTimerLabel = QStringLiteral("Tea");
    st.cities = {
        { QStringLiteral("Europe/Lisbon"), QStringLiteral("Lisbon"), QStringLiteral("Portugal"),
          QStringLiteral("Europe/Lisbon"), false },
    };
    st.alarms = {
        { QStringLiteral("a1"), 8, 15, QStringLiteral("Standup"), 0x1F, true, 0 },
    };

    ClockStateStore store(stateFile);
    expect(store.save(st), "ClockStateStore saves atomically");

    const QFileDevice::Permissions perms = QFileInfo(stateFile).permissions();
    expect((perms & QFileDevice::ReadGroup) == 0 && (perms & QFileDevice::ReadOther) == 0,
           "state.json is 0600 (owner-only)");

    ClockState loaded;
    expect(store.load(&loaded), "ClockStateStore reloads cleanly");
    expect(!loaded.use24Hour && loaded.lastTimerSeconds == 600 && loaded.cities.size() == 1
                   && loaded.alarms.size() == 1,
           "reloaded ClockState matches saved values");

    // Symlink refusal
    const QString sym = tmp.filePath(QStringLiteral("link.json"));
    expect(QFile::link(stateFile, sym), "create test symlink");
    ClockStateStore symStore(sym);
    expect(!symStore.load(&loaded), "refuses loading symlink state file");
    expect(!symStore.save(st), "refuses saving symlink state file");

    // Timezone & URL & Text sanitization boundaries
    expect(isValidTimeZoneId(QStringLiteral("America/Sao_Paulo")), "valid IANA zone accepted");
    expect(!isValidTimeZoneId(QStringLiteral("../../etc/passwd")), "traversal timezone rejected");
    expect(!isValidTimeZoneId(QStringLiteral("Invalid/Not_A_Zone")), "unknown timezone rejected");

    expect(isSafeExternalUrl(QStringLiteral("https://github.com/freesbee-desktop/clock")),
           "valid https URL allowed");
    expect(!isSafeExternalUrl(QStringLiteral("http://example.com/")), "http rejected");
    expect(!isSafeExternalUrl(QStringLiteral("file:///etc/passwd")), "file:// rejected");
    expect(!isSafeExternalUrl(QStringLiteral("javascript:alert(1)")), "javascript: rejected");
    expect(!isSafeExternalUrl(QStringLiteral("https://user:pass@example.com/")),
           "userinfo rejected");

    const QString clean = sanitizeText(QStringLiteral("Wake\u202Eup\u2066!\u2069\x1B[31m"), 32);
    expect(!clean.contains(QChar(0x202E)) && !clean.contains(QChar(0x2066))
                   && !clean.contains(QLatin1Char('\x1B')),
           "sanitizeText strips BiDi overrides/isolates and ANSI escapes");
}

} // namespace

int main()
{
    QLocale::setDefault(QLocale::c());

    testFormattingAndDurationParsing();
    testWorldClocksAndAlarms();
    testStopwatchFollowsLocale();
    testStateStoreAndSecurityBoundaries();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d test(s) failed.\n", g_failures);
        return EXIT_FAILURE;
    }
    std::printf("All clock_core tests passed.\n");
    return EXIT_SUCCESS;
}
