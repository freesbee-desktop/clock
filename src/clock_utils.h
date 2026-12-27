#pragma once

#include "clock_types.h"

#include <QDateTime>
#include <QString>
#include <QVector>

namespace freesbee::clock {

QString sanitizeText(const QString &raw, int maxLength = 128);
bool isValidTimeZoneId(const QString &tzId);
bool isSafeExternalUrl(const QString &url);

// Parse human duration CLI strings: "25m", "1h30m", "90s", "90", "05:00", "1:05:00"
// Returns seconds (> 0) on success, or -1 if invalid / out of range (max 24h).
int parseDurationSeconds(const QString &spec);

QString formatStopwatchMs(qint64 ms);
QString formatCountdownSeconds(int totalSeconds);
QString formatClockTime(const QDateTime &dt, bool use24Hour);
QString formatRelativeOffset(const QDateTime &targetDt, const QDateTime &localDt, bool isLocal);
QString formatAlarmDays(int daysMask);

// When the alarm was due in (from, to]: its snooze deadline, or the latest of
// its own times on an allowed weekday, at most a day back. Invalid if none.
// Checking each second, (from, to] is the last second; after the computer
// slept, it is the whole sleep, so an alarm missed meanwhile still rings.
QDateTime alarmDueBetween(const AlarmItem &alarm, const QDateTime &from, const QDateTime &to);

QVector<WorldCity> builtinCityCatalog();
QVector<WorldCity> searchCities(const QString &query, int maxResults = 40);
WorldCity detectLocalCity();

} // namespace freesbee::clock
