#pragma once

#include "stored_values.h"

#include <QColor>
#include <QString>

namespace Orla
{
// The appearance preferences of a person, with the defaults of dados/padroes.json.
struct Appearance {
    static constexpr Range windowRadiusRange{0, 24};

    QString theme = QStringLiteral("light"); // Or "dark", or "time": see ThemeHours.
    QString accent = QStringLiteral("mare"); // One of the six accents, or "custom" for customAccent.
    QColor customAccent = QColor(0x0b, 0x74, 0x80);
    QString font = QStringLiteral("onest"); // Or "system", "serif" or "mono".
    int glass = 62;                         // 0 (solid) to 100.
    int textScale = 100;                    // 85 to 135 percent.
    int windowRadius = 16;                  // 0 to 24 pixels.
    bool motion = true;
    bool highContrast = false;
    bool strongFocus = false;
    bool bigPointer = false;
    bool powerSaving = false; // No glass and no motion. PowerMode of src/services changes it.

    bool operator==(const Appearance &) const = default;

    // Every value that is missing or not valid becomes the default one, on its own.
    [[nodiscard]] static Appearance read(const KConfigGroup &group);
    // The names and texts to store. A text that read() would not accept is never written.
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};
} // namespace Orla
