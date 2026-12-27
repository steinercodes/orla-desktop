#include "pointer_size.h"

#include "appearance_settings.h"
#include "compositor_config.h"

#include <KConfigGroup>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QLoggingCategory>

using namespace Qt::StringLiterals;

Q_DECLARE_LOGGING_CATEGORY(lcShell)

namespace Orla
{
namespace
{
const QString before = u"SizeBefore"_s;

// As the settings of KDE do. KWin reads the size again.
void tellNewSize()
{
    constexpr int pointerChanged = 5;
    QDBusMessage signal =
        QDBusMessage::createSignal(u"/KGlobalSettings"_s, u"org.kde.KGlobalSettings"_s, u"notifyChange"_s);
    signal.setArguments({pointerChanged, 0});
    QDBusConnection::sessionBus().send(signal);
}
} // namespace

PointerSize::PointerSize(QObject *parent) : QObject(parent), m_config(AppearanceSettings::openConfig()) {}

bool PointerSize::isBig() const
{
    return m_config->group(u"Pointer"_s).hasKey(before);
}

void PointerSize::setBig(bool big)
{
    // In the safe mode nothing is stored.
    if (big == isBig() || usesDefaultPreferences()) {
        return;
    }
    const KSharedConfig::Ptr system = openCompositorConfig(u"kcminputrc"_s);
    // Another program may have changed it.
    system->reparseConfiguration();
    KConfigGroup mouse = system->group(u"Mouse"_s);
    KConfigGroup own = m_config->group(u"Pointer"_s);
    if (big) {
        own.writeEntry(before, mouse.readEntry("cursorSize", QString()));
        mouse.writeEntry("cursorSize", bigSize);
    } else {
        const QString size = own.readEntry(before, QString());
        own.deleteEntry(before);
        size.isEmpty() ? mouse.deleteEntry("cursorSize") : mouse.writeEntry("cursorSize", size);
    }
    // First the size to go back to.
    if ((big && !m_config->syncNow()) || !system->syncNow() || !m_config->syncNow()) {
        qCWarning(lcShell) << "The size of the pointer was not stored";
    }
    tellNewSize();
    Q_EMIT bigChanged();
}
} // namespace Orla
