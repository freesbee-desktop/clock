#include "clock_state_store.h"
#include "clock_utils.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <utility>

namespace freesbee::clock {

namespace {
constexpr int kMaxCities = 32;
constexpr int kMaxAlarms = 64;
constexpr qint64 kMaxStateBytes = 1024LL * 1024LL;
} // namespace

ClockStateStore::ClockStateStore(const QString &stateFilePath)
    : m_path(stateFilePath.isEmpty() ? defaultStateFilePath() : stateFilePath)
{
}

QString ClockStateStore::defaultStateFilePath()
{
    QString stateRoot = qEnvironmentVariable("XDG_STATE_HOME");
    if (stateRoot.isEmpty())
        stateRoot = QDir::homePath() + QStringLiteral("/.local/state");
    return QDir::cleanPath(stateRoot + QStringLiteral("/freesbee-clock/state.json"));
}

bool ClockStateStore::load(ClockState *stateOut) const
{
    if (!stateOut)
        return false;

    const QFileInfo fi(m_path);
    if (!fi.exists() || !fi.isFile() || fi.isSymLink() || fi.size() > kMaxStateBytes)
        return false;

    QFile f(m_path);
    if (!f.open(QIODevice::ReadOnly))
        return false;

    const QJsonDocument doc = QJsonDocument::fromJson(f.read(kMaxStateBytes));
    if (!doc.isObject())
        return false;

    const QJsonObject root = doc.object();
    ClockState st;
    st.use24Hour = root.value(QStringLiteral("use24Hour")).toBool(true);
    st.lastTimerSeconds =
            qBound(1, root.value(QStringLiteral("lastTimerSeconds")).toInt(25 * 60), 24 * 3600);
    st.lastTimerLabel = sanitizeText(root.value(QStringLiteral("lastTimerLabel")).toString(), 64);

    const QJsonArray citiesArr = root.value(QStringLiteral("cities")).toArray();
    for (const auto &val : citiesArr) {
        if (st.cities.size() >= kMaxCities)
            break;
        if (!val.isObject())
            continue;
        const QJsonObject o = val.toObject();
        const QString tz = o.value(QStringLiteral("timeZoneId")).toString();
        if (!isValidTimeZoneId(tz))
            continue;
        WorldCity c;
        c.id = tz;
        c.timeZoneId = tz;
        c.city = sanitizeText(o.value(QStringLiteral("city")).toString(), 48);
        c.country = sanitizeText(o.value(QStringLiteral("country")).toString(), 48);
        if (c.city.isEmpty())
            c.city = tz;
        st.cities.append(c);
    }

    const QJsonArray alarmsArr = root.value(QStringLiteral("alarms")).toArray();
    for (const auto &val : alarmsArr) {
        if (st.alarms.size() >= kMaxAlarms)
            break;
        if (!val.isObject())
            continue;
        const QJsonObject o = val.toObject();
        const int h = o.value(QStringLiteral("hour")).toInt(-1);
        const int m = o.value(QStringLiteral("minute")).toInt(-1);
        if (h < 0 || h > 23 || m < 0 || m > 59)
            continue;
        AlarmItem a;
        a.id = sanitizeText(o.value(QStringLiteral("id")).toString(), 48);
        if (a.id.isEmpty())
            a.id = QStringLiteral("alarm-%1").arg(st.alarms.size() + 1);
        a.hour = h;
        a.minute = m;
        a.label = sanitizeText(o.value(QStringLiteral("label")).toString(), 64);
        a.daysMask = o.value(QStringLiteral("daysMask")).toInt(0) & 0x7F;
        a.enabled = o.value(QStringLiteral("enabled")).toBool(true);
        st.alarms.append(a);
    }

    *stateOut = std::move(st);
    return true;
}

bool ClockStateStore::save(const ClockState &state) const
{
    const QFileInfo fi(m_path);
    if (fi.exists() && fi.isSymLink())
        return false;

    const QString dirPath = fi.absolutePath();
    QDir dir;
    if (!dir.mkpath(dirPath))
        return false;
    QFile::setPermissions(dirPath,
                          QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);

    QJsonArray citiesArr;
    for (const WorldCity &c : state.cities) {
        if (c.isLocal || !isValidTimeZoneId(c.timeZoneId))
            continue;
        QJsonObject o;
        o.insert(QStringLiteral("city"), c.city);
        o.insert(QStringLiteral("country"), c.country);
        o.insert(QStringLiteral("timeZoneId"), c.timeZoneId);
        citiesArr.append(o);
    }

    QJsonArray alarmsArr;
    for (const AlarmItem &a : state.alarms) {
        QJsonObject o;
        o.insert(QStringLiteral("id"), a.id);
        o.insert(QStringLiteral("hour"), a.hour);
        o.insert(QStringLiteral("minute"), a.minute);
        o.insert(QStringLiteral("label"), a.label);
        o.insert(QStringLiteral("daysMask"), a.daysMask & 0x7F);
        o.insert(QStringLiteral("enabled"), a.enabled);
        alarmsArr.append(o);
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("use24Hour"), state.use24Hour);
    root.insert(QStringLiteral("lastTimerSeconds"), state.lastTimerSeconds);
    root.insert(QStringLiteral("lastTimerLabel"), state.lastTimerLabel);
    root.insert(QStringLiteral("cities"), citiesArr);
    root.insert(QStringLiteral("alarms"), alarmsArr);

    QSaveFile out(m_path);
    if (!out.open(QIODevice::WriteOnly))
        return false;
    out.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!out.commit())
        return false;

    QFile::setPermissions(m_path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    return true;
}

} // namespace freesbee::clock
