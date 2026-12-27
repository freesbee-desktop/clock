#pragma once

#include <QString>
#include <QVector>

namespace freesbee::clock {

struct WorldCity {
    QString id;          // unique id (usually IANA timezone ID)
    QString city;        // display name, e.g. "São Paulo"
    QString country;     // e.g. "Brazil"
    QString timeZoneId;  // IANA ID, e.g. "America/Sao_Paulo"
    bool isLocal = false;
};

struct AlarmItem {
    QString id;
    int hour = 7;          // 0..23
    int minute = 0;        // 0..59
    QString label;
    int daysMask = 0;      // bit 0 = Mon .. bit 6 = Sun; 0 = One-time
    bool enabled = true;
    qint64 snoozeUntilEpoch = 0;
};

struct StopwatchLap {
    int number = 1;
    qint64 splitMs = 0;
    qint64 totalMs = 0;
};

struct ClockState {
    bool use24Hour = true;
    QVector<WorldCity> cities;
    QVector<AlarmItem> alarms;
    int lastTimerSeconds = 25 * 60;
    QString lastTimerLabel;
};

} // namespace freesbee::clock
