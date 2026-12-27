#pragma once

#include "appearance.h"
#include "desktop.h"
#include "shared_shadows.h"
#include "theme_hours.h"

#include <QObject>

#include <memory>

namespace Orla
{
// What a person chose, shared by all frames. KWin reads the file of the shell, and never writes it.
class FramePreferences : public QObject
{
    Q_OBJECT

public:
    // The same object while any frame has it.
    [[nodiscard]] static std::shared_ptr<FramePreferences> shared();
    explicit FramePreferences(const KSharedConfig::Ptr &config);

    [[nodiscard]] const Appearance &appearance() const
    {
        return m_appearance.values();
    }
    [[nodiscard]] bool dark() const
    {
        return m_hours.isDark();
    }
    [[nodiscard]] const Arrangement &arrangement() const
    {
        return m_desktop.values().arrangement;
    }
    [[nodiscard]] SharedShadows &shadows()
    {
        return m_shadows;
    }

Q_SIGNALS:
    void changed();

private:
    StoredValues<Appearance> m_appearance;
    StoredValues<Desktop> m_desktop;
    ThemeHours m_hours;
    SharedShadows m_shadows;
    KConfigWatcher::Ptr m_watcher;
};
} // namespace Orla
