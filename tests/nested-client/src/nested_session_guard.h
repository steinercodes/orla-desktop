#pragma once

#include <QString>
#include <QStringView>

#include <optional>

class QProcessEnvironment;

namespace orla::proof {

// Each check returns the reason to refuse starting, or no value when it is safe.
// The client must only ever appear inside the nested KWin started by run-nested.sh.
[[nodiscard]] std::optional<QString> displayRefusal(const QProcessEnvironment &environment);
[[nodiscard]] std::optional<QString> platformRefusal(QStringView platformName);

} // namespace orla::proof
