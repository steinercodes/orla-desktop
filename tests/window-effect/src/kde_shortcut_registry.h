#pragma once

#include "shortcut_claim.h"

namespace orla::proof {

// Global shortcuts served by KWin through KGlobalAccel.
class KdeShortcutRegistry : public ShortcutRegistry
{
public:
    [[nodiscard]] bool isAvailable() const override;
    [[nodiscard]] QStringList owners(const QKeySequence &sequence) const override;
    [[nodiscard]] bool bind(QAction &action, const QKeySequence &sequence) override;
};

} // namespace orla::proof
