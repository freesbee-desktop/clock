#pragma once

#include "clock_types.h"
#include <QString>

namespace freesbee::clock {

class ClockStateStore
{
public:
    explicit ClockStateStore(const QString &stateFilePath = { });

    static QString defaultStateFilePath();

    bool load(ClockState *stateOut) const;
    bool save(const ClockState &state) const;

private:
    QString m_path;
};

} // namespace freesbee::clock
