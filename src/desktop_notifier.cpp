#include "desktop_notifier.h"

#include <QGuiApplication>
#include <QVariantList>
#include <QVariantMap>

#if FREESBEE_CLOCK_HAS_DBUS
#include <QDBusConnection>
#include <QDBusInterface>
#endif

DesktopNotifier::DesktopNotifier(QObject *parent)
    : QObject(parent)
{
}

void DesktopNotifier::send(const QString &title, const QString &body, Urgency urgency)
{
#if FREESBEE_CLOCK_HAS_DBUS
    QDBusInterface iface(QStringLiteral("org.freedesktop.Notifications"),
                         QStringLiteral("/org/freedesktop/Notifications"),
                         QStringLiteral("org.freedesktop.Notifications"),
                         QDBusConnection::sessionBus());
    if (iface.isValid()) {
        QVariantMap hints;
        // The spec types urgency as a byte.
        hints.insert(QStringLiteral("urgency"), QVariant::fromValue(static_cast<uchar>(urgency)));
        hints.insert(QStringLiteral("desktop-entry"), QStringLiteral("freesbee-clock"));
        QVariantList args;
        args << QStringLiteral("Clock")
             << static_cast<quint32>(0)
             << QStringLiteral("freesbee-clock")
             << title
             << body
             << QStringList{}
             << hints
             // -1: the server decides, which for Critical means until
             // dismissed.
             << static_cast<qint32>(urgency == Urgency::Critical ? -1 : 10000);
        iface.callWithArgumentList(QDBus::NoBlock, QStringLiteral("Notify"), args);
    }
#else
    Q_UNUSED(title)
    Q_UNUSED(body)
    Q_UNUSED(urgency)
#endif
}
