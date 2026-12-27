#pragma once

#include <QList>
#include <QString>

namespace orla::proof {

struct OutputState {
    QString name;
    bool enabled = false;
    uint priority = 0;
};

// Same rule as KWin: the enabled output with the lowest priority. Empty when there is none.
[[nodiscard]] QString primaryOutput(const QList<OutputState> &outputs);

} // namespace orla::proof
