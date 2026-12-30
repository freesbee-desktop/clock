#include "clock_utils.h"

#include <QCoreApplication>
#include <QLocale>
#include <QRegularExpression>
#include <QSet>
#include <QTimeZone>
#include <QUrl>

namespace freesbee::clock {

namespace {
constexpr int kMaxTimerSeconds = 24 * 3600;
}

QString sanitizeText(const QString &raw, int maxLength)
{
    QString out;
    out.reserve(qMin(raw.size(), maxLength));
    for (const QChar ch : raw) {
        if (out.size() >= maxLength)
            break;
        const ushort code = ch.unicode();
        if (code < 0x20 || code == 0x7F) {
            if (code == '\t' || code == '\n' || code == '\r')
                out.append(QLatin1Char(' '));
            continue;
        }
        if ((code >= 0x202A && code <= 0x202E) || (code >= 0x2066 && code <= 0x2069))
            continue;
        out.append(ch);
    }
    return out.trimmed();
}

bool isValidTimeZoneId(const QString &tzId)
{
    if (tzId.isEmpty() || tzId.size() > 64)
        return false;
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9_+\\-/]+$"));
    if (!re.match(tzId).hasMatch() || tzId.contains(QStringLiteral("..")))
        return false;
    const QTimeZone tz(tzId.toUtf8());
    return tz.isValid();
}

bool isSafeExternalUrl(const QString &url)
{
    if (url.isEmpty() || url.size() > 2048)
        return false;
    for (const QChar ch : url) {
        if (ch.unicode() <= 0x20 || ch.unicode() == 0x7F)
            return false;
    }
    const QUrl parsed(url, QUrl::StrictMode);
    if (!parsed.isValid() || parsed.scheme() != QStringLiteral("https"))
        return false;
    if (parsed.host().isEmpty() || !parsed.userInfo().isEmpty())
        return false;
    return true;
}

int parseDurationSeconds(const QString &spec)
{
    const QString s = spec.trimmed().toLower();
    if (s.isEmpty() || s.size() > 32)
        return -1;

    // Plain integer seconds
    bool okPlain = false;
    const int plain = s.toInt(&okPlain);
    if (okPlain)
        return (plain > 0 && plain <= kMaxTimerSeconds) ? plain : -1;

    // Colon format: MM:SS or HH:MM:SS
    if (s.contains(QLatin1Char(':'))) {
        const QStringList parts = s.split(QLatin1Char(':'));
        if (parts.size() != 2 && parts.size() != 3)
            return -1;
        qint64 total = 0;
        for (const QString &p : parts) {
            bool ok = false;
            const int v = p.toInt(&ok);
            if (!ok || v < 0)
                return -1;
            total = total * 60 + v;
        }
        return (total > 0 && total <= kMaxTimerSeconds) ? static_cast<int>(total) : -1;
    }

    // Token format: 1h30m, 25m, 45s, 2m30s
    static const QRegularExpression re(QStringLiteral("^(?:(\\d+)h)?(?:(\\d+)m)?(?:(\\d+)s)?$"));
    const auto m = re.match(s);
    if (!m.hasMatch())
        return -1;
    if (m.captured(1).isEmpty() && m.captured(2).isEmpty() && m.captured(3).isEmpty())
        return -1;

    const qint64 h = m.captured(1).toLongLong();
    const qint64 mi = m.captured(2).toLongLong();
    const qint64 se = m.captured(3).toLongLong();
    const qint64 total = h * 3600LL + mi * 60LL + se;
    return (total > 0 && total <= kMaxTimerSeconds) ? static_cast<int>(total) : -1;
}

QString formatStopwatchMs(qint64 ms)
{
    if (ms < 0)
        ms = 0;
    const qint64 centis = (ms / 10LL) % 100LL;
    const qint64 totalSec = ms / 1000LL;
    const qint64 hours = totalSec / 3600LL;
    const qint64 minutes = (totalSec % 3600LL) / 60LL;
    const qint64 seconds = totalSec % 60LL;

    // The hundredths follow the locale's decimal separator: 01:24.38 in
    // English, 01:24,38 in Portuguese.
    const QString point = QLocale().decimalPoint();
    if (hours > 0) {
        return QStringLiteral("%1:%2:%3%4%5")
                .arg(hours)
                .arg(minutes, 2, 10, QLatin1Char('0'))
                .arg(seconds, 2, 10, QLatin1Char('0'))
                .arg(point)
                .arg(centis, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2%3%4")
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(seconds, 2, 10, QLatin1Char('0'))
            .arg(point)
            .arg(centis, 2, 10, QLatin1Char('0'));
}

QString formatCountdownSeconds(int totalSeconds)
{
    if (totalSeconds < 0)
        totalSeconds = 0;
    const int hours = totalSeconds / 3600;
    const int minutes = (totalSeconds % 3600) / 60;
    const int seconds = totalSeconds % 60;

    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
                .arg(hours)
                .arg(minutes, 2, 10, QLatin1Char('0'))
                .arg(seconds, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2")
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(seconds, 2, 10, QLatin1Char('0'));
}

QString formatClockTime(const QDateTime &dt, bool use24Hour)
{
    if (!dt.isValid())
        return QStringLiteral("--:--");
    if (use24Hour)
        return dt.toString(QStringLiteral("HH:mm"));
    return dt.toString(QStringLiteral("h:mm AP"));
}

QString formatRelativeOffset(const QDateTime &targetDt, const QDateTime &localDt, bool isLocal)
{
    if (isLocal)
        return QCoreApplication::translate("ClockUtils", "Today · Local");

    const qint64 dayDiff = localDt.date().daysTo(targetDt.date());
    QString dayWord = QCoreApplication::translate("ClockUtils", "Today");
    if (dayDiff > 0)
        dayWord = QCoreApplication::translate("ClockUtils", "Tomorrow");
    else if (dayDiff < 0)
        dayWord = QCoreApplication::translate("ClockUtils", "Yesterday");

    const int diffSec = targetDt.offsetFromUtc() - localDt.offsetFromUtc();
    if (diffSec == 0)
        return QCoreApplication::translate("ClockUtils", "%1 · Same time").arg(dayWord);

    const QChar sign = diffSec > 0 ? QLatin1Char('+') : QLatin1Char('-');
    const int absMin = qAbs(diffSec) / 60;
    const int hrs = absMin / 60;
    const int remMin = absMin % 60;

    QString offStr = remMin == 0
            ? QStringLiteral("%1%2h").arg(sign).arg(hrs)
            : QStringLiteral("%1%2h%3m").arg(sign).arg(hrs).arg(remMin, 2, 10, QLatin1Char('0'));

    return QStringLiteral("%1 · %2").arg(dayWord, offStr);
}

QString formatAlarmDays(int daysMask)
{
    if (daysMask == 0)
        return QCoreApplication::translate("ClockUtils", "One-time");
    if ((daysMask & 0x7F) == 0x7F)
        return QCoreApplication::translate("ClockUtils", "Every day");
    if ((daysMask & 0x7F) == 0x1F)
        return QCoreApplication::translate("ClockUtils", "Mon–Fri");
    if ((daysMask & 0x7F) == 0x60)
        return QCoreApplication::translate("ClockUtils", "Weekends");

    const QStringList dayNames = {
        QCoreApplication::translate("ClockUtils", "Mon"),
        QCoreApplication::translate("ClockUtils", "Tue"),
        QCoreApplication::translate("ClockUtils", "Wed"),
        QCoreApplication::translate("ClockUtils", "Thu"),
        QCoreApplication::translate("ClockUtils", "Fri"),
        QCoreApplication::translate("ClockUtils", "Sat"),
        QCoreApplication::translate("ClockUtils", "Sun"),
    };
    QStringList chosen;
    for (int i = 0; i < 7; ++i) {
        if (daysMask & (1 << i))
            chosen.append(dayNames[i]);
    }
    return chosen.join(QStringLiteral(", "));
}

QDateTime alarmDueBetween(const AlarmItem &alarm, const QDateTime &from, const QDateTime &to)
{
    if (!alarm.enabled || !from.isValid() || !to.isValid() || to <= from)
        return { };

    // A snooze replaces the alarm's own time until it goes off.
    if (alarm.snoozeUntilEpoch > 0) {
        const QDateTime snooze =
                QDateTime::fromSecsSinceEpoch(alarm.snoozeUntilEpoch, to.timeZone());
        return snooze <= to ? snooze : QDateTime();
    }

    // The latest time the alarm was set for in (from, to]: one day back at
    // most, so waking from a long sleep rings once, not once per day missed.
    const QDateTime earliest = qMax(from, to.addDays(-1));
    for (QDate day = to.date(); day >= earliest.date(); day = day.addDays(-1)) {
        // Qt dayOfWeek: 1 = Mon .. 7 = Sun
        if (alarm.daysMask != 0 && (alarm.daysMask & (1 << (day.dayOfWeek() - 1))) == 0)
            continue;
        const QDateTime at(day, QTime(alarm.hour, alarm.minute), to.timeZone());
        if (at.isValid() && at > earliest && at <= to)
            return at;
    }
    return { };
}

QVector<WorldCity> builtinCityCatalog()
{
    // clang-format off
    static const QVector<WorldCity> catalog = {
        {QStringLiteral("America/Sao_Paulo"),      QStringLiteral("São Paulo"),      QStringLiteral("Brazil"),         QStringLiteral("America/Sao_Paulo"),      false},
        {QStringLiteral("America/Recife"),         QStringLiteral("Recife"),         QStringLiteral("Brazil"),         QStringLiteral("America/Recife"),         false},
        {QStringLiteral("America/Manaus"),         QStringLiteral("Manaus"),         QStringLiteral("Brazil"),         QStringLiteral("America/Manaus"),         false},
        {QStringLiteral("America/Buenos_Aires"),   QStringLiteral("Buenos Aires"),   QStringLiteral("Argentina"),      QStringLiteral("America/Buenos_Aires"),   false},
        {QStringLiteral("America/Santiago"),       QStringLiteral("Santiago"),       QStringLiteral("Chile"),          QStringLiteral("America/Santiago"),       false},
        {QStringLiteral("America/Bogota"),         QStringLiteral("Bogotá"),         QStringLiteral("Colombia"),       QStringLiteral("America/Bogota"),         false},
        {QStringLiteral("America/Mexico_City"),    QStringLiteral("Mexico City"),    QStringLiteral("Mexico"),         QStringLiteral("America/Mexico_City"),    false},
        {QStringLiteral("America/New_York"),       QStringLiteral("New York"),       QStringLiteral("United States"),  QStringLiteral("America/New_York"),       false},
        {QStringLiteral("America/Chicago"),        QStringLiteral("Chicago"),        QStringLiteral("United States"),  QStringLiteral("America/Chicago"),        false},
        {QStringLiteral("America/Denver"),         QStringLiteral("Denver"),         QStringLiteral("United States"),  QStringLiteral("America/Denver"),         false},
        {QStringLiteral("America/Los_Angeles"),    QStringLiteral("Los Angeles"),    QStringLiteral("United States"),  QStringLiteral("America/Los_Angeles"),    false},
        {QStringLiteral("America/Toronto"),        QStringLiteral("Toronto"),        QStringLiteral("Canada"),         QStringLiteral("America/Toronto"),        false},
        {QStringLiteral("America/Vancouver"),      QStringLiteral("Vancouver"),      QStringLiteral("Canada"),         QStringLiteral("America/Vancouver"),      false},
        {QStringLiteral("Europe/Lisbon"),          QStringLiteral("Lisbon"),         QStringLiteral("Portugal"),       QStringLiteral("Europe/Lisbon"),          false},
        {QStringLiteral("Europe/London"),          QStringLiteral("London"),         QStringLiteral("United Kingdom"), QStringLiteral("Europe/London"),          false},
        {QStringLiteral("Europe/Dublin"),          QStringLiteral("Dublin"),         QStringLiteral("Ireland"),        QStringLiteral("Europe/Dublin"),          false},
        {QStringLiteral("Europe/Madrid"),          QStringLiteral("Madrid"),         QStringLiteral("Spain"),          QStringLiteral("Europe/Madrid"),          false},
        {QStringLiteral("Europe/Paris"),           QStringLiteral("Paris"),          QStringLiteral("France"),         QStringLiteral("Europe/Paris"),           false},
        {QStringLiteral("Europe/Berlin"),          QStringLiteral("Berlin"),         QStringLiteral("Germany"),        QStringLiteral("Europe/Berlin"),          false},
        {QStringLiteral("Europe/Amsterdam"),       QStringLiteral("Amsterdam"),      QStringLiteral("Netherlands"),    QStringLiteral("Europe/Amsterdam"),       false},
        {QStringLiteral("Europe/Zurich"),          QStringLiteral("Zurich"),         QStringLiteral("Switzerland"),    QStringLiteral("Europe/Zurich"),          false},
        {QStringLiteral("Europe/Rome"),            QStringLiteral("Rome"),           QStringLiteral("Italy"),          QStringLiteral("Europe/Rome"),            false},
        {QStringLiteral("Europe/Stockholm"),       QStringLiteral("Stockholm"),      QStringLiteral("Sweden"),         QStringLiteral("Europe/Stockholm"),       false},
        {QStringLiteral("Europe/Warsaw"),          QStringLiteral("Warsaw"),         QStringLiteral("Poland"),         QStringLiteral("Europe/Warsaw"),          false},
        {QStringLiteral("Europe/Athens"),          QStringLiteral("Athens"),         QStringLiteral("Greece"),         QStringLiteral("Europe/Athens"),          false},
        {QStringLiteral("Europe/Istanbul"),        QStringLiteral("Istanbul"),       QStringLiteral("Türkiye"),        QStringLiteral("Europe/Istanbul"),        false},
        {QStringLiteral("Africa/Cairo"),           QStringLiteral("Cairo"),          QStringLiteral("Egypt"),          QStringLiteral("Africa/Cairo"),           false},
        {QStringLiteral("Africa/Johannesburg"),    QStringLiteral("Johannesburg"),   QStringLiteral("South Africa"),   QStringLiteral("Africa/Johannesburg"),    false},
        {QStringLiteral("Asia/Dubai"),             QStringLiteral("Dubai"),          QStringLiteral("UAE"),            QStringLiteral("Asia/Dubai"),             false},
        {QStringLiteral("Asia/Kolkata"),           QStringLiteral("Mumbai"),         QStringLiteral("India"),          QStringLiteral("Asia/Kolkata"),           false},
        {QStringLiteral("Asia/Bangkok"),           QStringLiteral("Bangkok"),        QStringLiteral("Thailand"),       QStringLiteral("Asia/Bangkok"),           false},
        {QStringLiteral("Asia/Singapore"),         QStringLiteral("Singapore"),      QStringLiteral("Singapore"),      QStringLiteral("Asia/Singapore"),         false},
        {QStringLiteral("Asia/Shanghai"),          QStringLiteral("Shanghai"),       QStringLiteral("China"),          QStringLiteral("Asia/Shanghai"),          false},
        {QStringLiteral("Asia/Hong_Kong"),         QStringLiteral("Hong Kong"),      QStringLiteral("China"),          QStringLiteral("Asia/Hong_Kong"),         false},
        {QStringLiteral("Asia/Taipei"),            QStringLiteral("Taipei"),         QStringLiteral("Taiwan"),         QStringLiteral("Asia/Taipei"),            false},
        {QStringLiteral("Asia/Seoul"),             QStringLiteral("Seoul"),          QStringLiteral("South Korea"),    QStringLiteral("Asia/Seoul"),             false},
        {QStringLiteral("Asia/Tokyo"),             QStringLiteral("Tokyo"),          QStringLiteral("Japan"),          QStringLiteral("Asia/Tokyo"),             false},
        {QStringLiteral("Australia/Sydney"),       QStringLiteral("Sydney"),         QStringLiteral("Australia"),      QStringLiteral("Australia/Sydney"),       false},
        {QStringLiteral("Australia/Melbourne"),    QStringLiteral("Melbourne"),      QStringLiteral("Australia"),      QStringLiteral("Australia/Melbourne"),    false},
        {QStringLiteral("Pacific/Auckland"),       QStringLiteral("Auckland"),       QStringLiteral("New Zealand"),    QStringLiteral("Pacific/Auckland"),       false},
        {QStringLiteral("UTC"),                    QStringLiteral("UTC"),            QStringLiteral("Coordinated Universal Time"), QStringLiteral("UTC"), false},
    };
    // clang-format on
    return catalog;
}

QVector<WorldCity> searchCities(const QString &query, int maxResults)
{
    const QString q = query.trimmed().toLower();
    QVector<WorldCity> results;
    QSet<QString> seen;

    for (const WorldCity &c : builtinCityCatalog()) {
        if (results.size() >= maxResults)
            break;
        if (!isValidTimeZoneId(c.timeZoneId))
            continue;
        if (q.isEmpty() || c.city.toLower().contains(q) || c.country.toLower().contains(q)
            || c.timeZoneId.toLower().contains(q)) {
            results.append(c);
            seen.insert(c.timeZoneId);
        }
    }

    // Fallback search across all IANA zones known to Qt
    if (!q.isEmpty() && results.size() < maxResults) {
        const auto allZones = QTimeZone::availableTimeZoneIds();
        for (const QByteArray &rawId : allZones) {
            if (results.size() >= maxResults)
                break;
            const QString id = QString::fromUtf8(rawId);
            if (seen.contains(id) || !id.contains(QLatin1Char('/')))
                continue;
            if (id.toLower().contains(q)) {
                QString city = id.section(QLatin1Char('/'), -1);
                city.replace(QLatin1Char('_'), QLatin1Char(' '));
                const QString region = id.section(QLatin1Char('/'), 0, 0);
                results.append(WorldCity{ id, sanitizeText(city, 48), sanitizeText(region, 48), id,
                                          false });
                seen.insert(id);
            }
        }
    }
    return results;
}

WorldCity detectLocalCity()
{
    const QTimeZone sysTz = QTimeZone::systemTimeZone();
    const QString sysId = QString::fromUtf8(sysTz.id());

    for (WorldCity c : builtinCityCatalog()) {
        if (c.timeZoneId == sysId) {
            c.isLocal = true;
            return c;
        }
    }

    QString city = sysId.contains(QLatin1Char('/')) ? sysId.section(QLatin1Char('/'), -1) : sysId;
    city.replace(QLatin1Char('_'), QLatin1Char(' '));
    if (city.isEmpty())
        city = QCoreApplication::translate("ClockUtils", "Local");
    return WorldCity{ sysId.isEmpty() ? QStringLiteral("local") : sysId, sanitizeText(city, 48),
                      QCoreApplication::translate("ClockUtils", "Local"),
                      sysId.isEmpty() ? QStringLiteral("UTC") : sysId, true };
}

} // namespace freesbee::clock
