#pragma once

#include <QObject>
#include <QString>

// Desktop notifications through org.freedesktop.Notifications (the shell's
// notification server on Freesbee).
class DesktopNotifier : public QObject {
    Q_OBJECT

public:
    // The spec's urgency levels. Freesbee's shell lets only Critical through
    // Do Not Disturb, and keeps it on screen until it is dismissed.
    enum class Urgency { Low = 0, Normal = 1, Critical = 2 };

    explicit DesktopNotifier(QObject *parent = nullptr);
    void send(const QString &title, const QString &body, Urgency urgency = Urgency::Normal);
};
