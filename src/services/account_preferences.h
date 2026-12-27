#pragma once

#include "stored_values.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// How the account of the person appears in Orla: a round picture, over a color when it is not a photograph.
struct AccountValues {
    // "letter", one of the symbols, the id of a wallpaper, or empty while the person did not choose. Then it is the
    // picture that the account has in the system.
    QString face{};
    QString color = QStringLiteral("mare"); // One of Theme.accents.

    bool operator==(const AccountValues &) const = default;

    [[nodiscard]] static AccountValues read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};

class AccountPreferences : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString face READ face WRITE setFace NOTIFY changed)
    Q_PROPERTY(QString color READ color WRITE setColor NOTIFY changed)

public:
    explicit AccountPreferences(const KSharedConfig::Ptr &config, QObject *parent = nullptr);
    static AccountPreferences *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] QString face() const
    {
        return m_stored.values().face;
    }
    void setFace(const QString &face);
    [[nodiscard]] QString color() const
    {
        return m_stored.values().color;
    }
    void setColor(const QString &color);

Q_SIGNALS:
    void changed();

private:
    void store(const AccountValues &next);

    StoredValues<AccountValues> m_stored;
    KConfigWatcher::Ptr m_watcher;
};
} // namespace Orla
