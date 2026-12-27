#pragma once

#include "shortcut_registry.h"

class QDBusMessage;

namespace Orla
{
// The registry of KGlobalAccel, inside of KWin. Its library only gives keys to the program's own actions, so those of
// the others go by D-Bus, as the settings of KDE do.
class KdeShortcutRegistry : public ShortcutRegistry
{
    Q_OBJECT

public:
    explicit KdeShortcutRegistry(QObject *parent = nullptr);

    [[nodiscard]] bool isAvailable() const override;
    [[nodiscard]] bool has(const ShortcutAction &action) const override;
    [[nodiscard]] QList<QKeySequence> keys(const ShortcutAction &action) const override;
    [[nodiscard]] QList<QList<QKeySequence>> keysOfAll(const QList<ShortcutAction> &actions) const override;
    void setKeys(const ShortcutAction &action, const QList<QKeySequence> &keys) override;
    [[nodiscard]] ShortcutOwner owner(const QKeySequence &key) const override;

private Q_SLOTS:
    void onChanged(const QDBusMessage &message);
};
} // namespace Orla
